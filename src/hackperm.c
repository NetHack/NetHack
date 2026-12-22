/* $NHDT-Header: NetHack 5.0 hackperm.c 2026/11/02_21:05:17 NetHack-5.0:1.137 $ */
/* Copyright (c) Alex Smith, 2026. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h" /* for config.h+extern.h */

/* Opens a file that's meant to belong to the user playing the game (rather
than to the NetHack executable), while ensuring that the user
can't trick NetHack into using its own permissions to open a file that the
user couldn't.

Currently this only does extra permissions checks when UNIX is defined;
non-Unix-like systems do not normally attempt to run NetHack in a
setuid/setgid way, so the permissions of the NetHack executable and the
user running it will be the same except on Unix.*/
FILE *
fopen_userfile(const char *filename, const char *mode)
{
    FILE *rv;
#ifdef UNIX
    uid_t game_uid = geteuid();
    uid_t player_uid = getuid();
    gid_t game_gid = getegid();
    gid_t player_gid = getgid();

    /* This is conditioned on SECURE because seteuid() isn't reversible on
    some old UNIXes, and on game_uid != player_uid because some operating
    systems require seteuid() to not be a no-op. */
    if (game_uid != player_uid) {
        if (seteuid(player_uid) != 0) {
            panic("Could not drop UID permissions to open user file");
        }
    }
    if (game_gid != player_gid) {
        if (setegid(player_gid) != 0) {
            panic("Could not drop GID permissions to open user file");
        }
    }
#endif

    rv = fopen(filename, mode);

#ifdef UNIX
    if (game_uid != player_uid) {
        if (seteuid(game_uid) != 0) {
            panic("Could not regain UID permissions after opening user file");
        }
    }
    if (game_gid != player_gid) {
        if (setegid(game_gid) != 0) {
            panic("Could not regain GID permissions after opening user file");
        }
    }
#endif

    return rv;
}

/*hackperm.c*/

