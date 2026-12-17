#ifndef SHELLCORE_PATCHES_2_26
#define SHELLCORE_PATCHES_2_26

static struct shellcore_patch shellcore_patches_226_retail[] = {
    {0x4BE9C9, "\xeb\x1c", 2}, // preserve supplied launch-context title ID; skip override to 0x4BE9E7
    {0x88562c, "\x31\xc0\x50\xeb\x08", 5},
    {0x885639, "\xe8\x02\x1e\x00\x00\x58\xc3", 7},
    {0x885634, "\x31\xc0\x50\xeb\xa0", 5},
    {0x8855d9, "\xe8\x82\x1c\x00\x00\x58\xc3", 7},
    {0x487a5e, "\xeb\x04", 2},
    {0x21ac60, "\xeb\x04", 2},
    {0x21ec87, "\xeb\x04", 2},
    {0x4a46be, "\x90\x90", 2},
    {0x48d9ed, "\x90\xe9", 2},
    {0x4a40b6, "\xeb", 1},
    {0x4a6f33, "\x0f\x02\x00\x00", 4},
    {0x176911, "\xe8\x3a\x76\x3e\x00\x31\xc9\xff\xc1\xe9\x12\x01\x00\x00", 14},
    {0x176a31, "\x83\xf8\x02\x0f\x43\xc1\xe9\x22\xfc\xff\xff", 11},
    {0x17663c, "\xe9\xd0\x02\x00\x00", 5},
    {0x3b0bcc, "\x66\x0f\x1f\x44\x00\x00", 6},
    {0x7d6634, "\xeb", 1},
    {0x7b9fe6, "\x90\x90\x90\x90\x90", 5},
    {0x21726b, "\x90\xe9", 2},
    {0x2172e8, "\x90\xe9", 2},
    {0x2173eb, "\xeb", 1},
    {0x2174bf, "\xeb", 1},
    {0x21792a, "\x90\xe9", 2},
    {0x217afe, "\xeb", 1},
    {0x217eb5, "\x90\xe9", 2},
    {0x217f52, "\x90\xe9", 2},
    {0x489897, "\xeb", 1},
    {0x4899ac, "\xeb", 1},
    {0x48b800, "\x48\x31\xc0\xc3", 4},
};

static struct shellcore_patch shellcore_patches_226_testkit[] = {
    {0x3b7d1c, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7e0234, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x7c3be6, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x220b0b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x220b88, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x220c8b, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x220d5f, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x2211ca, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x22139e, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x221755, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x2217f2, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x4907b7, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x4908cc, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x4921c0, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

static struct shellcore_patch shellcore_patches_226_devkit[] = {
    {0x3b80ec, "\x66\x0f\x1f\x44\x00\x00", 6}, // force getSceSysDirPath to take isDebuggerOrAppHomeLaunchedApp=1 path, by ArkSama
    {0x7e0664, "\xeb", 1}, // fix trophies not unlocking in certain games
    {0x7c4016, "\x90\x90\x90\x90\x90", 5}, // disable game error message
    {0x22109b, "\x90\xe9", 2}, // PS4 Disc Installer Patch 1
    {0x221118, "\x90\xe9", 2}, // PS5 Disc Installer Patch 1
    {0x22121b, "\xeb", 1}, // PS4 PKG Installer Patch 1
    {0x2212ef, "\xeb", 1}, // PS5 PKG Installer Patch 1
    {0x22175a, "\x90\xe9", 2}, // PS4 PKG Installer Patch 2
    {0x22192e, "\xeb", 1}, // PS5 PKG Installer Patch 2
    {0x221ce5, "\x90\xe9", 2}, // PS4 PKG Installer Patch 3
    {0x221d82, "\x90\xe9", 2}, // PS5 PKG Installer Patch 3
    {0x490af7, "\xeb", 1}, // PS4 PKG Installer Patch 4
    {0x490c0c, "\xeb", 1}, // PS5 PKG Installer Patch 4
    {0x492500, "\x48\x31\xc0\xc3", 4}, // PKG Installer
};

#endif // SHELLCORE_PATCHES_2_26
