#include "fpkg_patch.h"
#include "fpkg_msgbuf_layout.h"
#include "fpkg-firmware-policy.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FPKG_CALL_COUNT 10U
#define FPKG_AES_SITE_COUNT 2U
#define FPKG_LEGACY_SITE_COUNT 2U
#define FPKG_SITE_COUNT (FPKG_CALL_COUNT + FPKG_AES_SITE_COUNT + 1U)
#define FPKG_RUNTIME_SIZE 0x4cU
#define FPKG_PLAINTEXT_SIZE 0xa0U
#define FPKG_LAYOUT_HEADER_SIZE 0x148U
#define FPKG_LAYOUT_MAX_SEGMENTS 32U
#define FPKG_LAYOUT_VISITED_MASK 0x00030000U
#define FPKG_LAYOUT_IO_FIXED_INDEX_OFF 0x54U
#define FPKG_LAYOUT_IO_DEV_INDEX_OFF 0x74U
#define FPKG_MIXED_WRITE_MAX 10U

struct fpkg_layout_record {
    uint32_t id;
    uint32_t flags;
    uint64_t g6_base;
    uint64_t g6_size;
    uint64_t sram_base;
    uint64_t sram_size;
    uint64_t unknown_28;
    uint64_t mapped_base;
    uint64_t unknown_38;
    uint64_t mapped_size;
    uint64_t name_va;
};

_Static_assert(sizeof(struct fpkg_layout_record) == 0x50,
               "A53 layout record size");

static int fpkg_layout_flags_match(uint32_t flags, uint32_t expected) {
    /* mp4_show_layout_info() uses bits 16 and 17 as traversal markers after
     * printing the G6 and SRAM sides of a record.  Early releases can expose
     * the table before that diagnostic has run, so those two bits are state,
     * not part of the segment's semantic flags. */
    return (flags & ~FPKG_LAYOUT_VISITED_MASK) == expected;
}

static int fpkg_layout_dev_flags_match(uint32_t flags) {
    /* Both semantic encodings occur in valid DEV layout records.  Keep them
     * firmware-independent while ignoring only the two traversal bits. */
    return fpkg_layout_flags_match(flags, 0x00000001U) ||
           fpkg_layout_flags_match(flags, 0x00000011U);
}

struct fpkg_profile {
    uint32_t firmware;
    const char *name;

    enum {
        FPKG_ABI_LEGACY,
        FPKG_ABI_CURRENT,
        FPKG_ABI_LATE,
        FPKG_ABI_1360,
    } abi;
    int merged_text;
    int cave_in_dev;

    uint64_t io_mapped_base;
    uint64_t io_file_size;
    uint64_t io_mapped_size;
    uint64_t io_sram_base;
    uint64_t dev_mapped_base;
    uint64_t dev_file_size;
    uint64_t dev_mapped_size;

    uint64_t runtime_cave_va;
    uint64_t plaintext_cave_va;
    uint64_t helper_va;
    uint64_t precheck_normal_va;
    uint64_t precheck_special_va;
    uint64_t common_error_va;
    uint64_t dispatch_native_va;
    uint64_t aes_descriptor_va;
    uint64_t plaintext_descriptor_va;
    uint64_t plaintext_direct_va;
    uint64_t plaintext_idma_va;
    uint64_t sha_wait_idma_aes_va;
    uint64_t sha_authenticate_va;
    uint64_t submit_idma_va;
    uint64_t common_return_va;

    uint64_t call_va[FPKG_CALL_COUNT];
    uint32_t call_stock[FPKG_CALL_COUNT];
    uint64_t aes_site_va[FPKG_AES_SITE_COUNT];
    uint32_t aes_site_stock[FPKG_AES_SITE_COUNT];
    uint64_t sha_auth_site_va;
    uint32_t sha_auth_site_stock;
    uint64_t precheck_va;
    uint32_t precheck_stock;
    uint64_t dispatch_va;
    uint32_t dispatch_stock;
};

struct fpkg_target_profile {
    uint32_t firmware;
    enum fpkg_target_type target;
    uint16_t profile_index;
};

#include "fpkg_fixed_layout.inc"

/* Generated from the complete MP4 A53 ELF set. */
#include "fpkg_profiles.inc"

static const char *const fpkg_call_names[FPKG_CALL_COUNT] = {
    "PackageRead call 1",
    "PackageRead call 2",
    "FlashReadDecryptAndVerifySha",
    "ExtFs_UnpackPackage1Block",
    "ExtFs_UnpackPackage2Block A",
    "ExtFs_UnpackPackage2Block B",
    "ExtFs_DecryptAndVerifySha",
    "NSID2_FlashAppendFromDeltaSource",
    "NSID2_FlashReadPackageFile A",
    "NSID2_FlashReadPackageFile B",
};

struct fpkg_images {
    uint32_t runtime[FPKG_RUNTIME_SIZE / 4U];
    uint32_t plaintext[FPKG_PLAINTEXT_SIZE / 4U];
    uint32_t site_hook[FPKG_SITE_COUNT];
    uint32_t legacy_hook[FPKG_LEGACY_SITE_COUNT];
};

struct fpkg_resolved {
    uint64_t runtime_cave;
    uint64_t plaintext_cave;
    uint64_t site[FPKG_SITE_COUNT];
    uint64_t legacy_site[FPKG_LEGACY_SITE_COUNT];
};

struct fpkg_state {
    uint8_t runtime[FPKG_RUNTIME_SIZE];
    uint8_t plaintext[FPKG_PLAINTEXT_SIZE];
    uint32_t site[FPKG_SITE_COUNT];
    uint32_t legacy_site[FPKG_LEGACY_SITE_COUNT];
    int runtime_exact;
    int plaintext_exact;
    int sites_known;
    int sites_stock;
    int sites_hooked;
    int legacy_sites_known;
    int legacy_sites_stock;
    int legacy_hook_present;
    int legacy_reboot_required;
    int native;
    int dynamic;
    int recoverable;
};

struct fpkg_context {
    const struct fpkg_patch_transport *transport;
    const struct fpkg_profile *profile;
    struct fpkg_images images;
};

static void fpkg_logf(const struct fpkg_context *ctx, const char *format, ...) {
    if (!ctx->transport->log ||
        (ctx->transport->quiet_mode && strncmp(format, "[!]", 3) != 0))
        return;
    char message[512];
    va_list args;
    va_start(args, format);
    (void)vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    if (ctx->transport->log)
        ctx->transport->log(ctx->transport->context, message);
}

static void fpkg_criticalf(const struct fpkg_context *ctx,
                          const char *format, ...) {
    char message[512];
    va_list args;
    va_start(args, format);
    (void)vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    if (ctx->transport->critical)
        ctx->transport->critical(ctx->transport->context, message);
    else if (ctx->transport->log)
        ctx->transport->log(ctx->transport->context, message);
}

static void fpkg_log_layout_record(const struct fpkg_context *ctx,
                                  const char *role, uint32_t index,
                                  const struct fpkg_layout_record *record) {
    fpkg_logf(ctx,
             "[*] FPKG 布局 %s[%u]：id=%u flags=0x%08x "
             "g6=0x%lx+0x%lx sram=0x%lx+0x%lx map=0x%lx+0x%lx",
             role, index, record->id, record->flags,
             (unsigned long)record->g6_base,
             (unsigned long)record->g6_size,
             (unsigned long)record->sram_base,
             (unsigned long)record->sram_size,
             (unsigned long)record->mapped_base,
             (unsigned long)record->mapped_size);
}

static int fpkg_target_valid(enum fpkg_target_type target) {
    switch (target) {
    case FPKG_TARGET_ANY:
    case FPKG_TARGET_RETAIL:
    case FPKG_TARGET_TESTKIT:
    case FPKG_TARGET_DEVKIT:
        return 1;
    }
    return 0;
}

