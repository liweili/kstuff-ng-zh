#ifndef SHELLCORE_PATCHES_2_20
#define SHELLCORE_PATCHES_2_20

static struct shellcore_patch shellcore_patches_220_retail[] = {
    {0x4BCCC9, "\xeb\x1c", 2}, // preserve supplied launch-context title ID; skip override to 0x4BCCE7
    {0x88392c, "\x31\xc0\x50\xeb\x08", 5},
    {0x883939, "\xe8\x02\x1e\x00\x00\x58\xc3", 7},
    {0x883934, "\x31\xc0\x50\xeb\xa0", 5},
    {0x8838d9, "\xe8\x82\x1c\x00\x00\x58\xc3", 7},
    {0x485d9e, "\xeb\x04", 2},
    {0x218fa0, "\xeb\x04", 2},
    {0x21cfc7, "\xeb\x04", 2},
    {0x4a29be, "\x90\x90", 2},
    {0x48bced, "\x90\xe9", 2},
    {0x4a23b6, "\xeb", 1},
    {0x4a5233, "\x0f\x02\x00\x00", 4},
    {0x176911, "\xe8\x3a\x59\x3e\x00\x31\xc9\xff\xc1\xe9\x12\x01\x00\x00", 14},
    {0x176a31, "\x83\xf8\x02\x0f\x43\xc1\xe9\x22\xfc\xff\xff", 11},
    {0x17663c, "\xe9\xd0\x02\x00\x00", 5},
    {0x3aef0c, "\x66\x0f\x1f\x44\x00\x00", 6},
    {0x7d4934, "\xeb", 1},
    {0x7b82e6, "\x90\x90\x90\x90\x90", 5},
    {0x215afb, "\x90\xe9", 2},
    {0x215b78, "\x90\xe9", 2},
    {0x215c7b, "\xeb", 1},
    {0x215d4f, "\xeb", 1},
    {0x2161ba, "\x90\xe9", 2},
    {0x21638e, "\xeb", 1},
    {0x216745, "\x90\xe9", 2},
    {0x2167e2, "\x90\xe9", 2},
    {0x487b97, "\xeb", 1},
    {0x487cac, "\xeb", 1},
    {0x489b00, "\x48\x31\xc0\xc3", 4},
};

static struct shellcore_patch shellcore_patches_220_testkit[] = {
    {0x3b605c, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7de534, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x7c1ee6, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x21f39b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x21f418, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x21f51b, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x21f5ef, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x21fa5a, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x21fc2e, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x21ffe5, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x220082, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x48eab7, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x48ebcc, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x4904c0, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

static struct shellcore_patch shellcore_patches_220_devkit[] = {
    {0x3b642c, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7de964, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x7c2316, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x21f92b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x21f9a8, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x21faab, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x21fb7f, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x21ffea, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x2201be, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x220575, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x220612, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x48edf7, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x48ef0c, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x490800, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

#endif // SHELLCORE_PATCHES_2_20
