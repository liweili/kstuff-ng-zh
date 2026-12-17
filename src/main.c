
#include <stdint.h>
#include <pthread.h>
#include <unistd.h>
#include <ps5/payload.h>
#include <ps5/klog.h>

#include "../include/r0gdb-bootstrap.h"
#include "fpkg/fpkg_manager.h"
#include "shellui_patch.h"

int core_main(void* ds, int a, int b, uintptr_t c, uintptr_t d);

int patch_app_db(void);


int sceKernelSetProcessName(const char *name);

int main(void)
{
    sceKernelSetProcessName("kstuff.elf");
    payload_args_t* args = payload_get_args();
    if(!args)
    {
        klog_printf("kstuff-ng: 没有 payload 参数\n");
        return 1;
    }
    klog_printf("kstuff-ng: 参数正常 rwpair=%d/%d kpipe=%p\n",
                args->rwpair[0], args->rwpair[1], (void*)args->kpipe_addr);

    struct r0gdb_bootstrap bootstrap;
    bootstrap.magic = R0GDB_BOOTSTRAP_MAGIC;
    bootstrap.rwpipe[0] = args->rwpipe[0];
    bootstrap.rwpipe[1] = args->rwpipe[1];
    bootstrap.kpipe_addr = args->kpipe_addr;
	
	int fpkg_supported = fpkg_manager_firmware_supported();
    if(fpkg_supported)
    {
        klog_printf("kstuff-ng: 正在准备 FPKG 恢复闸门\n");
        int fpkg_resume_gate_rv = fpkg_manager_prepare_resume_gate();
        klog_printf("kstuff-ng: fpkg_manager_prepare_resume_gate -> %d\n", fpkg_resume_gate_rv);
        if(fpkg_resume_gate_rv)
            return 1;
    }
    else
        klog_printf("kstuff-ng: 此固件/构建版本已禁用 FPKG/恢复功能\n");

    klog_printf("kstuff-ng: 正在进入 core_main\n");
    int rv = core_main(args->sys_dynlib_dlsym,
                       args->rwpair[0], args->rwpair[1],
                       (uintptr_t)&bootstrap,
                       args->kdata_base_addr);
    klog_printf("kstuff-ng: core_main 返回 %d\n", rv);
    if(rv != 0)
        return rv;

    if(args->payloadout && *args->payloadout != 0)
    {
        klog_printf("kstuff-ng: 核心/hook 初始化失败；电源监视器未启动\n");
        return 1;
    }

    if(args->payloadout && *args->payloadout == 0)
    {
        klog_printf("kstuff-ng: 正在修补 app.db\n");
        int db_rv = patch_app_db();
        *args->payloadout = db_rv;
        klog_printf("kstuff-ng: patch_app_db -> %d\n", db_rv);
    }

    klog_printf("kstuff-ng: 主线程 tid=%lu\n", (unsigned long)pthread_self());
    klog_printf("kstuff-ng: 正在启动 shellui 补丁监视器\n");
    int shellui_rv = start_shellui_patch_thread(fpkg_supported);
    klog_printf("kstuff-ng: start_shellui_patch_thread -> %d\n", shellui_rv);

    int fpkg_monitor_rv = 0;
    if(fpkg_supported)
    {
        klog_printf("kstuff-ng: 正在启动 FPKG 电源监视器（异步初次安装）\n");
        fpkg_monitor_rv = fpkg_manager_start_power_monitor();
        klog_printf("kstuff-ng: fpkg_manager_start_power_monitor -> %d\n", fpkg_monitor_rv);
    }

    if(fpkg_monitor_rv)
    {
        klog_printf("kstuff-ng: 正在主线程运行 FPKG 电源监视器\n");
        fpkg_manager_run_power_monitor();
    }

    /* The SDK unloads payload code when main returns. Both workers live here. */
    for(;;)
        sleep(1);
}
