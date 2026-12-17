#ifndef FPKG_BUILD_OUT
#define FPKG_BUILD_OUT build/fpkg
#endif
#define STRING_INNER(value) #value
#define STRING(value) STRING_INNER(value)
#define IMAGE STRING(FPKG_BUILD_OUT/fpkg_bootstrap_worker.bin)
.section .rodata, "a", @progbits
.balign 8
.global fpkg_write_blob_start
fpkg_write_blob_start:
.incbin IMAGE
.global fpkg_write_blob_end
fpkg_write_blob_end:
.section .note.GNU-stack,"",@progbits