static const struct fpkg_profile *fpkg_find_profile(
        uint32_t firmware, enum fpkg_target_type target) {
    const struct fpkg_profile *generic = NULL;
    const struct fpkg_profile *retail = NULL;
    const struct fpkg_profile *first = NULL;

    if (!fpkg_target_valid(target) ||
        (firmware >> 16) > KSTUFF_FPKG_MAX_FIRMWARE)
        return NULL;

    for (size_t i = 0;
         i < sizeof(fpkg_target_profiles) / sizeof(fpkg_target_profiles[0]);
         i++) {
        const struct fpkg_target_profile *entry = &fpkg_target_profiles[i];
        if (entry->firmware != firmware ||
            entry->profile_index >=
                sizeof(fpkg_profiles) / sizeof(fpkg_profiles[0]))
            continue;
        const struct fpkg_profile *profile =
            &fpkg_profiles[entry->profile_index];
        if (!first)
            first = profile;
        if (entry->target == FPKG_TARGET_ANY)
            generic = profile;
        if (entry->target == FPKG_TARGET_RETAIL)
            retail = profile;
        if (target != FPKG_TARGET_ANY && entry->target == target)
            return profile;
    }
    if (generic)
        return generic;
    if (target == FPKG_TARGET_ANY)
        return retail ? retail : first;
    return NULL;
}

int fpkg_patch_firmware_supported(uint32_t firmware) {
    return fpkg_find_profile(firmware, FPKG_TARGET_ANY) != NULL;
}

int fpkg_patch_target_supported(uint32_t firmware,
                               enum fpkg_target_type target) {
    return fpkg_find_profile(firmware, target) != NULL;
}

enum fpkg_target_type fpkg_patch_parse_target(const char *version) {
    if (!version)
        return FPKG_TARGET_ANY;
    if (strstr(version, "devkit(") || strstr(version, "build.rev devkit"))
        return FPKG_TARGET_DEVKIT;
    if (strstr(version, "testkit(") || strstr(version, "build.rev testkit"))
        return FPKG_TARGET_TESTKIT;
    if (strstr(version, "cex(") || strstr(version, "build.rev cex"))
        return FPKG_TARGET_RETAIL;
    return FPKG_TARGET_ANY;
}

const char *fpkg_patch_target_name(enum fpkg_target_type target) {
    switch (target) {
    case FPKG_TARGET_RETAIL:  return "retail";
    case FPKG_TARGET_TESTKIT: return "testkit";
    case FPKG_TARGET_DEVKIT:  return "devkit";
    case FPKG_TARGET_ANY:     return "unmarked";
    }
    return "invalid";
}

static int fpkg_encode_branch26(uint32_t opcode, uint64_t from, uint64_t to,
                               uint32_t *result) {
    int64_t delta = (int64_t)to - (int64_t)from;
    if (!result || (delta & 3) != 0 || delta < -0x08000000LL ||
        delta > 0x07fffffcLL)
        return -1;
    *result = opcode | ((uint32_t)(delta / 4) & 0x03ffffffU);
    return 0;
}

static int fpkg_build_images(struct fpkg_context *ctx) {
    const struct fpkg_profile *p = ctx->profile;

    static const uint32_t runtime_template[FPKG_RUNTIME_SIZE / 4U] = {
        0xb9401bf0U, 0x7103fe1fU, 0x54000101U, 0xb94023f0U,
        0x7103fa1fU, 0x540000a1U, 0x5280fff0U, 0xb9001bf0U,
        0x5280ffd0U, 0xb90023f0U, 0U, 0x711ffcffU,
        0x54000061U, 0x528000a5U, 0U, 0U,
        0U, 0U, 0U,
    };
    static const uint32_t plaintext_template[FPKG_PLAINTEXT_SIZE / 4U] = {
        0x711ff8ffU, 0x54000401U, 0xd10083ffU, 0xa90017e0U,
        0xf9000bfeU, 0x2a0303e2U, 0xf9402fe3U, 0U,
        0x340002c0U, 0xa94017e0U, 0x79402808U, 0x51000508U,
        0xb6f801e5U, 0xb9430809U, 0x53083d2aU, 0x0b290149U,
        0x531060abU, 0x6b0b013fU, 0x54000129U, 0x8b2b440aU,
        0x7906c148U, 0x5280002aU, 0xf9422c09U, 0x9acb2148U,
        0x2a090108U, 0xb3405d09U, 0xf9022c09U, 0x52800021U,
        0U, 0x52800020U, 0xf9400bfeU, 0x910083ffU,
        0xd65f03c0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
    };
    memcpy(ctx->images.runtime, runtime_template, sizeof(runtime_template));
    memcpy(ctx->images.plaintext, plaintext_template,
           sizeof(ctx->images.plaintext));

    unsigned sha_wait_index = 7U;
    unsigned submit_index = 28U;
    unsigned sha_native_index = 33U;
    if (p->abi == FPKG_ABI_1360) {
        /* The SHA marker moved from w7 to the first stack argument.  Insert
         * the load before the comparison and retain the same relative branch
         * distances for the rest of the wrapper. */
        memmove(&ctx->images.plaintext[2], &ctx->images.plaintext[1],
                33U * sizeof(uint32_t));
        ctx->images.plaintext[0] = 0xb94003f0U; /* ldr w16, [sp] */
        ctx->images.plaintext[1] = 0x711ffa1fU; /* cmp w16, #0x7fe */
        ctx->images.plaintext[4] = 0xa9001be0U; /* save x0, x6 */
        ctx->images.plaintext[6] = 0x2a0403e2U; /* a6 in w4 */
        ctx->images.plaintext[7] = 0xf94033e3U; /* trace: incoming SP+0x40 */
        ctx->images.plaintext[10] = 0xa9401be0U; /* restore x0, x6 */
        ctx->images.plaintext[13] = 0xb6f801e6U; /* release tag in x6 */
        ctx->images.plaintext[17] = 0x531060cbU; /* ZCN index from x6 */
        /* The replaced 13.x SHA call receives the queue context in x2,
         * whereas WaitForIdmaAes still consumes x1.  The common helper keeps
         * that context in x26; restore it before the terminal wait. */
        memmove(&ctx->images.plaintext[9], &ctx->images.plaintext[8],
                27U * sizeof(uint32_t));
        ctx->images.plaintext[2] = 0x54000421U; /* b.ne native SHA */
        ctx->images.plaintext[8] = 0xaa1a03e1U; /* mov x1, x26 */
        sha_wait_index += 2U;
        submit_index += 2U;
        sha_native_index += 2U;
    }

    if (p->merged_text) {
        ctx->images.plaintext[10] = 0x79404408U; /* q1 cycle +0x22 */
        ctx->images.plaintext[13] = 0xb9440809U; /* ZCN config +0x408 */
        ctx->images.plaintext[20] = 0x7908c148U; /* release +0x460 */
        ctx->images.plaintext[22] = 0xf9430009U; /* mask +0x600 */
        ctx->images.plaintext[26] = 0xf9030009U;
    }

#define B26(array, base, index, opcode, target)                                \
    do {                                                                        \
        if (fpkg_encode_branch26((opcode),                                       \
                (base) + (uint64_t)(index) * 4U,                                \
                (target), &(array)[index]) != 0)                                \
            return -1;                                                          \
    } while (0)
    B26(ctx->images.runtime, p->runtime_cave_va, 10,
        0x14000000U, p->helper_va);
    B26(ctx->images.runtime, p->runtime_cave_va, 14,
        0x14000000U, p->plaintext_descriptor_va);
    B26(ctx->images.runtime, p->runtime_cave_va, 15,
        0x14000000U, p->aes_descriptor_va);
    B26(ctx->images.plaintext, p->plaintext_cave_va, sha_wait_index,
        0x94000000U, p->sha_wait_idma_aes_va);
    B26(ctx->images.plaintext, p->plaintext_cave_va, submit_index,
        0x94000000U, p->submit_idma_va);
    B26(ctx->images.plaintext, p->plaintext_cave_va, sha_native_index,
        0x14000000U, p->sha_authenticate_va);

    for (size_t i = 0; i < FPKG_CALL_COUNT; i++) {
        if (fpkg_encode_branch26(0x94000000U, p->call_va[i],
                                p->runtime_cave_va,
                                &ctx->images.site_hook[i]) != 0)
            return -1;
    }
    for (size_t i = 0; i < FPKG_AES_SITE_COUNT; i++) {
        if (fpkg_encode_branch26(
                0x94000000U, p->aes_site_va[i],
                p->runtime_cave_va + 0x2cU,
                &ctx->images.site_hook[FPKG_CALL_COUNT + i]) != 0)
            return -1;
    }
    if (fpkg_encode_branch26(
            0x94000000U, p->sha_auth_site_va, p->plaintext_cave_va,
            &ctx->images.site_hook[FPKG_CALL_COUNT + FPKG_AES_SITE_COUNT]) != 0)
        return -1;

    /* Exact hooks emitted by the previous dynamic-patch generation.  They are
     * read-only guards outside the current site array: an exact old target is
     * reported as LEGACY_REBOOT_REQUIRED, and no current action writes either
     * retired site. */
    if (fpkg_encode_branch26(0x94000000U, p->precheck_va,
                            p->runtime_cave_va + 0x24U,
                            &ctx->images.legacy_hook[0]) != 0 ||
        fpkg_encode_branch26(0x94000000U, p->dispatch_va,
                            p->runtime_cave_va + 0x3cU,
                            &ctx->images.legacy_hook[1]) != 0)
        return -1;

#undef B26
    return 0;
}

