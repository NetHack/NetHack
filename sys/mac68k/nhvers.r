/*
 * $NHDT-Header: NetHack 5.0 nhvers.r 2026/09/30_14:47:34 NetHack-5.0:1.3 $
 * Copyright (c) Ingo Paschke 2026.
 * NetHack may be freely redistributed.  See license for details.
 *
 * nhvers.r: 'vers' resources for the Finder's Get Info window.
 * vers 1 = this file's version; vers 2 = product family line.
 * Version numbers and release stage come from include/patchlevel.h.
 */
#include "Multiverse.r"
#include "patchlevel.h"

#define NHV_STR_(x) #x
#define NHV_STR(x) NHV_STR_(x)
#define NHV_VERSION                                               \
    NHV_STR(VERSION_MAJOR) "." NHV_STR(VERSION_MINOR) "."         \
        NHV_STR(PATCHLEVEL)
#define NHV_FAMILY NHV_STR(VERSION_MAJOR) "." NHV_STR(VERSION_MINOR)
#define NHV_MINOR_BUGFIX ((VERSION_MINOR << 4) | PATCHLEVEL)

#if NH_DEVEL_STATUS == NH_STATUS_RELEASED \
    || NH_DEVEL_STATUS == NH_STATUS_POSTRELEASE
#define NHV_STAGE release
#elif NH_DEVEL_STATUS == NH_STATUS_BETA
#define NHV_STAGE beta
#else
#define NHV_STAGE development
#endif

resource 'vers' (1, purgeable) {
    VERSION_MAJOR, NHV_MINOR_BUGFIX, NHV_STAGE, 0x00, verUS,
    NHV_VERSION,
    NHV_VERSION ", \0xA9 1995-" COPYRIGHT_YEAR /* MacRoman copyright sign */
};

resource 'vers' (2, purgeable) {
    VERSION_MAJOR, NHV_MINOR_BUGFIX, NHV_STAGE, 0x00, verUS,
    NHV_VERSION,
    "NetHack " NHV_FAMILY " for 68k Macintosh"
};
