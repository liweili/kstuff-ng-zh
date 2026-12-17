#ifndef SHELLCORE_PATCHES_2_00
#define SHELLCORE_PATCHES_2_00

static struct shellcore_patch shellcore_patches_200_retail[] = {
    {0x4BC979, "\xeb\x1c", 2}, // preserve supplied launch-context title ID; skip override to 0x4BC997
    {0x8835dc, "\x31\xc0\x50\xeb\x08", 5},
    {0x8835e9, "\xe8\x02\x1e\x00\x00\x58\xc3", 7},
    {0x8835e4, "\x31\xc0\x50\xeb\xa0", 5},
    {0x883589, "\xe8\x82\x1c\x00\x00\x58\xc3", 7},
    {0x485a4e, "\xeb\x04", 2},
    {0x218d00, "\xeb\x04", 2},
    {0x21cd27, "\xeb\x04", 2},
    {0x4a266e, "\x90\x90", 2},
    {0x48b99d, "\x90\xe9", 2},
    {0x4a2066, "\xeb", 1},
    {0x4a4ee3, "\x0f\x02\x00\x00", 4},
    {0x176691, "\xe8\x6a\x58\x3e\x00\x31\xc9\xff\xc1\xe9\x12\x01\x00\x00", 14},
    {0x1767b1, "\x83\xf8\x02\x0f\x43\xc1\xe9\x22\xfc\xff\xff", 11},
    {0x1763bc, "\xe9\xd0\x02\x00\x00", 5},
    {0x3aec3c, "\x66\x0f\x1f\x44\x00\x00", 6},
    {0x7d45e4, "\xeb", 1},
    {0x7b7f96, "\x90\x90\x90\x90\x90", 5},
    {0x21585b, "\x90\xe9", 2},
    {0x2158d8, "\x90\xe9", 2},
    {0x2159db, "\xeb", 1},
    {0x215aaf, "\xeb", 1},
    {0x215f1a, "\x90\xe9", 2},
    {0x2160ee, "\xeb", 1},
    {0x2164a5, "\x90\xe9", 2},
    {0x216542, "\x90\xe9", 2},
    {0x487847, "\xeb", 1},
    {0x48795c, "\xeb", 1},
    {0x4897b0, "\x48\x31\xc0\xc3", 4},
};

static struct shellcore_patch shellcore_patches_200_testkit[] = {
    {0x3b5d8c, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7de1e4, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x7c1b96, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x21f0fb, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x21f178, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x21f27b, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x21f34f, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x21f7ba, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x21f98e, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x21fd45, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x21fde2, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x48e767, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x48e87c, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x490170, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

static struct shellcore_patch shellcore_patches_200_devkit[] = {
    {0x3b615c, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7de614, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x7c1fc6, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x21f68b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x21f708, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x21f80b, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x21f8df, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x21fd4a, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x21ff1e, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x2202d5, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x220372, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x48eaa7, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x48ebbc, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x4904b0, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

#endif // SHELLCORE_PATCHES_2_00