static int fpkg_read(const struct fpkg_context *ctx, uint64_t pa, void *dst,
                    uint32_t size) {
    return ctx->transport->read(ctx->transport->context, pa, dst, size) ==
                   (int)size
               ? 0 : -1;
}

static int fpkg_write(const struct fpkg_context *ctx, uint64_t pa,
                     const void *src, uint32_t size) {
    return ctx->transport->write(ctx->transport->context, pa, src, size);
}

static int fpkg_read_layout(const struct fpkg_context *ctx,
                           struct fpkg_layout_record *io,
                           struct fpkg_layout_record *dev) {
    uint8_t header[FPKG_LAYOUT_HEADER_SIZE] = {0};
    uint8_t *snapshot = NULL;
    struct fpkg_layout_record *records = NULL;
    uint32_t segment_count = 0;
    uint32_t io_index = UINT32_MAX;
    uint32_t dev_index = UINT32_MAX;
    int rc = -1;

    if (ctx->transport->fast_mode) {
        size_t snapshot_size = FPKG_LAYOUT_HEADER_SIZE +
            FPKG_LAYOUT_MAX_SEGMENTS * sizeof(struct fpkg_layout_record);
        snapshot = calloc(1, snapshot_size);
        if (!snapshot || fpkg_read(ctx, FPKG_PATCH_LAYOUT_PA, snapshot,
                                  (uint32_t)snapshot_size) != 0)
            goto out;
        memcpy(header, snapshot, sizeof(header));
    } else if (fpkg_read(ctx, FPKG_PATCH_LAYOUT_PA, header,
                        sizeof(header)) != 0) {
        goto out;
    }

    memcpy(&segment_count, header + 0x0c, sizeof(segment_count));
    memcpy(&io_index, header + FPKG_LAYOUT_IO_FIXED_INDEX_OFF,
           sizeof(io_index));
    memcpy(&dev_index, header + FPKG_LAYOUT_IO_DEV_INDEX_OFF,
           sizeof(dev_index));
    if (segment_count == 0 || segment_count > FPKG_LAYOUT_MAX_SEGMENTS) {
        fpkg_logf(ctx,
                 "[!] FPKG 布局头部不匹配：segments=%u io_index=%u dev_index=%u",
                 segment_count, io_index, dev_index);
        goto out;
    }

    size_t records_size =
        (size_t)segment_count * sizeof(struct fpkg_layout_record);
    records = calloc(1, records_size);
    if (!records)
        goto out;
    if (snapshot) {
        memcpy(records, snapshot + FPKG_LAYOUT_HEADER_SIZE, records_size);
    } else if (fpkg_read(ctx, FPKG_PATCH_LAYOUT_PA + FPKG_LAYOUT_HEADER_SIZE,
                        records, (uint32_t)records_size) != 0) {
        goto out;
    }

    const struct fpkg_profile *p = ctx->profile;
    int have_io = p->merged_text, have_dev = 0;
    for (uint32_t i = 0; i < segment_count; i++) {
        if (!p->merged_text &&
            fpkg_layout_flags_match(records[i].flags, 0x00000001U) &&
            records[i].g6_base != 0 &&
            (records[i].g6_base & 0xfffU) == 0 &&
            records[i].g6_size == p->io_file_size &&
            records[i].sram_base == p->io_sram_base &&
            records[i].sram_size >= p->io_mapped_size &&
            records[i].mapped_base == p->io_mapped_base &&
            records[i].mapped_size == p->io_mapped_size) {
            if (have_io)
                goto out;
            *io = records[i];
            have_io = 1;
        }
        if (fpkg_layout_dev_flags_match(records[i].flags) &&
            records[i].g6_base != 0 &&
            (records[i].g6_base & 0xfffU) == 0 &&
            records[i].g6_size == p->dev_file_size &&
            records[i].sram_base == 0 && records[i].sram_size == 0 &&
            records[i].mapped_base == p->dev_mapped_base &&
            records[i].mapped_size == p->dev_mapped_size) {
            if (have_dev)
                goto out;
            *dev = records[i];
            have_dev = 1;
        }
    }
    if (!have_io || !have_dev) {
        fpkg_logf(ctx,
                 "[!] FPKG 布局记录不匹配：segments=%u io=%d dev=%d io_index=%u dev_index=%u",
                 segment_count, have_io, have_dev, io_index, dev_index);
        if (io_index < segment_count)
            fpkg_log_layout_record(ctx, "头-IO", io_index,
                                  &records[io_index]);
        if (dev_index < segment_count && dev_index != io_index)
            fpkg_log_layout_record(ctx, "头-DEV", dev_index,
                                  &records[dev_index]);
        for (uint32_t i = 0; i < segment_count; i++) {
            if (i == io_index || i == dev_index)
                continue;
            if (records[i].mapped_base == p->io_mapped_base ||
                records[i].mapped_base == p->dev_mapped_base ||
                records[i].g6_size == p->io_file_size ||
                records[i].g6_size == p->dev_file_size ||
                records[i].sram_base == p->io_sram_base)
                fpkg_log_layout_record(ctx, "候选", i, &records[i]);
        }
        goto out;
    }

    rc = 0;

out:
    free(records);
    free(snapshot);
    return rc;
}

static int fpkg_map_sram(const struct fpkg_layout_record *segment, uint64_t va,
                        uint32_t size, uint64_t *pa) {
    if (!segment || !pa || va < segment->mapped_base ||
        size > segment->mapped_size ||
        va - segment->mapped_base > segment->mapped_size - size ||
        size > segment->sram_size ||
        va - segment->mapped_base > segment->sram_size - size)
        return -1;
    *pa = segment->sram_base + (va - segment->mapped_base);
    return 0;
}

static int fpkg_map_g6(const struct fpkg_layout_record *segment, uint64_t va,
                      uint32_t size, uint64_t *pa) {
    if (!segment || !pa || va < segment->mapped_base ||
        size > segment->mapped_size ||
        va - segment->mapped_base > segment->mapped_size - size ||
        size > segment->g6_size ||
        va - segment->mapped_base > segment->g6_size - size)
        return -1;
    *pa = segment->g6_base + (va - segment->mapped_base);
    return 0;
}

static int fpkg_map_g6_padding(const struct fpkg_layout_record *segment,
                              uint64_t va, uint32_t size, uint64_t *pa) {
    if (!segment || !pa || segment->g6_base == 0 ||
        va < segment->mapped_base || size > segment->mapped_size ||
        va - segment->mapped_base > segment->mapped_size - size)
        return -1;
    *pa = segment->g6_base + (va - segment->mapped_base);
    return 0;
}

