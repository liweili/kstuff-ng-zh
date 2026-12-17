#ifndef FPKG_WRITE_BACKEND_H
#define FPKG_WRITE_BACKEND_H
#include "fpkg_patch.h"
int fpkg_write_enable(struct fpkg_patch_transport *transport, uint32_t firmware,
                     enum fpkg_target_type target);
#endif
