#include "fpkg_msgbuf_backend.h"
#include "fpkg_msgbuf_layout.h"
#include "fpkg_msgbuf_profile.h"
#include "a53_transport.h"
#include "fpkg_bootstrap_common.h"
#include <ps5/klog.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "utils.h"

extern uint64_t sceKernelReadTsc(void);
extern const uint8_t fpkg_msgbuf_blob_common_start[];
extern const uint8_t fpkg_msgbuf_blob_common_end[];

_Static_assert(FPKG_BOOTSTRAP_RECORD_COUNT == FPKG_MSGBUF_RECORD_COUNT,
               "MSGBUF worker record count");
_Static_assert(sizeof(struct fpkg_bootstrap_record) == 16,
               "MSGBUF record ABI");

_Static_assert(MSGBUF_NEW_TABLE_PUBLISH_SIZE == 0x18U &&
               MSGBUF_NEW_TABLE_SNAPSHOT_PREFIX >=
                   MSGBUF_DECI_PREFIX_SIZE + 0x20U &&
               MSGBUF_NEW_TABLE_SNAPSHOT_PREFIX + 0x18U + 0x117U <
                   MSGBUF_NEW_TABLE_SNAPSHOT_SIZE &&
               MSGBUF_NEW_TABLE_PUBLISH_OFF_1200 -
                   MSGBUF_NEW_TABLE_SNAPSHOT_PREFIX +
                   MSGBUF_NEW_TABLE_SNAPSHOT_SIZE <=
                   MSGBUF_NEW_TABLE_READ_LANDING_OFF &&
               MSGBUF_NEW_TABLE_READ_LANDING_OFF < 0x2000U,
               "11.60+ table publication suffix bounds");
_Static_assert(MSGBUF_NEW_WORKER_VA_1160 + MSGBUF_NEW_MAX_LANDING_SPAN <=
                   0x123000U &&
               MSGBUF_NEW_WORKER_VA_1200 + MSGBUF_NEW_MAX_LANDING_SPAN <=
                   0x124000U,
               "11.60+ 的 GET_MSGBUF 工作线程必须适配 dev 代码段页尾");
_Static_assert(MSGBUF_NEW_WORKER_VA_1160 - MSGBUF_DECI_PREFIX_SIZE >=
                   0x1225a0U &&
               MSGBUF_NEW_WORKER_VA_1200 - MSGBUF_DECI_PREFIX_SIZE >=
                   0x1235a0U,
               "GET_MSGBUF 响应必须位于 dev 代码镜像之后");
_Static_assert(MSGBUF_NEW_WORKER_VA_12_13_DEVKIT -
                   MSGBUF_DECI_PREFIX_SIZE >= 0x12459dU + 0x80U &&
               MSGBUF_NEW_WORKER_VA_12_13_DEVKIT +
                   MSGBUF_WORKER_UPLOAD_SIZE + 0x8cU <= 0x125000U,
               "12.x/13.x 开发机的工作线程与 DMA 溢出必须适配已映射代码段尾部");
_Static_assert(MSGBUF_WORKER_UPLOAD_SIZE <= MSGBUF_NEW_MAX_LANDING_SPAN &&
               MSGBUF_NEW_WORKER_VA_1160 +
                   MSGBUF_WORKER_UPLOAD_SIZE <= 0x123000U &&
               MSGBUF_NEW_WORKER_VA_1200 +
                   MSGBUF_WORKER_UPLOAD_SIZE <= 0x124000U,
               "GET_MSGBUF worker and table publication bounds");

