#ifndef SHELLCORE_PATCHES_9_20
#define SHELLCORE_PATCHES_9_20

static struct shellcore_patch shellcore_patches_920_retail[] = {
    {0xC0F553, "\x52\xeb\xe2", 3}, //push rdx; jmp 0xC0F538
    {0xC0F538, "\xe8\xe3\xf8\xff\xff\x58\xc3", 7}, //call 0xC0EE20; pop rax; ret
    {0xC0EE06, "\xe9\x06\x00\x00\x00", 5},  // jmp 0xC0EE11
    {0xC0EE11, "\x31\xc0\x50\xe8\x07\x00\x00\x00\x58\xc3", 10}, //xor eax, eax; push rax; call 0xC0EE20; pop rax; ret
    {0x6F1978, "\xeb\x04", 2},
    {0x30DEEF, "\xeb\x04", 2},
    {0x30E2BF, "\xeb\x04", 2},
    {0x71160B, "\xeb", 1},
    {0x6F9EA5, "\x90\xe9", 2},
    {0x711D75, "\xeb", 1},
    {0x713D5F, "\x61\x01\x00\x00", 4}, // 0x713EC4
    {0x209DD1, "\xe8\x4a\x02\x60\x00\x31\xc9\xff\xc1\xe9\x84\x03\x00\x00", 14}, // call 0x80A020; xor ecx; inc ecx; jmp 0x20A163
    {0x20A163, "\x83\xf8\x02\x0f\x43\xc1\xe9\x01\xf4\xff\xff", 11},// cmp eax, 2; cmovae eax, ecx; jmp 0x20956F
    {0x209371, "\xe9\x5b\x0a\x00\x00", 5}, // jmp 0x209DD1

    {0x734040, "\xC3", 1}, // callback to sceRifManagerRegisterActivationCallback

    {0x16A4D70, "\x31\xc0\xc3", 3}, // VR
    {0x16A9170, "\x31\xc0\xc3", 3}, // VR2 Update bypass
    {0x5da63a, "\x66\x90", 2}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x735303, "\xeb\x1c", 2}, // preserve supplied launch-context title ID; skip override to 0x735321
    {0xab29d1, "\xEB", 1}, // fix trophies not unlocking in certain games
    {0xA8E7C6, "\xeb\x03", 2}, // disable game error message

    // Allow ps4_nongame_mini launches through the three category checks.
    {0x60B167, "\xeb", 1}, // preLaunchCheck
    {0x60B3E3, "\xeb", 1}, // category check
    {0x60B6C9, "\xeb", 1}, // workspace category check

    {0x30660B, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x306689, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x30678C, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x306860, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x306C66, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x306E0D, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x3071CE, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x307261, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x6F05FA, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x6F3534, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x6F6B80, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

static struct shellcore_patch shellcore_patches_920_testkit[] = {
    {0x7437a0, "\xc3", 1}, // callback to sceRifManagerRegisterActivationCallback
    {0x16b58d0, "\x31\xc0\xc3", 3}, // VR
    {0x16b9cc0, "\x31\xc0\xc3", 3}, // VR2 Update bypass
    {0x5e6dba, "\x66\x90", 2}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0xac22a1, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0xa9e096, "\xeb\x03", 2}, // disable game error message
    {0x31009b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x310119, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x31021c, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x3102f0, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x3106f6, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x31089d, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x310c5e, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x310cf1, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x6fcc8a, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x6ffb44, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x702f60, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

static struct shellcore_patch shellcore_patches_920_devkit[] = {
    {0x745040, "\xc3", 1}, // callback to sceRifManagerRegisterActivationCallback
    {0x16b7180, "\x31\xc0\xc3", 3}, // VR
    {0x16bb570, "\x31\xc0\xc3", 3}, // VR2 Update bypass
    {0x5e867a, "\x66\x90", 2}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0xac3b61, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0xa9f956, "\xeb\x03", 2}, // disable game error message
    {0x311b9b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x311c19, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x311d1c, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x311df0, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x3121f6, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x31239d, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x31275e, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x3127f1, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x6fe52a, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x7013e4, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x704800, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

#endif // SHELLCORE_PATCHES_9_20
