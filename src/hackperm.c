/* $NHDT-Header: NetHack 5.0 hackperm.c 2026/11/02_21:05:17 NetHack-5.0:1.137 $ */
/* Copyright (c) Alex Smith, 2026. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h" /* for config.h+extern.h */
#if defined(UNIX) && !defined(OS_HAS_NO_CREDENTIALS)
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#endif

#ifndef O_NOFOLLOW
#define NH_O_NOFOLLOW 0
#else
#define NH_O_NOFOLLOW O_NOFOLLOW
#endif

/* fopen() a file that belongs to the player rather than to NetHack, using
   the player's permissions */

FILE *
fopen_userfile(const char *filename, const char *mode)
{
    struct nh_privs privs;
    FILE *fp;

    if (!nh_drop_privs(&privs))
        return (FILE *) 0;
    fp = fopen(filename, mode);
    nh_regain_privs(&privs);
    return fp;
}

#if 0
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
#if defined(UNIX) && !defined(OS_HAS_NO_CREDENTIALS)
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

#if defined(UNIX) && !defined(OS_HAS_NO_CREDENTIALS)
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
#endif


/* create a file that belongs to the player, or replace its contents; similar
   to fopen_userfile(filename, "w") but suitable for a directory where other
   people can create files too:  someone else could have used the name for a
   link to one of the player's other files, or for a fifo which would make
   NetHack wait forever, so an existing file is only accepted if it is an
   ordinary one that belongs to the player and doesn't have any other names */
FILE *
fcreate_userfile(const char *filename)
{
#if defined(UNIX) && !defined(OS_HAS_NO_CREDENTIALS)
    struct nh_privs privs;
    struct stat st;
    FILE *fp = (FILE *) 0;
    boolean usable = TRUE;
    int fd, fdflags;

    if (!nh_drop_privs(&privs))
        return (FILE *) 0;
    fd = open(filename, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd < 0 && errno == EEXIST) {
        /* not O_TRUNC; the contents need to be left alone until after the
           file has been checked */
        fd = open(filename, O_WRONLY | NH_O_NOFOLLOW | O_NONBLOCK, 0);
        if (fd >= 0)
            usable = (fstat(fd, &st) == 0 && S_ISREG(st.st_mode)
                      && st.st_uid == getuid() && st.st_nlink == 1
                      && (fdflags = fcntl(fd, F_GETFL, 0)) != -1
                      && fcntl(fd, F_SETFL, fdflags & ~O_NONBLOCK) != -1
                      && ftruncate(fd, (off_t) 0) == 0);
    }
    nh_regain_privs(&privs);

    if (fd >= 0) {
        if (!usable) {
            (void) close(fd);
            errno = EEXIST;
        } else if ((fp = fdopen(fd, "w")) == 0) {
            (void) close(fd);
        }
    }
    return fp;
#else
    return fopen_userfile(filename, "w");
#endif
}

/*
 * Permissions handling, for when NetHack is installed setuid or setgid.
 *
 * Files and programs whose names are under the player's control have to be
 * used with the player's own permissions; otherwise the player could have
 * NetHack read, overwrite, or run things on his or her behalf.  Files which
 * are named by NetHack or by its administrator keep NetHack's permissions.
 *
 * These routines are in their own file hackperm.c so that the utility
 * programs can link with them and use them. They don't do anything
 * when the real and effective IDs match, nor on systems other than UNIX,
 * where NetHack isn't expected to have permissions that the player lacks.
 */

/* temporarily switch to the player's permissions; privs is filled in
   for use by nh_regain_privs(); calls may be nested (but must use a
   different nh_privs structure with each call); returns FALSE, with
   nothing changed, if switching isn't possible */
boolean
nh_drop_privs(struct nh_privs *privs)
{
    privs->dropped = FALSE;
#if defined(UNIX) && !defined(OS_HAS_NO_CREDENTIALS)
    privs->uid = geteuid();
    privs->gid = getegid();
    /* skip redundant calls; some systems don't allow them */
    if (privs->gid != getgid()) {
        if (setegid(getgid()) != 0)
            return FALSE;
        privs->dropped = TRUE;
    }
    if (privs->uid != getuid()) {
        if (seteuid(getuid()) != 0) {
            nh_regain_privs(privs); /* undo the setegid() */
            return FALSE;
        }
        privs->dropped = TRUE;
    }
#endif
    return TRUE;
}

/* undo nh_drop_privs(); preserves errno so that the caller can still report
   why whatever was attempted with the player's permissions didn't work */
void
nh_regain_privs(struct nh_privs *privs)
{
#if defined(UNIX) && !defined(OS_HAS_NO_CREDENTIALS)
    int save_errno = errno;

    if (privs->dropped) {
        if ((geteuid() != privs->uid && seteuid(privs->uid) != 0)
            || (getegid() != privs->gid && setegid(privs->gid) != 0)) {
            /* can't happen; panic() isn't available to some of the programs
               that use hacklib, and couldn't save the game in this state */
            (void) fprintf(stderr, "\nCan't regain permissions.\n");
            abort();
        }
    }
    errno = save_errno;
#endif
    privs->dropped = FALSE;
}

/* permanently switch to the player's permissions; returns False if that
   didn't work, in which case the caller should not continue */
boolean
nh_surrender_privs(void)
{
#if defined(UNIX) && !defined(OS_HAS_NO_CREDENTIALS)
    uid_t uid = getuid(), old_euid = geteuid();
    gid_t gid = getgid(), old_egid = getegid();

    /* setgid() and setuid() only change the effective IDs unless called by
       root, so NetHack could switch back; setregid() and setreuid() replace
       the saved IDs too; group has to be first in case user is root;
       failure doesn't matter if there was nothing to give up */
    if (setregid(gid, gid) != 0 && old_egid != gid)
        return FALSE;
    if (setreuid(uid, uid) != 0 && old_euid != uid)
        return FALSE;
    /* verify; root is always able to switch back */
    if (getegid() != gid || geteuid() != uid)
        return FALSE;
    if (uid != 0
        && ((old_egid != gid && setegid(old_egid) == 0)
            || (old_euid != uid && seteuid(old_euid) == 0)))
        return FALSE;
#endif
    return TRUE;
}

#undef NH_O_NOFOLOW

/*hackperm.c*/

