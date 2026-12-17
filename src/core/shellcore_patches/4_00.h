#ifndef SHELLCORE_PATCHES_4_00
#define SHELLCORE_PATCHES_4_00

static struct shellcore_patch shellcore_patches_400_retail[] = {
    {0x974fee, "\x52\xeb\x08", 3},
    {0x974ff9, "\xe8\xd2\xfb\xff\xff\x58\xc3", 7},
    {0x974bc1, "\x31\xc0\x50\xeb\xe3", 5},
    {0x974ba9, "\xe8\x22\x00\x00\x00\x58\xc3", 7},
    {0x5307f9, "\xeb\x04", 2},
    {0x26f35c, "\xeb\x04", 2},
    {0x26f76c, "\xeb\x04", 2},
    {0x54e1f0, "\xeb", 1},
    {0x536e1d, "\x90\xe9", 2},
    {0x54db8f, "\xeb", 1},
    {0x55137a, "\xc8\x00\x00\x00", 4},
    {0x1a12d1, "\xe8\xea\x88\x47\x00\x31\xc9\xff\xc1\xe9\xf4\x02\x00\x00", 14},
    {0x1a15d3, "\x83\xf8\x02\x0f\x43\xc1\xe9\x29\xfa\xff\xff", 11},
    {0x1a0fe5, "\xe9\xe7\x02\x00\x00", 5},

    {0x12B5EA0, "\x31\xC0\xC3", 3}, //VR2 Min Fw Check
    {0x43db4c, "\x66\x0F\x1F\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x569A29, "\xeb\x1c", 2}, // preserve supplied launch-context title ID; skip override to 0x569A47
    {0x8337a7, "\xEB", 1}, // fix trophies not unlocking in certain games
    {0x81CA56, "\x90\x90\x90\x90\x90", 5}, //disable game error message

    {0x267DBB, "\x90\xE9", 2}, //PS4 Disc Installer Patch 1
    {0x267E52, "\x90\xE9", 2}, //PS5 Disc Installer Patch 1
    {0x267F6B, "\xEB", 1}, //PS4 PKG Installer Patch 1
    {0x26803F, "\xEB", 1}, //PS5 PKG Installer Patch 1
    {0x2684A8, "\x90\xE9", 2}, //PS4 PKG Installer Patch 2
    {0x268679, "\xeb", 1}, //PS5 PKG Installer Patch 2
    {0x268A45, "\x90\xE9", 2}, //PS4 PKG Installer Patch 3
    {0x268AE2, "\x90\xE9", 2}, //PS5 PKG Installer Patch 3
    {0x532897, "\xEB", 1}, //PS4 PKG Installer Patch 4
    {0x5329AC, "\xEB", 1}, //PS5 PKG Installer Patch 4
    {0x5348C0, "\x48\x31\xC0\xC3", 4}, //PKG Installer
};

static struct shellcore_patch shellcore_patches_400_testkit[] = {
    {0x446a5c, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x83eb77, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x827e26, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x271dab, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x271e42, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x271f5b, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x27202f, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x272498, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x272669, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x272a35, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x272ad2, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x53b427, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x53b53c, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x53ce80, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

static struct shellcore_patch shellcore_patches_400_devkit[] = {
    {0x446c3c, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x83ece7, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x827f96, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x27231b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x2723b2, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x2724cb, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x27259f, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x272a08, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x272bd9, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x272fa5, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x273042, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x53b597, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x53b6ac, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x53cff0, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

#endif // SHELLCORE_PATCHES_4_00
