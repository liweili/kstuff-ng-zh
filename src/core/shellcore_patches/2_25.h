#ifndef SHELLCORE_PATCHES_2_25
#define SHELLCORE_PATCHES_2_25

static struct shellcore_patch shellcore_patches_225_retail[] = {
    {0x4BD219, "\xeb\x1c", 2}, // preserve supplied launch-context title ID; skip override to 0x4BD237
    {0x883e7c, "\x31\xc0\x50\xeb\x08", 5},
    {0x883e89, "\xe8\x02\x1e\x00\x00\x58\xc3", 7},
    {0x883e84, "\x31\xc0\x50\xeb\xa0", 5},
    {0x883e29, "\xe8\x82\x1c\x00\x00\x58\xc3", 7},
    {0x4862ee, "\xeb\x04", 2},
    {0x2194f0, "\xeb\x04", 2},
    {0x21d517, "\xeb\x04", 2},
    {0x4a2f0e, "\x90\x90", 2},
    {0x48c23d, "\x90\xe9", 2},
    {0x4a2906, "\xeb", 1},
    {0x4a5783, "\x0f\x02\x00\x00", 4},
    {0x176911, "\xe8\x8a\x5e\x3e\x00\x31\xc9\xff\xc1\xe9\x12\x01\x00\x00", 14},
    {0x176a31, "\x83\xf8\x02\x0f\x43\xc1\xe9\x22\xfc\xff\xff", 11},
    {0x17663c, "\xe9\xd0\x02\x00\x00", 5},
    {0x3af45c, "\x66\x0f\x1f\x44\x00\x00", 6},
    {0x7d4e84, "\xeb", 1},
    {0x7b8836, "\x90\x90\x90\x90\x90", 5},
    {0x215afb, "\x90\xe9", 2},
    {0x215b78, "\x90\xe9", 2},
    {0x215c7b, "\xeb", 1},
    {0x215d4f, "\xeb", 1},
    {0x2161ba, "\x90\xe9", 2},
    {0x21638e, "\xeb", 1},
    {0x216745, "\x90\xe9", 2},
    {0x2167e2, "\x90\xe9", 2},
    {0x4880e7, "\xeb", 1},
    {0x4881fc, "\xeb", 1},
    {0x48a050, "\x48\x31\xc0\xc3", 4},
};

static struct shellcore_patch shellcore_patches_225_testkit[] = {
    {0x3b65ac, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7dea84, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x7c2436, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x21f39b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x21f418, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x21f51b, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x21f5ef, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x21fa5a, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x21fc2e, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x21ffe5, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x220082, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x48f007, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x48f11c, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x490a10, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

static struct shellcore_patch shellcore_patches_225_devkit[] = {
    {0x3b697c, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7deeb4, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x7c2866, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x21f92b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x21f9a8, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x21faab, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x21fb7f, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x21ffea, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x2201be, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x220575, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x220612, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x48f347, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x48f45c, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x490d50, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

#endif // SHELLCORE_PATCHES_2_25
