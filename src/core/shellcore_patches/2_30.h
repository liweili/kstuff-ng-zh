#ifndef SHELLCORE_PATCHES_2_30
#define SHELLCORE_PATCHES_2_30

static struct shellcore_patch shellcore_patches_230_retail[] = {
    {0x4BF169, "\xeb\x1c", 2}, // preserve supplied launch-context title ID; skip override to 0x4BF187
    {0x8861cc, "\x31\xc0\x50\xeb\x08", 5},
    {0x8861d9, "\xe8\x02\x1e\x00\x00\x58\xc3", 7},
    {0x8861d4, "\x31\xc0\x50\xeb\xa0", 5},
    {0x886179, "\xe8\x82\x1c\x00\x00\x58\xc3", 7},
    {0x4881fe, "\xeb\x04", 2},
    {0x21ae10, "\xeb\x04", 2},
    {0x21ee37, "\xeb\x04", 2},
    {0x4a4e5e, "\x90\x90", 2},
    {0x48e18d, "\x90\xe9", 2},
    {0x4a4856, "\xeb", 1},
    {0x4a76d3, "\x0f\x02\x00\x00", 4},
    {0x176a41, "\xe8\x8a\x81\x3e\x00\x31\xc9\xff\xc1\xe9\x12\x01\x00\x00", 14},
    {0x176b61, "\x83\xf8\x02\x0f\x43\xc1\xe9\x22\xfc\xff\xff", 11},
    {0x17676c, "\xe9\xd0\x02\x00\x00", 5},
    {0x3b136c, "\x66\x0f\x1f\x44\x00\x00", 6},
    {0x7d71d4, "\xeb", 1},
    {0x7bab76, "\x90\x90\x90\x90\x90", 5},
    {0x21741b, "\x90\xe9", 2},
    {0x217498, "\x90\xe9", 2},
    {0x21759b, "\xeb", 1},
    {0x21766f, "\xeb", 1},
    {0x217ada, "\x90\xe9", 2},
    {0x217cae, "\xeb", 1},
    {0x218065, "\x90\xe9", 2},
    {0x218102, "\x90\xe9", 2},
    {0x48a037, "\xeb", 1},
    {0x48a14c, "\xeb", 1},
    {0x48bfa0, "\x48\x31\xc0\xc3", 4},
};

static struct shellcore_patch shellcore_patches_230_testkit[] = {
    {0x3b84bc, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7e0dd4, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x7c4776, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x220cbb, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x220d38, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x220e3b, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x220f0f, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x22137a, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x22154e, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x221905, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x2219a2, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x490f57, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x49106c, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x492960, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

static struct shellcore_patch shellcore_patches_230_devkit[] = {
    {0x3b888c, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7e1204, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x7c4ba6, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x22124b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x2212c8, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x2213cb, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x22149f, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x22190a, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x221ade, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x221e95, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x221f32, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x491297, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x4913ac, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x492ca0, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

#endif // SHELLCORE_PATCHES_2_30