static int fpkg_resolve(const struct fpkg_context *ctx,
                       struct fpkg_resolved *resolved) {
    struct fpkg_layout_record io = {0}, dev = {0};
    const struct fpkg_profile *p = ctx->profile;
    int fixed = ctx->transport->install_bootstrap != NULL;
    if (fixed) {
        if (!ctx->transport->bootstrap_write_backend) {
            int supported = 0;
            for (size_t i = 0; i < sizeof(fpkg_fixed_layout_firmwares) /
                                       sizeof(fpkg_fixed_layout_firmwares[0]); i++) {
                if (fpkg_fixed_layout_firmwares[i] == p->firmware) {
                    supported = 1;
                    break;
                }
            }
            if (!supported || p->merged_text || p->cave_in_dev) {
                fpkg_logf(ctx, "[!] %s 没有经过审核的固定 MSGBUF 布局", p->name);
                return -1;
            }
        }
        /* Reuse the segment bounds checks, but retain IO-regime VAs for the
         * worker. AT S1E1R resolves their live PA without a host memory read. */
        io = (struct fpkg_layout_record) {
            .sram_base = p->io_mapped_base,
            .sram_size = p->io_mapped_size,
            .mapped_base = p->io_mapped_base,
            .mapped_size = p->io_mapped_size,
        };
        dev = (struct fpkg_layout_record) {
            .g6_base = p->dev_mapped_base,
            .g6_size = p->dev_file_size,
            .mapped_base = p->dev_mapped_base,
            .mapped_size = p->dev_mapped_size,
        };
    } else if (fpkg_read_layout(ctx, &io, &dev) != 0) {
        fpkg_logf(ctx, "[!] FPKG 精确运行时布局校验失败");
        return -1;
    }

    const struct fpkg_layout_record *cave = p->cave_in_dev ? &dev : &io;
    int runtime_mapped = p->cave_in_dev
        ? fpkg_map_g6_padding(cave, p->runtime_cave_va, FPKG_RUNTIME_SIZE,
                             &resolved->runtime_cave)
        : fpkg_map_sram(cave, p->runtime_cave_va, FPKG_RUNTIME_SIZE,
                       &resolved->runtime_cave);
    int plaintext_mapped = p->cave_in_dev
        ? fpkg_map_g6_padding(cave, p->plaintext_cave_va, FPKG_PLAINTEXT_SIZE,
                             &resolved->plaintext_cave)
        : fpkg_map_sram(cave, p->plaintext_cave_va, FPKG_PLAINTEXT_SIZE,
                       &resolved->plaintext_cave);
    if (runtime_mapped != 0 || plaintext_mapped != 0) {
        fpkg_logf(ctx,
                 "[!] 可执行尾部映射失败：runtime=%d plaintext=%d",
                 runtime_mapped, plaintext_mapped);
        return -1;
    }

    for (size_t i = 0; i < FPKG_CALL_COUNT; i++) {
        const struct fpkg_layout_record *segment =
            !p->merged_text && i < 2 ? &io : &dev;
        int mapped = !p->merged_text && i < 2
            ? fpkg_map_sram(segment, p->call_va[i], 4,
                           &resolved->site[i])
            : fpkg_map_g6(segment, p->call_va[i], 4,
                         &resolved->site[i]);
        if (mapped != 0) {
            fpkg_logf(ctx, "[!] %s 超出其已验证的运行时段",
                     fpkg_call_names[i]);
            return -1;
        }
    }
    for (size_t i = 0; i < FPKG_AES_SITE_COUNT; i++) {
        int mapped = p->merged_text
            ? fpkg_map_g6(&dev, p->aes_site_va[i], 4,
                         &resolved->site[FPKG_CALL_COUNT + i])
            : fpkg_map_sram(&io, p->aes_site_va[i], 4,
                           &resolved->site[FPKG_CALL_COUNT + i]);
        if (mapped != 0) {
            fpkg_logf(ctx,
                     "[!] 内部 AES hook %u 超出其已验证的运行时段",
                     (unsigned)i);
            return -1;
        }
    }
    int sha_mapped = p->merged_text
        ? fpkg_map_g6(&dev, p->sha_auth_site_va, 4,
                     &resolved->site[FPKG_CALL_COUNT + FPKG_AES_SITE_COUNT])
        : fpkg_map_sram(&io, p->sha_auth_site_va, 4,
                       &resolved->site[FPKG_CALL_COUNT + FPKG_AES_SITE_COUNT]);
    if (sha_mapped != 0) {
        fpkg_logf(ctx,
                 "[!] 末端 SHA hook 超出其已验证的运行时段");
        return -1;
    }

    const uint64_t legacy_va[FPKG_LEGACY_SITE_COUNT] = {
        p->precheck_va, p->dispatch_va,
    };
    for (size_t i = 0; i < FPKG_LEGACY_SITE_COUNT; i++) {
        int mapped = p->merged_text
            ? fpkg_map_g6(&dev, legacy_va[i], 4,
                         &resolved->legacy_site[i])
            : fpkg_map_sram(&io, legacy_va[i], 4,
                           &resolved->legacy_site[i]);
        if (mapped != 0) {
            fpkg_logf(ctx,
                     "[!] 退役 hook 守卫 %u 超出其已验证的运行时段",
                     (unsigned)i);
            return -1;
        }
    }

    fpkg_logf(ctx, "[+] 已根据 %s 布局解析 FPKG %s 地址",
             p->name, fixed ? "固定固件" : "精确运行时");
    if (fixed) {
        fpkg_logf(ctx, "[*] 已固定 IO/DEV 虚拟地址；A53 通过 AT S1E1R 解析实际物理地址");
    } else if (p->merged_text) {
        fpkg_logf(ctx, "[*] 已合并 DEV 代码：G6 基址 0x%lx，映射虚拟地址 0x%lx",
                 (unsigned long)dev.g6_base,
                 (unsigned long)dev.mapped_base);
    } else {
        fpkg_logf(ctx, "[*] IO 固定代码：可执行 SRAM 基址 0x%lx，映射虚拟地址 0x%lx",
                 (unsigned long)io.sram_base,
                 (unsigned long)io.mapped_base);
    }
    return 0;
}

static uint32_t fpkg_stock_site(const struct fpkg_profile *p, size_t index) {
    if (index < FPKG_CALL_COUNT)
        return p->call_stock[index];
    index -= FPKG_CALL_COUNT;
    if (index < FPKG_AES_SITE_COUNT)
        return p->aes_site_stock[index];
    return p->sha_auth_site_stock;
}

static const char *fpkg_site_name(size_t index) {
    static const char *const internal_names[] = {
        "segmented AES descriptor",
        "full-block AES descriptor",
        "terminal SHA authenticate",
    };
    if (index < FPKG_CALL_COUNT)
        return fpkg_call_names[index];
    index -= FPKG_CALL_COUNT;
    return index < sizeof(internal_names) / sizeof(internal_names[0])
        ? internal_names[index] : "unknown FPKG site";
}

static uint32_t fpkg_legacy_stock_site(const struct fpkg_profile *p,
                                      size_t index) {
    return index == 0 ? p->precheck_stock : p->dispatch_stock;
}

static void fpkg_classify_entry_state(const struct fpkg_context *ctx,
                                     struct fpkg_state *state) {
    state->sites_known = 1;
    state->sites_stock = 1;
    state->sites_hooked = 1;
    for (size_t i = 0; i < FPKG_SITE_COUNT; i++) {
        int stock = state->site[i] == fpkg_stock_site(ctx->profile, i);
        int hooked = state->site[i] == ctx->images.site_hook[i];
        state->sites_known &= stock || hooked;
        state->sites_stock &= stock;
        state->sites_hooked &= hooked;
    }

    state->legacy_sites_known = 1;
    state->legacy_sites_stock = 1;
    state->legacy_hook_present = 0;
    for (size_t i = 0; i < FPKG_LEGACY_SITE_COUNT; i++) {
        int stock = state->legacy_site[i] ==
                    fpkg_legacy_stock_site(ctx->profile, i);
        int hooked = state->legacy_site[i] == ctx->images.legacy_hook[i];
        state->legacy_sites_known &= stock || hooked;
        state->legacy_sites_stock &= stock;
        state->legacy_hook_present |= hooked;
    }
    state->legacy_reboot_required = state->legacy_sites_known &&
                                    state->legacy_hook_present;
}

