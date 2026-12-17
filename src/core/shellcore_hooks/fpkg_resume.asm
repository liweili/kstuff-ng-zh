BITS 64

; Serialized userland gates before system suspend and after OnResume,
; before any app thaw.
; All external calls enter libkernel wrappers; no syscall instruction here.
%define EV_OPEN  0x314E45504F564552
%define EV_CLEAR 0x31524C4346564552
%define EV_SET   0x3154455346564552
%define EV_WAIT  0x3154494157564552
%define EV_CLOSE 0x3145534F4C564552
%define RETURN_TO_ORIGINAL 0x314E525554455252
%define SYSTEM_SUSPEND 0x3150535553595350
%define SUSPEND_RETURN 0x3154455253555350
%define SUSPEND_TIMEOUT_US 5000000
%ifndef FPKG_RESUME_TIMEOUT_US
%define FPKG_RESUME_TIMEOUT_US 60000000
%endif
%if FPKG_RESUME_TIMEOUT_US < 1 || FPKG_RESUME_TIMEOUT_US > 60000000
%error FPKG_RESUME_TIMEOUT_US must be 1..60000000
%endif

%macro native_call 1
    mov r11, %1
    call r11
%endmacro

resume_gate:
    sub rsp, 8
    mov r10d, 1                  ; RESUME_REQUEST
    call gate_request
    add rsp, 8
    test eax, eax
    jnz .failed
    ; Verified, non-RIP-relative first 13 bytes of forceResumeAllApps.
    push rbp
    mov rbp, rsp
    push r15
    push r14
    push r13
    push r12
    push rbx
    mov r11, RETURN_TO_ORIGINAL
    jmp r11
.failed:
    ret

align 8
    dq 0x3152544e45505350         ; suspend entry marker
suspend_gate:
    mov r11, SUSPEND_RETURN
    cmp [rsp], r11
    jne native_suspend
    push rbx
    mov r10d, 32                 ; SUSPEND_PREPARE
    call gate_request
    test eax, eax
    jnz .cancelled
    call native_suspend
    mov ebx, eax
    test eax, eax
    jns .returned
    ; Native failure skips stock OnResume. Request callback cleanup and FPKG
    ; revalidation explicitly, preserving the native error for its caller.
    mov r10d, 64                 ; SUSPEND_CANCEL
    call gate_request
    jmp .returned
.cancelled:
    ; No native suspend occurred. A successful synthetic return takes the
    ; verified stock cleanup: unlock suspend block, OnResume, then app thaw.
    xor ebx, ebx
.returned:
    mov eax, ebx
    pop rbx
    ret

native_suspend:
    mov r11, SYSTEM_SUSPEND
    jmp r11

gate_request:
    push rbp
    mov rbp, rsp
    push rbx
    push r12
    push rdi
    push rsi
    push rdx
    push rcx
    push r8
    push r9
    sub rsp, 64
    mov [rsp+24], r10d
    mov dword [rsp+20], SUSPEND_TIMEOUT_US
    cmp r10d, 1
    jne .timeout_set
    mov dword [rsp+20], FPKG_RESUME_TIMEOUT_US
.timeout_set:
    ; Keep the name on the stack: ShellCore code pages are execute-only.
    ; "KstuffFpkgResume\0"
    mov rax, 0x704666667574734b
    mov [rsp+32], rax
    mov rax, 0x656d75736552676b
    mov [rsp+40], rax
    mov byte [rsp+48], 0
    lea rdi, [rsp]
    lea rsi, [rsp+32]
    native_call EV_OPEN
    test eax, eax
    jnz .fail_without_close
    mov rbx, [rsp]
    mov r12d, 0x80020005         ; EIO: never resume apps on a failed gate

    ; A prior timed-out request may still be installing. Drain it before
    ; clearing ACK, otherwise its late completion could satisfy this wake.
    mov eax, [rsp+20]
    mov [rsp+16], eax
    mov rdi, rbx
    mov esi, 16                  ; IDLE
    mov edx, 1
    lea rcx, [rsp+8]
    lea r8, [rsp+16]
    native_call EV_WAIT
    test eax, eax
    jnz .close

    mov rdi, rbx
    mov rsi, -31                 ; claim IDLE; clear READY | FAILED | ACK
    native_call EV_CLEAR
    test eax, eax
    jnz .close
    mov rdi, rbx
    mov esi, [rsp+24]             ; fresh request; an old READY cannot ACK it
    native_call EV_SET
    test eax, eax
    jnz .release_idle
    mov eax, [rsp+20]
    mov [rsp+16], eax
    mov qword [rsp+8], 0
    mov rdi, rbx
    mov esi, 8                   ; ACK
    mov edx, 1                   ; AND, no automatic clear
    lea rcx, [rsp+8]
    lea r8, [rsp+16]
    native_call EV_WAIT
    test eax, eax
    jnz .close
    mov eax, [rsp+8]
    and eax, 30                 ; READY | FAILED | ACK | IDLE
    cmp eax, 26                 ; only ACK | READY | IDLE is success
    jne .close
    xor r12d, r12d
    jmp .close
.release_idle:
    ; A failed SetEventFlag did not publish the request. Permit a later wake
    ; to recover instead of waiting forever for an absent consumer.
    mov rdi, rbx
    mov esi, 16
    native_call EV_SET
.close:
    mov rdi, rbx
    native_call EV_CLOSE
    mov eax, r12d
    jmp .restore
.fail_without_close:
    mov eax, 0x80020005
.restore:
    add rsp, 64
    pop r9
    pop r8
    pop rcx
    pop rdx
    pop rsi
    pop rdi
    pop r12
    pop rbx
    pop rbp
    ret
