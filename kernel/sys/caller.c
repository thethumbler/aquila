/** \file
 * The caller: the current process, as drivers and protocols ask about it
 * (sys/caller.h).
 */

#include <core/system.h>
#include <sys/caller.h>
#include <sys/proc.h>
#include <sys/sched.h>

/** Returns the caller as a file system identity (its directory, owner and
 * umask). */
struct uio caller_uio(void)
{
    return PROC_UIO(curproc);
}

/** Returns the caller's user ID. */
uid_t caller_uid(void)
{
    return curproc->uid;
}

/** Returns the caller's group ID. */
gid_t caller_gid(void)
{
    return curproc->gid;
}

/** Returns whether the caller is the superuser. */
int caller_is_root(void)
{
    return curproc->uid == 0;
}

/** Returns the caller's process ID. */
pid_t caller_pid(void)
{
    return curproc->pid;
}
