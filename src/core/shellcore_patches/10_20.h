#ifndef SHELLCORE_PATCHES_10_20
#define SHELLCORE_PATCHES_10_20

static struct shellcore_patch shellcore_patches_1020_retail[] = {
    {0xC07D93, "\x52\xeb\xe2", 3}, //push rdx; jmp 0xC07D78
    {0xC07D78, "\xe8\x33\xf8\xff\xff\x58\xc3", 7}, //call 0xC075B0; pop rax; ret
    {0xC07596, "\xe9\x06\x00\x00\x00", 5},  // jmp 0xC075A1
    {0xC075A1, "\x31\xc0\x50\xe8\x07\x00\x00\x00\x58\xc3", 10}, //xor eax, eax; push rax; call 0xC075B0; pop rax; ret
    {0x702624, "\xeb\x04", 2},
    {0x30D19F, "\xeb\x04", 2},
    {0x30D56F, "\xeb\x04", 2},
    {0x722365, "\xeb", 1},
    {0x70AF95, "\x90\xe9", 2},
    {0x722AA3, "\xeb", 1},
    {0x724A3F, "\x61\x01\x00\x00", 4}, // 0x724BA4
    {0x206C11, "\xe8\x6a\x72\x60\x00\x31\xc9\xff\xc1\xe9\xd4\x01\x00\x00", 14}, // call 0x80DE80; xor ecx; inc ecx; jmp 0x206DF3
    {0x206DF3, "\x83\xf8\x02\x0f\x43\xc1\xe9\x9e\xf9\xff\xff", 11},// cmp eax, 2; cmovae eax, ecx; jmp 0x20679C
    {0x20675D, "\xe9\xaf\x04\x00\x00", 5}, // jmp 0x206C11

    {0x7460A0, "\xC3", 1}, // callback to sceRifManagerRegisterActivationCallback

    {0x16A5C40, "\x31\xc0\xc3", 3}, // VR
    {0x16AA050, "\x31\xc0\xc3", 3}, // VR2 Update bypass
    {0x5d8511, "\x66\x90", 2}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7472F6, "\xeb\x1c", 2}, // preserve supplied launch-context title ID; skip override to 0x747314
    {0xaadf81, "\xEB", 1}, // fix trophies not unlocking in certain games
    {0xA8B033, "\xeb\x03", 2}, // disable game error message

    // Allow ps4_nongame_mini launches through the three category checks.
    {0x607D2A, "\xeb", 1}, // preLaunchCheck
    {0x607F92, "\xeb", 1}, // category check
    {0x608259, "\xeb", 1}, // workspace category check

    {0x305790, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x30580A, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x30590C, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x3059E0, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x305DE7, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x305F8F, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x30633E, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x3063D1, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x700D28, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x7041F2, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x7078D0, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

static struct shellcore_patch shellcore_patches_1020_testkit[] = {
    {0x767000, "\xc3", 1}, // callback to sceRifManagerRegisterActivationCallback
    {0x16c7d40, "\x31\xc0\xc3", 3}, // VR
    {0x16cc140, "\x31\xc0\xc3", 3}, // VR2 Update bypass
    {0x5f68b1, "\x66\x90", 2}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0xacf101, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0xaac1b3, "\xeb\x03", 2}, // disable game error message
    {0x30ee60, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x30eeda, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x30efdc, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x30f0b0, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x30f4b7, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x30f65f, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x30fa0e, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x30faa1, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x71efd8, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x722422, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x725ac0, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

static struct shellcore_patch shellcore_patches_1020_devkit[] = {
    {0x768810, "\xc3", 1}, // callback to sceRifManagerRegisterActivationCallback
    {0x16c9550, "\x31\xc0\xc3", 3}, // VR
    {0x16cd950, "\x31\xc0\xc3", 3}, // VR2 Update bypass
    {0x5f80e1, "\x66\x90", 2}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0xad0921, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0xaad9d3, "\xeb\x03", 2}, // disable game error message
    {0x3108e0, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x31095a, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x310a5c, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x310b30, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x310f37, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x3110df, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x31148e, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x311521, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x7207e8, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x723c32, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x7272d0, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

#endif // SHELLCORE_PATCHES_10_20
