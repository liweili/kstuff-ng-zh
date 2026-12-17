section .rodata
global fpkg_resume_blob_start
global fpkg_resume_blob_end
fpkg_resume_blob_start:
incbin "fpkg_resume.bin"
fpkg_resume_blob_end:

section .note.GNU-stack noalloc noexec nowrite progbits
