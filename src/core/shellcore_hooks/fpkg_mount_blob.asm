BITS 64

SECTION .rodata align=16
GLOBAL fpkg_mount_blob_start
GLOBAL fpkg_mount_blob_end

fpkg_mount_blob_start:
    INCBIN "fpkg_mount.bin"
fpkg_mount_blob_end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