static void fpkg_classify_patch_state(struct fpkg_state *state) {
    /* Cave padding is deliberately irrelevant while every entry is stock. */
    state->native = state->sites_stock && state->legacy_sites_stock;
    state->dynamic = state->runtime_exact && state->plaintext_exact &&
                     state->sites_hooked && state->legacy_sites_stock;
    state->recoverable = !state->native && !state->dynamic &&
                         state->runtime_exact && state->plaintext_exact &&
                         state->sites_known && state->legacy_sites_stock;
}

static void fpkg_classify_caves(const struct fpkg_context *ctx,
                               struct fpkg_state *state) {
    state->runtime_exact =
        memcmp(state->runtime, ctx->images.runtime, FPKG_RUNTIME_SIZE) == 0;
    state->plaintext_exact =
        memcmp(state->plaintext, ctx->images.plaintext,
               FPKG_PLAINTEXT_SIZE) == 0;
}

static int fpkg_read_state(const struct fpkg_context *ctx,
                          const struct fpkg_resolved *resolved,
                          struct fpkg_state *state) {
    memset(state, 0, sizeof(*state));

    if (ctx->transport->fast_mode && ctx->transport->batch_enabled &&
        ctx->transport->read_many) {
        uint64_t addresses[2 + FPKG_SITE_COUNT];
        uint32_t sizes[2 + FPKG_SITE_COUNT];
        void *destinations[2 + FPKG_SITE_COUNT];
        size_t n = 0;
#define STATE_READ(address, size, destination) do { \
        addresses[n] = (address);                  \
        sizes[n] = (size);                         \
        destinations[n] = (destination);           \
        n++;                                        \
    } while (0)
        STATE_READ(resolved->runtime_cave, FPKG_RUNTIME_SIZE, state->runtime);
        STATE_READ(resolved->plaintext_cave, FPKG_PLAINTEXT_SIZE,
                   state->plaintext);
        for (size_t i = 0; i < FPKG_SITE_COUNT; i++)
            STATE_READ(resolved->site[i], 4, &state->site[i]);
#undef STATE_READ
        if (ctx->transport->read_many(ctx->transport->context, addresses,
                                      sizes, destinations, (uint32_t)n) != 0)
            return -1;
    } else {
        if (fpkg_read(ctx, resolved->runtime_cave, state->runtime,
                     sizeof(state->runtime)) != 0 ||
            fpkg_read(ctx, resolved->plaintext_cave, state->plaintext,
                     sizeof(state->plaintext)) != 0)
            return -1;
        for (size_t i = 0; i < FPKG_SITE_COUNT; i++) {
            if (fpkg_read(ctx, resolved->site[i], &state->site[i], 4) != 0)
                return -1;
        }
    }

    /* Keep the two retired guards outside the 15-command status batch. */
    for (size_t i = 0; i < FPKG_LEGACY_SITE_COUNT; i++) {
        if (fpkg_read(ctx, resolved->legacy_site[i],
                     &state->legacy_site[i], 4) != 0)
            return -1;
    }

    fpkg_classify_caves(ctx, state);
    fpkg_classify_entry_state(ctx, state);
    fpkg_classify_patch_state(state);
    return 0;
}

static int fpkg_read_action_state(const struct fpkg_context *ctx,
                                 const struct fpkg_resolved *resolved,
                                 struct fpkg_state *state) {
    memset(state, 0, sizeof(*state));

    /* One 15-command preflight covers every mutable and retired entry word. */
    if (ctx->transport->fast_mode && ctx->transport->batch_enabled &&
        ctx->transport->read_many) {
        uint64_t addresses[FPKG_SITE_COUNT + FPKG_LEGACY_SITE_COUNT];
        uint32_t sizes[FPKG_SITE_COUNT + FPKG_LEGACY_SITE_COUNT];
        void *destinations[FPKG_SITE_COUNT + FPKG_LEGACY_SITE_COUNT];
        size_t n = 0;
        for (size_t i = 0; i < FPKG_SITE_COUNT; i++) {
            addresses[n] = resolved->site[i];
            sizes[n] = 4;
            destinations[n++] = &state->site[i];
        }
        for (size_t i = 0; i < FPKG_LEGACY_SITE_COUNT; i++) {
            addresses[n] = resolved->legacy_site[i];
            sizes[n] = 4;
            destinations[n++] = &state->legacy_site[i];
        }
        if (ctx->transport->read_many(ctx->transport->context, addresses,
                                      sizes, destinations, (uint32_t)n) != 0)
            return -1;
    } else {
        for (size_t i = 0; i < FPKG_SITE_COUNT; i++) {
            if (fpkg_read(ctx, resolved->site[i], &state->site[i], 4) != 0)
                return -1;
        }
        for (size_t i = 0; i < FPKG_LEGACY_SITE_COUNT; i++) {
            if (fpkg_read(ctx, resolved->legacy_site[i],
                         &state->legacy_site[i], 4) != 0)
                return -1;
        }
    }

    fpkg_classify_entry_state(ctx, state);
    fpkg_classify_patch_state(state);
    if (state->native || !state->sites_known ||
        !state->legacy_sites_stock)
        return 0;

    /* Only an exact current hook/mix needs cave bytes for classification. */
    if (ctx->transport->fast_mode && ctx->transport->batch_enabled &&
        ctx->transport->read_many) {
        const uint64_t addresses[2] = {
            resolved->runtime_cave, resolved->plaintext_cave,
        };
        const uint32_t sizes[2] = {
            FPKG_RUNTIME_SIZE, FPKG_PLAINTEXT_SIZE,
        };
        void *const destinations[2] = {
            state->runtime, state->plaintext,
        };
        if (ctx->transport->read_many(ctx->transport->context, addresses,
                                      sizes, destinations, 2) != 0)
            return -1;
    } else if (fpkg_read(ctx, resolved->runtime_cave, state->runtime,
                        sizeof(state->runtime)) != 0 ||
               fpkg_read(ctx, resolved->plaintext_cave, state->plaintext,
                        sizeof(state->plaintext)) != 0) {
        return -1;
    }
    fpkg_classify_caves(ctx, state);
    fpkg_classify_patch_state(state);
    return 0;
}

static void fpkg_print_state(const struct fpkg_context *ctx,
                            const struct fpkg_state *state) {
    if (state->native) {
        fpkg_logf(ctx, "[+] FPKG 补丁状态：原厂/原生（忽略未使用的尾部）");
    } else if (state->dynamic) {
        fpkg_logf(ctx, "[+] FPKG 补丁状态：动态已安装（10 个调用方 + 3 个内部 hook；FE/FF => 有序 PLAINTEXT_NOAUTH）");
    } else if (state->legacy_reboot_required) {
        fpkg_criticalf(ctx, "[!] 严重 FPKG 安装错误：需要按旧版方式重启；退役的 hook 仍处于连接状态");
    } else if (state->recoverable) {
        fpkg_logf(ctx, "[!] FPKG 补丁状态：当前镜像安装被中断，但可精确恢复");
    } else {
        fpkg_criticalf(ctx, "[!] 严重 FPKG 安装错误：A53 补丁状态未知或部分已打补丁");
        fpkg_logf(ctx, "    runtime=%s plaintext=%s sites=%s",
                 state->runtime_exact ? "补丁" : "未知",
                 state->plaintext_exact ? "补丁" : "未知",
                 state->sites_known ? "已知混合" : "未知");
        fpkg_logf(ctx, "    call1=%08x call2=%08x aes0=%08x aes1=%08x sha=%08x",
                 state->site[0], state->site[1],
                 state->site[FPKG_CALL_COUNT],
                 state->site[FPKG_CALL_COUNT + 1U],
                 state->site[FPKG_CALL_COUNT + FPKG_AES_SITE_COUNT]);
    }
    if (!state->legacy_sites_stock) {
        fpkg_logf(ctx, "    legacy-precheck=%08x legacy-dispatch=%08x (%s)",
                 state->legacy_site[0], state->legacy_site[1],
                 state->legacy_sites_known ? "精确的旧版/原厂混合" : "未知");
    }
}

