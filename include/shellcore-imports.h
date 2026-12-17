#ifndef KSTUFF_SHELLCORE_IMPORTS_H
#define KSTUFF_SHELLCORE_IMPORTS_H

#include <stdint.h>

enum {
    SHELLCORE_IMPORT_CLOSE,
    SHELLCORE_IMPORT_OPEN,
    SHELLCORE_IMPORT_PREAD,
    SHELLCORE_IMPORT_MOUNT_GAME,
    SHELLCORE_IMPORT_UMOUNT_GAME,
    SHELLCORE_IMPORT_MOUNT_FPKG,
    SHELLCORE_IMPORT_UMOUNT_FPKG,
    SHELLCORE_IMPORT_EVF_OPEN,
    SHELLCORE_IMPORT_EVF_CLEAR,
    SHELLCORE_IMPORT_EVF_SET,
    SHELLCORE_IMPORT_EVF_WAIT,
    SHELLCORE_IMPORT_EVF_CLOSE,
    SHELLCORE_IMPORT_SYSTEM_SUSPEND,
    SHELLCORE_IMPORT_COUNT
};

#define SHELLCORE_IMPORT_BIT(index) (1u << (index))

static const char *const shellcore_import_nids[SHELLCORE_IMPORT_COUNT] = {
    "bY-PO6JhzhQ", /* close */
    "wuCroIGjt2g", /* open */
    "ezv-RSBNKqI", /* pread */
    "FtGP5aXKFQU", /* sceFsMountGamePkg */
    "UQTSykySQ40", /* sceFsUmountGamePkg */
    "MiUxeleLYUc", /* sceFsMountPprPkg */
    "S5+bpaH0TWk", /* sceFsUmountPprPkg */
    "1vDaenmJtyA", /* sceKernelOpenEventFlag */
    "7uhBFWRAS60", /* sceKernelClearEventFlag */
    "IOnSvHzqu6A", /* sceKernelSetEventFlag */
    "JTvBflhYazQ", /* sceKernelWaitEventFlag */
    "s9-RaxukuzQ", /* sceKernelCloseEventFlag */
    "ksIBN+9hdXw", /* sceApplicationSystemSuspend2 */
};

typedef int (*kstuff_shellcore_imports_fn)(int pid, uint64_t image_base,
                                            uint32_t required_mask,
                                            uint64_t got[SHELLCORE_IMPORT_COUNT]);

#endif
