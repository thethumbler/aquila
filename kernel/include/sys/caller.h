#ifndef _SYS_CALLER_H
#define _SYS_CALLER_H

#include <core/system.h>
#include <fs/vfs.h>

/*
 * The caller (sys/caller.c): the process whose system call is running, as
 * a driver or a protocol needs to know it: who it is, for permissions and
 * for the files it makes. They don't look at the process itself (`struct
 * proc`, sys/proc.h); a process that isn't the caller's is found by its
 * ID (sys/pid.h).
 */

/* the caller as a file system identity: its directory, owner and umask */
struct uio caller_uio(void);

/* its user and group */
uid_t caller_uid(void);
gid_t caller_gid(void);

/* whether it is the superuser, who may do what others may not (bind a
 * port below 1024, change an interface) */
int   caller_is_root(void);

/* its process ID */
pid_t caller_pid(void);

#endif /* ! _SYS_CALLER_H */