static int fpkg_write_checked(const struct fpkg_context *ctx, uint64_t pa,
                             const void *bytes, uint32_t size,
                             const char *name) {
    uint8_t verify[FPKG_PLAINTEXT_SIZE];
    if (size > sizeof(verify))
        return -1;

    int write_result = fpkg_write(ctx, pa, bytes, size);
    int read_result = fpkg_read(ctx, pa, verify, size);
    if (read_result == 0 && memcmp(verify, bytes, size) == 0) {
        if (write_result != 0)
            fpkg_logf(ctx,
                     "[*] 已核对 %s 在物理地址 0x%lx 处未确认的写入",
                     name, (unsigned long)pa);
        return 0;
    }
    {
        fpkg_logf(ctx, "[!] %s 在物理地址 0x%lx 处写入/回读失败",
                 name, (unsigned long)pa);
        return -1;
    }
}

static int fpkg_write_many_available(const struct fpkg_context *ctx) {
    return ctx->transport->fast_mode && ctx->transport->batch_enabled &&
           ctx->transport->mixed_io_enabled &&
           ctx->transport->write_many_read_many &&
           ctx->transport->grouped_write_limit >= 2U &&
           ctx->transport->grouped_write_limit <= FPKG_MIXED_WRITE_MAX;
}

static int fpkg_verify_expected_many(
        const struct fpkg_context *ctx, const uint64_t *addresses,
        const void *const *expected, const uint32_t *sizes,
        const char *const *names, uint32_t count) {
    uint8_t verify[FPKG_CALL_COUNT][FPKG_PLAINTEXT_SIZE];
    void *destinations[FPKG_CALL_COUNT];

    if (!addresses || !expected || !sizes || !names || count == 0 ||
        count > FPKG_CALL_COUNT)
        return -1;
    for (uint32_t i = 0; i < count; i++) {
        if (!expected[i] || !names[i] || sizes[i] == 0 ||
            sizes[i] > sizeof(verify[i]))
            return -1;
        destinations[i] = verify[i];
    }

    if (ctx->transport->fast_mode && ctx->transport->batch_enabled &&
        ctx->transport->read_many) {
        if (ctx->transport->read_many(
                ctx->transport->context, addresses, sizes, destinations,
                count) != 0)
            return -1;
    } else {
        for (uint32_t i = 0; i < count; i++) {
            if (fpkg_read(ctx, addresses[i], destinations[i], sizes[i]) != 0)
                return -1;
        }
    }
    for (uint32_t i = 0; i < count; i++) {
        if (memcmp(verify[i], expected[i], sizes[i]) != 0) {
            fpkg_logf(ctx, "[!] %s 在物理地址 0x%lx 处精确校验不匹配",
                     names[i], (unsigned long)addresses[i]);
            return -1;
        }
    }
    return 0;
}

static int fpkg_write_many_checked(
        const struct fpkg_context *ctx, const uint64_t *addresses,
        const void *const *sources, const uint32_t *sizes,
        const char *const *names, uint32_t count) {
    uint8_t verify[FPKG_MIXED_WRITE_MAX][FPKG_PLAINTEXT_SIZE];
    void *destinations[FPKG_MIXED_WRITE_MAX];

    if (!fpkg_write_many_available(ctx) || !addresses || !sources || !sizes ||
        !names || count == 0 ||
        count > ctx->transport->grouped_write_limit)
        return -1;
    for (uint32_t i = 0; i < count; i++) {
        if (!sources[i] || !names[i] || sizes[i] == 0 ||
            sizes[i] > sizeof(verify[i]))
            return -1;
        destinations[i] = verify[i];
    }
    int transport_result = ctx->transport->write_many_read_many(
            ctx->transport->context, addresses, sources, sizes,
            destinations, count);
    if (transport_result == 0) {
        uint32_t i = 0;
        for (; i < count; i++) {
            if (memcmp(verify[i], sources[i], sizes[i]) != 0)
                break;
        }
        if (i == count)
            return 0;
    }

    /* A timeout means "completion unknown", not "the write did not run".
     * Read the intended bytes once more before deciding whether to stop. */
    if (fpkg_verify_expected_many(ctx, addresses, sources, sizes, names,
                                 count) == 0) {
        fpkg_logf(ctx,
                 "[*] 已核对 %u 项（%s .. %s）未确认的分组写入",
                 count, names[0], names[count - 1U]);
        return 0;
    }
    fpkg_logf(ctx,
             "[!] %u 项（%s .. %s）分组写入/回读失败",
             count, names[0], names[count - 1U]);
    return -1;
}

static int fpkg_write_pair_checked(const struct fpkg_context *ctx,
                                  uint64_t pa0, const void *bytes0,
                                  uint32_t size0, const char *name0,
                                  uint64_t pa1, const void *bytes1,
                                  uint32_t size1, const char *name1) {
    if (fpkg_write_many_available(ctx)) {
        const uint64_t addresses[2] = {pa0, pa1};
        const void *sources[2] = {bytes0, bytes1};
        const uint32_t sizes[2] = {size0, size1};
        const char *names[2] = {name0, name1};
        return fpkg_write_many_checked(ctx, addresses, sources, sizes, names,
                                      2);
    }
    if (!ctx->transport->fast_mode || !ctx->transport->batch_enabled ||
        !ctx->transport->mixed_io_enabled ||
        !ctx->transport->write_pair_read_pair) {
        if (fpkg_write_checked(ctx, pa0, bytes0, size0, name0) != 0)
            return -1;
        return fpkg_write_checked(ctx, pa1, bytes1, size1, name1);
    }

    uint8_t verify0[FPKG_PLAINTEXT_SIZE];
    uint8_t verify1[FPKG_PLAINTEXT_SIZE];
    if (size0 > sizeof(verify0) || size1 > sizeof(verify1))
        return -1;
    int transport_result = ctx->transport->write_pair_read_pair(
            ctx->transport->context,
            pa0, bytes0, size0, verify0,
            pa1, bytes1, size1, verify1);
    if (transport_result == 0 &&
        memcmp(verify0, bytes0, size0) == 0 &&
        memcmp(verify1, bytes1, size1) == 0)
        return 0;

    const uint64_t addresses[2] = {pa0, pa1};
    const void *expected[2] = {bytes0, bytes1};
    const uint32_t sizes[2] = {size0, size1};
    const char *names[2] = {name0, name1};
    if (fpkg_verify_expected_many(ctx, addresses, expected, sizes, names, 2) == 0) {
        fpkg_logf(ctx, "[*] 已核对 %s / %s 未确认的配对写入",
                 name0, name1);
        return 0;
    }
    fpkg_logf(ctx, "[!] %s / %s 在物理地址 0x%lx / 0x%lx 处配对写入/回读失败",
             name0, name1, (unsigned long)pa0, (unsigned long)pa1);
    return -1;
}

