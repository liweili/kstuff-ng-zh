#pragma once

#include <stdint.h>

int try_schedule_fpkg_resume_worker(uint64_t *regs, const uint64_t *args,
                                   uint32_t nr);
