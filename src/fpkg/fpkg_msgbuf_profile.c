#include "fpkg_msgbuf_profile.h"

#define FPKG_MSGBUF_ENTRY(fw, kind, stub, worker, entry, hook, msg, read, response) \
    {fw, kind, stub, worker, entry, hook, msg, read, response},
static const struct fpkg_msgbuf_address_profile profiles[] = {
#include "fpkg_msgbuf_profiles.inc"
};
#undef FPKG_MSGBUF_ENTRY

const struct fpkg_msgbuf_address_profile *
fpkg_msgbuf_address_profile_for(uint32_t firmware, enum fpkg_target_type target) {
    for (unsigned i = 0; i < sizeof(profiles) / sizeof(profiles[0]); ++i) {
        const struct fpkg_msgbuf_address_profile *profile = &profiles[i];
        if (profile->firmware == firmware && profile->target == target)
            return profile;
    }
    return 0;
}
