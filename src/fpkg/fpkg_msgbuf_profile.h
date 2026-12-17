#ifndef FPKG_MSGBUF_PROFILE_H
#define FPKG_MSGBUF_PROFILE_H

#include "fpkg_patch.h"
#include <stdint.h>

/* One MP4-backed address table is shared by the installer and DMA transport. */
struct fpkg_msgbuf_address_profile {
    uint32_t firmware;
    enum fpkg_target_type target;
    uint64_t stub_pa;
    uint64_t worker_va;
    uint64_t dispatch_entry_va;
    uint64_t handler_va;
    uint64_t msgbuf_handler_va;
    uint64_t read_memory_handler_va;
    uint64_t response_va;
};

const struct fpkg_msgbuf_address_profile *
fpkg_msgbuf_address_profile_for(uint32_t firmware, enum fpkg_target_type target);

#endif
