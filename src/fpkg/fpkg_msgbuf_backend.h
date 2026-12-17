#ifndef FPKG_MSGBUF_BACKEND_H
#define FPKG_MSGBUF_BACKEND_H

#include <stdint.h>
#include "fpkg_patch.h"

int fpkg_msgbuf_enable(struct fpkg_patch_transport *transport,
                       uint32_t firmware, enum fpkg_target_type target);

#endif
