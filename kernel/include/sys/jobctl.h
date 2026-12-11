#ifndef _SYS_JOBCTL_H
#define _SYS_JOBCTL_H

#include <core/system.h>
#include <sys/proc.h>

/*
 * Job control (sys/jobctl.c): a session's controlling terminal, and the
 * session's foreground process group, the one that may read the terminal.
 *
 * The session, its process groups and their link to a terminal belong to
 * the process layer; a terminal only asks. The terminal's driver gives
 * the process layer an opaque handle (what it passes back) and the
 * `ctty_ops` it is told by, and never touches a session or a process
 * group's fields. The link goes both ways, and these functions are the
 * only ones that change it: `session_ctty_acquire()` and
 * `session_ctty_release()` call the terminal's `attach` and `detach`, so
 * the terminal always knows whether it has a session.
 *
 * A session has at most one controlling terminal, a terminal at most one
 * session. See docs/kernel/processes.md.
 */

/** What the process layer tells a controlling terminal. */
struct ctty_ops {
    /** the terminal became `session`'s controlling terminal */
    void (*attach)(void *ctty, struct session *session);

    /** it isn't anymore (its session ended, or it was hung up) */
    void (*detach)(void *ctty);
};

/* the link */
int     session_ctty_acquire(struct proc *proc, void *ctty, const struct ctty_ops *ops);
void    session_ctty_release(struct session *session);
void   *session_ctty(struct proc *proc);
pid_t   session_sid(struct session *session);

/* the foreground group */
pid_t   session_fg_get(struct session *session);
int     session_fg_set(struct session *session, pid_t pgid);
void    session_fg_signal(struct session *session, int sig);
int     session_background(struct session *session, int sig);

/* from proc.c, where sessions and process groups end */
void    session_ctty_detach(struct session *session);
void    session_fg_drop(struct session *session, struct pgroup *pgrp);

#endif /* ! _SYS_JOBCTL_H */