static int read_dispatch_window(const struct fpkg_msgbuf_address_profile *profile,
                                uint64_t publish_pa,
                                uint8_t *window) {
    const uint32_t size = MSGBUF_NEW_TABLE_SNAPSHOT_SIZE;
    const int rc = a53_transport_msgbuf_read_window(
        profile->firmware, publish_pa - MSGBUF_NEW_TABLE_SNAPSHOT_PREFIX,
        window, size);
    if (rc != 0) {
        klog_printf("kstuff-ng: fpkg: [!] GET_BACKTRACE 表窗口读取失败：rc=%d size=0x%x\n",
               rc, size);
        return -1;
    }
    const size_t entry_off = MSGBUF_NEW_TABLE_SNAPSHOT_PREFIX - 8U;
    uint64_t command_type, command_size, stock_handler;
    memcpy(&command_type, window + entry_off + 8, 8);
    memcpy(&command_size, window + entry_off + 0x10, 8);
    memcpy(&stock_handler, window + entry_off + 0x18, 8);
    if (command_type != 0x01050030U || command_size != 0x28U ||
        stock_handler != profile->handler_va) {
        klog_printf("kstuff-ng: fpkg: [!] GET_BACKTRACE 表项不匹配：type=0x%llx "
               "size=0x%llx handler=0x%llx\n",
               (unsigned long long)command_type,
               (unsigned long long)command_size,
               (unsigned long long)stock_handler);
        return -1;
    }
    const uint32_t types[2] = {0x01040021U, 0x01190201U};
    const uint64_t handlers[2] = {profile->read_memory_handler_va,
                                  profile->msgbuf_handler_va};
    const size_t offsets[2] = {entry_off - 0x40U,
                               entry_off + 0x20U};
    for (unsigned i = 0; i < 2; ++i) {
        memcpy(&command_type, window + offsets[i] + 8, 8);
        memcpy(&command_size, window + offsets[i] + 0x10, 8);
        memcpy(&stock_handler, window + offsets[i] + 0x18, 8);
        if (command_type != types[i] || command_size != 0x28U ||
            stock_handler != handlers[i]) {
            klog_printf("kstuff-ng: fpkg: [!] A53 分派项 %u 不匹配：type=0x%llx "
                   "size=0x%llx handler=0x%llx\n", i,
                   (unsigned long long)command_type,
                   (unsigned long long)command_size,
                   (unsigned long long)stock_handler);
            return -1;
        }
    }
    uint32_t terminator;
    memcpy(&terminator, window + entry_off + 0x68U, sizeof(terminator));
    if (terminator != 0x01ffffffU) {
        klog_printf("kstuff-ng: fpkg: [!] A53 分派终止符不匹配：0x%08x\n", terminator);
        return -1;
    }
    return 0;
}

