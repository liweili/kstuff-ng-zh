#ifndef FPKG_WORKER_OUT
#define FPKG_WORKER_OUT build
#endif

#define FPKG_MSGBUF_STRING_INNER(value) #value
#define FPKG_MSGBUF_STRING(value) FPKG_MSGBUF_STRING_INNER(value)
#define FPKG_MSGBUF_PATH(kind, tag) \
    FPKG_MSGBUF_STRING(FPKG_WORKER_OUT/fpkg_bootstrap_worker.bin)
#define EMBED_FPKG_MSGBUF_IMAGE(symbol, kind, tag) \
    .balign 8; \
    .global fpkg_msgbuf_##symbol##_##tag##_start; \
    fpkg_msgbuf_##symbol##_##tag##_start:; \
    .incbin FPKG_MSGBUF_PATH(kind, tag); \
    .global fpkg_msgbuf_##symbol##_##tag##_end; \
    fpkg_msgbuf_##symbol##_##tag##_end:

.section .rodata, "a", @progbits

#include "fpkg_msgbuf_embed.inc"

.section .note.GNU-stack,"",@progbits