static int fpkg_write_sites(const struct fpkg_context *ctx,
                           const struct fpkg_resolved *resolved,
                           size_t first, size_t end, int install) {
    if (!ctx || !resolved || first > end || end > FPKG_SITE_COUNT)
        return -1;
    size_t i = first;
    if (fpkg_write_many_available(ctx)) {
        while (i < end) {
            uint64_t addresses[FPKG_MIXED_WRITE_MAX];
            uint32_t values[FPKG_MIXED_WRITE_MAX];
            const void *sources[FPKG_MIXED_WRITE_MAX];
            uint32_t sizes[FPKG_MIXED_WRITE_MAX];
            const char *names[FPKG_MIXED_WRITE_MAX];
            size_t remaining = end - i;
            uint32_t limit = ctx->transport->grouped_write_limit;
            uint32_t count = remaining > limit ? limit : (uint32_t)remaining;

            for (uint32_t j = 0; j < count; j++) {
                size_t site = i + j;
                addresses[j] = resolved->site[site];
                values[j] = install ? ctx->images.site_hook[site]
                                    : fpkg_stock_site(ctx->profile, site);
                sources[j] = &values[j];
                sizes[j] = sizeof(values[j]);
                names[j] = fpkg_site_name(site);
            }
            if (fpkg_write_many_checked(ctx, addresses, sources, sizes, names,
                                       count) != 0)
                return -1;
            i += count;
        }
        return 0;
    }
    for (; ctx->transport->fast_mode && ctx->transport->batch_enabled &&
           ctx->transport->mixed_io_enabled &&
           ctx->transport->write_pair_read_pair && i + 1 < end; i += 2) {
        uint32_t value0 = install ? ctx->images.site_hook[i]
                                  : fpkg_stock_site(ctx->profile, i);
        uint32_t value1 = install ? ctx->images.site_hook[i + 1]
                                  : fpkg_stock_site(ctx->profile, i + 1);
        const char *name0 = fpkg_site_name(i);
        const char *name1 = fpkg_site_name(i + 1);
        if (fpkg_write_pair_checked(ctx,
                resolved->site[i], &value0, 4, name0,
                resolved->site[i + 1], &value1, 4, name1) != 0)
            return -1;
    }
    for (; i < end; i++) {
        uint32_t value = install ? ctx->images.site_hook[i]
                                 : fpkg_stock_site(ctx->profile, i);
        const char *name = fpkg_site_name(i);
        if (fpkg_write_checked(ctx, resolved->site[i], &value, 4, name) != 0)
            return -1;
    }
    return 0;
}

static int fpkg_publish_code(const struct fpkg_context *ctx,
                            enum fpkg_publish_phase phase, uint64_t pa,
                            uint32_t expected, const char *name) {
    if (!ctx->transport->publish_code)
        return 0;
    if (ctx->transport->publish_code(ctx->transport->context, phase, pa,
                                     expected) != 0) {
        fpkg_criticalf(ctx,
            "[!] 严重 FPKG 缓存发布错误（在 %s 之后）：重试前请保持 FPKG 空闲并重启",
            name);
        return FPKG_PATCH_REBOOT_REQUIRED;
    }
    fpkg_logf(ctx, "[+] 跨核发布已在 %s 之后确认", name);
    return 0;
}

static void fpkg_print_stats(const struct fpkg_context *ctx) {
    if (!ctx->transport->fast_mode || ctx->transport->quiet_mode)
        return;
    uint64_t transactions = ctx->transport->transaction_count
        ? ctx->transport->transaction_count(ctx->transport->context) : 0;
    uint64_t opens = ctx->transport->transport_open_count
        ? ctx->transport->transport_open_count(ctx->transport->context) : 0;
    uint64_t ticks = ctx->transport->elapsed_ticks
        ? ctx->transport->elapsed_ticks(ctx->transport->context) : 0;
    fpkg_logf(ctx, "[+] FPKG FAST 统计：%lu 次事务、%lu 次传输打开、0x%lx 个时钟周期",
             (unsigned long)transactions, (unsigned long)opens,
             (unsigned long)ticks);
}

static int fpkg_install_bootstrap(const struct fpkg_context *ctx,
                                 const struct fpkg_resolved *resolved) {
    _Static_assert(FPKG_LEGACY_SITE_COUNT == FPKG_MSGBUF_GUARD_COUNT &&
                   FPKG_LEGACY_SITE_COUNT + FPKG_PLAINTEXT_SIZE / 4U ==
                       FPKG_MSGBUF_PLAINTEXT_END &&
                   FPKG_LEGACY_SITE_COUNT + FPKG_PLAINTEXT_SIZE / 4U +
                   FPKG_RUNTIME_SIZE / 4U == FPKG_MSGBUF_CAVES_END &&
                   FPKG_MSGBUF_CAVES_END + FPKG_SITE_COUNT - FPKG_CALL_COUNT ==
                   FPKG_MSGBUF_INTERNAL_END, "MSGBUF phase boundaries");
    _Static_assert(FPKG_LEGACY_SITE_COUNT + FPKG_PLAINTEXT_SIZE / 4U +
                   FPKG_RUNTIME_SIZE / 4U + FPKG_SITE_COUNT ==
                   FPKG_BOOTSTRAP_RECORD_COUNT, "MSGBUF record count");
    struct fpkg_bootstrap_record records[FPKG_BOOTSTRAP_RECORD_COUNT];
    uint32_t count = 0;
    for (uint32_t i = 0; i < FPKG_LEGACY_SITE_COUNT; i++) {
        uint32_t stock = fpkg_legacy_stock_site(ctx->profile, i);
        records[count++] = (struct fpkg_bootstrap_record) {
            resolved->legacy_site[i], stock, stock,
        };
    }
    for (uint32_t i = 0; i < FPKG_PLAINTEXT_SIZE / 4U; i++) {
        records[count++] = (struct fpkg_bootstrap_record) {
            resolved->plaintext_cave + i * 4U, 0,
            ctx->images.plaintext[i],
        };
    }
    for (uint32_t i = 0; i < FPKG_RUNTIME_SIZE / 4U; i++) {
        records[count++] = (struct fpkg_bootstrap_record) {
            resolved->runtime_cave + i * 4U, 0,
            ctx->images.runtime[i],
        };
    }
    for (uint32_t i = FPKG_CALL_COUNT; i < FPKG_SITE_COUNT; i++) {
        records[count++] = (struct fpkg_bootstrap_record) {
            resolved->site[i], fpkg_stock_site(ctx->profile, i),
            ctx->images.site_hook[i],
        };
    }
    for (uint32_t i = 0; i < FPKG_CALL_COUNT; i++) {
        records[count++] = (struct fpkg_bootstrap_record) {
            resolved->site[i], fpkg_stock_site(ctx->profile, i),
            ctx->images.site_hook[i],
        };
    }
    if (count != FPKG_BOOTSTRAP_RECORD_COUNT) {
        fpkg_logf(ctx, "[!] A53 引导记录数量发生变化");
        return FPKG_PATCH_FAILURE;
    }
    int result = ctx->transport->install_bootstrap(ctx->transport->context,
                                                    records, count);
    return result == FPKG_PATCH_SUCCESS || result == FPKG_PATCH_REBOOT_REQUIRED
         ? result : FPKG_PATCH_FAILURE;
}

