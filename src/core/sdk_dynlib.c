#include <stdint.h>
#include "../include/shellcore-imports.h"
#include <ps5/kernel.h>

intptr_t (*kstuff_dynlib_resolve)(int pid, uint32_t handle, const char* nid);
int (*kstuff_dynlib_handle)(int pid, const char* name, uint32_t* handle);
kstuff_shellcore_imports_fn kstuff_shellcore_imports;

int shellcore_import_got(int pid, uint64_t image_base, uint32_t required_mask,
                         uint64_t got[SHELLCORE_IMPORT_COUNT]);

void sdk_dynlib_init(void)
{
    kstuff_dynlib_resolve  = kernel_dynlib_resolve;
    kstuff_dynlib_handle   = kernel_dynlib_handle;
    kstuff_shellcore_imports = shellcore_import_got;
}