static int msgbuf_install(void *context,
                           const struct fpkg_bootstrap_record *records,
                           uint32_t count) {
    const struct fpkg_msgbuf_address_profile *profile = context;
    if (!profile || !records ||
        count != FPKG_BOOTSTRAP_RECORD_COUNT)
        return -1;
    const size_t blob_size = (uintptr_t)fpkg_msgbuf_blob_common_end -
                            (uintptr_t)fpkg_msgbuf_blob_common_start;
    const uint64_t worker_pa = profile->worker_va + 0x87f00000ULL;
    const uint64_t dispatch_pa = profile->dispatch_entry_va + 0x87f00018ULL;
    const uint64_t publish_pa = dispatch_pa - 0x10U;
    const uint32_t upload_size = MSGBUF_WORKER_UPLOAD_SIZE;
    const uint32_t request_bytes = sizeof(struct fpkg_bootstrap_deci_plan) +
        MSGBUF_NEW_TABLE_SNAPSHOT_SIZE;
    uint8_t *blob = NULL;
    uint8_t *deci_payload = NULL;
    int result = FPKG_PATCH_FAILURE;
    if (!fpkg_bootstrap_profile_valid(
            profile->worker_va, worker_pa, profile->handler_va,
            dispatch_pa, upload_size, 1) ||
        blob_size != upload_size)
        return -1;
    const struct fpkg_bootstrap_address_range ranges[] = {
        {0x04e00000ULL, 0x04f00000ULL},
        {0x06400000ULL, 0x06500000ULL},
    };
    uint32_t invalid_index;
    if (!fpkg_bootstrap_validate_records(records, count, ranges,
            sizeof(ranges) / sizeof(ranges[0]), &invalid_index)) {
        klog_printf("kstuff-ng: fpkg: [!] MSGBUF 记录 %u 含有意外的 IO 域虚拟地址 0x%lx\n",
               invalid_index,
               (unsigned long)records[invalid_index].address);
        return -1;
    }
    /* The transport's initial IODUMP is complete. Wait once before the
     * first GET_MSGBUF table snapshot. */
    if (a53_transport_msgbuf_wait_quiet() != 0) {
        klog_printf("kstuff-ng: fpkg: [!] GET_MSGBUF 之前 MDSR 未稳定\n");
        return FPKG_PATCH_FAILURE;
    }
    deci_payload = malloc(request_bytes);
    if (!deci_payload ||
        read_dispatch_window(profile, publish_pa,
            deci_payload + sizeof(struct fpkg_bootstrap_deci_plan)) != 0)
        goto out;
    blob = malloc(upload_size);
    if (!blob)
        goto out;
    const uint64_t nonce = sceKernelReadTsc() ^
        ((uint64_t)profile->firmware << 24) ^ profile->stub_pa;
    fpkg_bootstrap_stage_deci_plan(
        (struct fpkg_bootstrap_deci_plan *)deci_payload, nonce, records);
    memcpy(blob, fpkg_msgbuf_blob_common_start, blob_size);
    const struct fpkg_bootstrap_worker_config worker_config = {
        .request_bytes = request_bytes,
        .response_va = profile->response_va,
        .restore_words = MSGBUF_NEW_TABLE_SNAPSHOT_SIZE / 8,
        .restore_va = publish_pa - 0x87f00000ULL -
                      MSGBUF_NEW_TABLE_SNAPSHOT_PREFIX,
    };
    memcpy(blob + FPKG_BOOTSTRAP_WORKER_CONFIG_OFF,
           &worker_config, sizeof(worker_config));

    /* Preserve the original table in the DECI plan; publish only a
     * stack copy of the three changed dispatch fields. */
    uint8_t hook_source[MSGBUF_NEW_TABLE_PUBLISH_SIZE];
    memcpy(hook_source, deci_payload + sizeof(struct fpkg_bootstrap_deci_plan) +
           MSGBUF_NEW_TABLE_SNAPSHOT_PREFIX, sizeof(hook_source));
    memcpy(hook_source + 0x10U, &profile->worker_va,
           sizeof(profile->worker_va));

    /* A second full publication is safe only when both completed
     * GET_BACKTRACE requests demonstrably ran the stock handler. */
    const unsigned max_cycles = FPKG_BOOTSTRAP_MAX_CYCLES;
    result = FPKG_PATCH_REBOOT_REQUIRED;
    for (unsigned cycle = 1; cycle <= max_cycles; ++cycle) {
        if (cycle > 1) {
            sleep(FPKG_BOOTSTRAP_RETRY_DELAY_SECONDS);
            if (a53_transport_msgbuf_wait_quiet() != 0) {
                klog_printf("kstuff-ng: fpkg: [!] GET_BACKTRACE 重试周期 %u 之前 MDSR 未稳定\n",
                            cycle);
                goto out;
            }
        }
        /* Re-upload through lane0 on each confirmed-stock retry. */
        const int sent = a53_transport_msgbuf_far_write(
            profile->firmware, worker_pa, blob, upload_size,
            upload_size);
        if (sent != 0) {
            if (sent == -2 && cycle == 1)
                result = FPKG_PATCH_FAILURE;
            klog_printf("kstuff-ng: fpkg: [!] GET_MSGBUF 工作线程 lane0 上传失败：rc=%d；%s\n",
                        sent, result == FPKG_PATCH_FAILURE ?
                        "上传预检失败" :
                        "再次尝试前请重启");
            goto out;
        }
        klog_printf("kstuff-ng: fpkg: 正在通过 lane0 写入 GET_BACKTRACE 处理程序："
                    "表 0x%x 字节，指针 8 字节，工作线程虚拟地址 0x%llx\n",
                    MSGBUF_NEW_TABLE_PUBLISH_SIZE,
                    (unsigned long long)profile->worker_va);
        if (a53_transport_msgbuf_publish_data(profile->firmware,
                publish_pa, hook_source, sizeof(hook_source)) != 0) {
            klog_printf("kstuff-ng: fpkg: [!] GET_BACKTRACE 表写入失败；重试前请重启\n");
            goto out;
        }
        struct fpkg_bootstrap_worker_result reply;
        enum a53_core_lane executed_lane = A53_CORE_LANE1;
        const int invoked = a53_transport_msgbuf_invoke_backtrace(
            profile->firmware, deci_payload, request_bytes, nonce, &reply,
            &executed_lane);
        if (invoked == 1) {
            if (cycle < max_cycles) {
                klog_printf("kstuff-ng: fpkg: 两条 lane 均为 GET_BACKTRACE 原厂版本；2 秒后重试工作线程与 hook（周期 %u/%u）\n",
                            cycle + 1, max_cycles);
                continue;
            }
            klog_printf("kstuff-ng: fpkg: [!] %u 个周期后两条 lane 仍为 GET_BACKTRACE 原厂版本；需要重启\n",
                        cycle);
            goto out;
        }
        if (invoked != 0)
            goto out;
        const struct fpkg_bootstrap_result outcome =
            fpkg_bootstrap_result_from_worker(&reply);
        const int completed = outcome.restored;
        if (!fpkg_bootstrap_result_valid(&outcome, count,
                FPKG_BOOTSTRAP_MSGBUF_TABLE)) {
            const char *fault = reply.status == 2 ? "invalid record VA" :
                                reply.status == 7 ? "stage-1 VA translation" :
                                reply.status == 10 ? "stage-3 write translation" :
                                                     NULL;
            klog_printf("kstuff-ng: fpkg: 工作线程检查失败：status %u，"
                        "已验证 %u/%u，hook 完成 %d\n",
                        reply.status, reply.verified, count, completed);
            notify("工作线程检查失败：status %u，"
                   "已验证 %u/%u，hook 完成 %d",
                   reply.status, reply.verified, count, completed);
            klog_printf("kstuff-ng: fpkg: [!] MSGBUF 已停止：status=%u record=%u verified=%u completed=%d\n",
                        reply.status, reply.index, reply.verified, completed);
            if (fault)
                klog_printf("kstuff-ng: fpkg: [!] MSGBUF 工作线程故障：%s\n", fault);
            if (reply.index < count) {
                const struct fpkg_bootstrap_record *record = &records[reply.index];
                klog_printf("kstuff-ng: fpkg: [!] MSGBUF record VA=0x%lx stock=0x%08x replacement=0x%08x\n",
                            (unsigned long)record->address, record->expected,
                            record->replacement);
            }
            goto out;
        }
        const unsigned attempt = (cycle - 1U) * 2U +
            (executed_lane == A53_CORE_LANE1 ? 1U : 2U);
        if (attempt > 1U)
            klog_printf("kstuff-ng: fpkg: 工作线程检查通过：%u/%u 条记录，表已恢复；GET_BACKTRACE 第 %u 次尝试（周期 %u/%u，lane%d）\n",
                        reply.verified, count,
                        attempt, cycle, max_cycles, executed_lane);
        else
            klog_printf("kstuff-ng: fpkg: 工作线程检查通过：%u/%u 条记录，表已恢复\n",
                        reply.verified, count);
        fpkg_bootstrap_record_success(cycle, executed_lane);
        result = FPKG_PATCH_SUCCESS;
        break;
    }
out:
    free(deci_payload);
    free(blob);
    return result;
}

int fpkg_msgbuf_enable(struct fpkg_patch_transport *transport,
                       uint32_t firmware, enum fpkg_target_type target) {
    if (!transport ||
        (target != FPKG_TARGET_RETAIL && target != FPKG_TARGET_TESTKIT &&
         target != FPKG_TARGET_DEVKIT))
        return -1;
    const struct fpkg_msgbuf_address_profile *profile =
        fpkg_msgbuf_address_profile_for(firmware, target);
    if (!profile)
        return -1;
    transport->context = (void *)profile;
    transport->install_bootstrap = msgbuf_install;
    transport->bootstrap_write_backend = 0;
    return 0;
}