int fpkg_patch_run_target(const struct fpkg_patch_transport *transport,
                         uint32_t firmware, enum fpkg_target_type target,
                         enum fpkg_patch_action action,
                         int idle_acknowledged) {
    if (!transport || (!transport->install_bootstrap &&
                       (!transport->read || !transport->write)))
        return -1;
    switch (action) {
    case FPKG_PATCH_STATUS:
    case FPKG_PATCH_INSTALL:
    case FPKG_PATCH_UNINSTALL:
    case FPKG_PATCH_MODE_NATIVE:
    case FPKG_PATCH_MODE_PLAINTEXT_NOAUTH:
        break;
    default:
        if (transport->log)
            transport->log(transport->context,
                           "[!] invalid FPKG patch action");
        return -1;
    }
    const struct fpkg_profile *profile = fpkg_find_profile(firmware, target);
    if (!profile) {
        if (transport->log) {
            char message[128];
            (void)snprintf(message, sizeof(message),
                           "[!] unsupported FPKG A53 firmware 0x%08x target %s",
                           firmware, fpkg_patch_target_name(target));
            transport->log(transport->context, message);
        }
        return -1;
    }

    struct fpkg_context ctx = {
        .transport = transport,
        .profile = profile,
    };
    if (transport->install_bootstrap &&
        action != FPKG_PATCH_INSTALL &&
        action != FPKG_PATCH_MODE_PLAINTEXT_NOAUTH) {
        fpkg_logf(&ctx, "[!] 固定虚拟地址的 A53 工作线程仅支持安装");
        return FPKG_PATCH_FAILURE;
    }
    if (fpkg_build_images(&ctx) != 0) {
        fpkg_logf(&ctx, "[!] %x.%02x 的内部 AArch64 分支生成失败",
                 firmware >> 24, (firmware >> 16) & 0xff);
        return -1;
    }
    if (action != FPKG_PATCH_STATUS && !idle_acknowledged) {
        fpkg_logf(&ctx, "[!] 拒绝修改 A53：请先停止/清空 PackageRead 和 APR 环，然后传入 --i-know-fpkg-idle");
        return -1;
    }
    struct fpkg_resolved resolved = {0};
    struct fpkg_state before;
    fpkg_logf(&ctx, "[*] FPKG 阶段：解析 %x.%02x %s 布局",
             firmware >> 24, (firmware >> 16) & 0xff,
             transport->install_bootstrap
                 ? "固定固件" : "运行时");
    if (fpkg_resolve(&ctx, &resolved) != 0)
        return -1;
    if (transport->install_bootstrap) {
        fpkg_logf(&ctx, "[*] FPKG 阶段：通过 %s 校验 hook 并安装到 A53",
                 transport->bootstrap_write_backend ? "WRITE_MEMORY" : "MSGBUF");
        int result = fpkg_install_bootstrap(&ctx, &resolved);
        if (result == FPKG_PATCH_SUCCESS) {
            fpkg_logf(&ctx, "[+] A53 上的动态 Native/PLAINTEXT_NOAUTH 补丁已验证");
            fpkg_print_stats(&ctx);
        }
        return result;
    }
    fpkg_logf(&ctx, "[*] FPKG 阶段：读取并判定 A53 补丁状态");
    int state_result = action == FPKG_PATCH_STATUS
        ? fpkg_read_state(&ctx, &resolved, &before)
        : fpkg_read_action_state(&ctx, &resolved, &before);
    if (state_result != 0) {
        fpkg_logf(&ctx,
                 "[!] 未能读取完整的 A53 补丁状态预检信息");
        return -1;
    }
    fpkg_print_state(&ctx, &before);

    if (action == FPKG_PATCH_STATUS) {
        fpkg_logf(&ctx, "[*] 运行时空洞 虚拟地址=0x%lx 物理地址=0x%lx",
                 (unsigned long)profile->runtime_cave_va,
                 (unsigned long)resolved.runtime_cave);
        fpkg_logf(&ctx, "[*] 明文空洞 虚拟地址=0x%lx 物理地址=0x%lx",
                 (unsigned long)profile->plaintext_cave_va,
                 (unsigned long)resolved.plaintext_cave);
        fpkg_print_stats(&ctx);
        return before.native || before.dynamic ? 0 : -1;
    }

    int install = action == FPKG_PATCH_INSTALL ||
                  action == FPKG_PATCH_MODE_PLAINTEXT_NOAUTH;
    if (install) {
        if (before.dynamic) {
            fpkg_logf(&ctx, "[+] 动态 Native/PLAINTEXT_NOAUTH 补丁已安装");
            fpkg_print_stats(&ctx);
            return 0;
        }
        if (!before.native && !before.recoverable) {
            fpkg_logf(&ctx, "[!] 拒绝安装：需要精确的原厂签名或可恢复签名");
            return FPKG_PATCH_FAILURE;
        }

        if (before.recoverable)
            fpkg_logf(&ctx,
                     "[*] 正在恢复已识别的中断安装，不回退到原厂版本");

        /* A native image has no connected current hooks, so its caves can be
         * installed. A recoverable image already has the
         * exact cave bytes and may have live public callers; do not rewrite
         * executable code underneath them. */
        if (before.native)
            fpkg_logf(&ctx, "[*] FPKG 阶段：写入休眠的可执行文件尾部");
        if (before.native && fpkg_write_pair_checked(
                &ctx, resolved.plaintext_cave, ctx.images.plaintext,
                FPKG_PLAINTEXT_SIZE, "plaintext executable-tail cave",
                resolved.runtime_cave, ctx.images.runtime,
                FPKG_RUNTIME_SIZE, "runtime executable-tail cave") != 0) {
            fpkg_logf(&ctx, "[!] 休眠空洞安装失败；未连接任何入口 hook");
            return -1;
        }
        if (before.native) {
            int publish_result = fpkg_publish_code(
                &ctx, FPKG_PUBLISH_CAVES, resolved.plaintext_cave,
                ctx.images.plaintext[0], "executable caves");
            if (publish_result != FPKG_PATCH_SUCCESS)
                return publish_result;
        }

        /* Connect internal helpers before public callers. Stop at the first
         * unconfirmed write; retain verified forward progress. */
        fpkg_logf(&ctx, "[*] FPKG 阶段：连接 3 个内部 hook");
        if (fpkg_write_sites(&ctx, &resolved, FPKG_CALL_COUNT,
                            FPKG_SITE_COUNT, 1) != 0) {
            fpkg_criticalf(&ctx, "[!] 严重 FPKG 安装错误：内部 hook 安装失败；A53 补丁仅部分连接");
            return -1;
        }
        int publish_result = fpkg_publish_code(
                &ctx, FPKG_PUBLISH_INTERNAL_HOOKS,
                resolved.site[FPKG_CALL_COUNT],
                ctx.images.site_hook[FPKG_CALL_COUNT],
                "internal hooks");
        if (publish_result != FPKG_PATCH_SUCCESS)
            return publish_result;
        fpkg_logf(&ctx, "[*] FPKG 阶段：连接 10 个公共调用方");
        if (fpkg_write_sites(&ctx, &resolved, 0, FPKG_CALL_COUNT, 1) != 0) {
            fpkg_criticalf(&ctx, "[!] 严重 FPKG 安装错误：公共 hook 安装失败；A53 补丁仅部分连接");
            return -1;
        }
        publish_result = fpkg_publish_code(
            &ctx, FPKG_PUBLISH_PUBLIC_HOOKS, resolved.site[0],
            ctx.images.site_hook[0], "public hooks");
        if (publish_result != FPKG_PATCH_SUCCESS)
            return publish_result;
    } else {
        if (before.native) {
            fpkg_logf(&ctx, "[+] 补丁当前已不存在");
            return 0;
        }
        if (!before.dynamic && !before.recoverable) {
            fpkg_logf(&ctx, "[!] 拒绝卸载：当前状态既非已安装，也无法精确恢复");
            return -1;
        }
        if (before.recoverable)
            fpkg_logf(&ctx, "[*] 正在回退已识别的中断当前镜像");

        /* Disconnect public callers before current internal hooks. */
        fpkg_logf(&ctx, "[*] FPKG 阶段：恢复 10 个公共调用方");
        if (fpkg_write_sites(&ctx, &resolved, 0, FPKG_CALL_COUNT, 0) != 0) {
            fpkg_criticalf(&ctx, "[!] 严重 FPKG 回退错误：公共 hook 恢复未确认；内部 hook 仍处于连接状态");
            return -1;
        }
        int publish_result = fpkg_publish_code(
            &ctx, FPKG_PUBLISH_PUBLIC_RESTORE, resolved.site[0],
            fpkg_stock_site(ctx.profile, 0), "public-hook restore");
        if (publish_result != FPKG_PATCH_SUCCESS)
            return publish_result;
        fpkg_logf(&ctx, "[*] FPKG 阶段：恢复 3 个内部 hook");
        if (fpkg_write_sites(&ctx, &resolved, FPKG_CALL_COUNT,
                            FPKG_SITE_COUNT, 0) != 0) {
            fpkg_criticalf(&ctx, "[!] 严重 FPKG 回退错误：内部 hook 恢复未确认");
            return -1;
        }
        publish_result = fpkg_publish_code(
                &ctx, FPKG_PUBLISH_INTERNAL_RESTORE,
                resolved.site[FPKG_CALL_COUNT],
                fpkg_stock_site(ctx.profile, FPKG_CALL_COUNT),
                "internal-hook restore");
        if (publish_result != FPKG_PATCH_SUCCESS)
            return publish_result;
    }

    fpkg_logf(&ctx, install
             ? "[+] 动态 Native/PLAINTEXT_NOAUTH 补丁已安装并回读验证"
             : "[+] 当前 FPKG 入口点已恢复到原厂版本并回读验证");
    fpkg_print_stats(&ctx);
    return 0;
}
