/** \file
 * Job control: a session's controlling terminal and foreground process
 * group (sys/jobctl.h). The terminal's driver (dev/tty/) calls these
 * with a handle of its own, and is called back through `ctty_ops`; the
 * session's and the process groups' fields are changed only here and in
 * proc.c, where they end.
 */

#include <core/system.h>
#include <sys/jobctl.h>
#include <sys/proc.h>
#include <sys/sched.h>
#include <sys/signal.h>

#include <aquila/errno.h>

/**
 * Makes a terminal the controlling terminal of a process's session, and
 * the process's group its foreground group. Only a session leader that
 * has none can take one. (That no other session has the terminal is the
 * terminal's to check.)
 *
 * @param proc  the process
 * @param ctty  the terminal's handle
 * @param ops   how to tell it
 * @return 0, or `-EPERM`
 */
int session_ctty_acquire(struct proc *proc, void *ctty, const struct ctty_ops *ops)
{
    struct session *session = proc->pgrp->session;

    if (session->leader != proc || session->ctty)
        return -EPERM;

    session->ctty = ctty;
    session->ctty_ops = ops;
    session->fg = proc->pgrp;

    ops->attach(ctty, session);
    return 0;
}

/**
 * Lets go of a session's controlling terminal, without a hangup: the
 * link is cut, on both sides. For when the session has no process group
 * left.
 *
 * @param session  the session
 */
void session_ctty_detach(struct session *session)
{
    if (!session->ctty)
        return;

    void *ctty = session->ctty;

    session->ctty = NULL;
    session->fg = NULL;
    session->ctty_ops->detach(ctty);
}

/**
 * Hangs up a session's controlling terminal, when its leader exited or
 * the terminal goes away: the foreground group gets `SIGHUP` (and
 * `SIGCONT`, in case it was stopped), and the terminal belongs to no
 * session anymore. Does nothing without one.
 *
 * @param session  the session
 */
void session_ctty_release(struct session *session)
{
    if (!session->ctty)
        return;

    if (session->fg) {
        signal_pgrp_send(session->fg, SIGHUP);
        signal_pgrp_send(session->fg, SIGCONT);
    }

    session_ctty_detach(session);
}

/**
 * Returns a process's controlling terminal's handle, or NULL.
 */
void *session_ctty(struct proc *proc)
{
    return proc->pgrp->session->ctty;
}

/** Returns a session's ID. */
pid_t session_sid(struct session *session)
{
    return session->sid;
}

/**
 * Returns a session's foreground process group's ID, or 0 if it has
 * none.
 */
pid_t session_fg_get(struct session *session)
{
    return session->fg ? session->fg->pgid : 0;
}

/**
 * Makes one of a session's process groups its foreground group.
 *
 * @param session  the session
 * @param pgid     the group's ID
 * @return 0, or `-EPERM` if the session has no such group
 */
int session_fg_set(struct session *session, pid_t pgid)
{
    queue_for (node, session->pgps) {
        struct pgroup *pg = node->value;

        if (pg->pgid == pgid) {
            session->fg = pg;
            return 0;
        }
    }

    return -EPERM;
}

/**
 * Sends a signal to a session's foreground group, if it has one. The
 * signal is only queued: this can be called from a driver's interrupt.
 */
void session_fg_signal(struct session *session, int sig)
{
    if (session && session->fg)
        signal_pgrp_send(session->fg, sig);
}

/** Called when a process group ends: if it was its session's foreground
 * group, there is none. */
void session_fg_drop(struct session *session, struct pgroup *pgrp)
{
    if (session->fg == pgrp)
        session->fg = NULL;
}

/**
 * Stops a background process that reads the controlling terminal, writes
 * it or changes it: if the current process is of the terminal's session
 * but not of its foreground group, its group gets the signal and stops
 * until it is continued in the foreground. (Writes are only stopped when
 * the terminal says so, `TOSTOP`, which the caller checks.)
 *
 * @param session  the terminal's session, or NULL if it has none
 * @param sig      `SIGTTIN` for a read, `SIGTTOU` for a write or a change
 * @return 0 if the process may go on; `-ERESTARTSYS` once the signal is
 *         sent (the call returns, the group stops on its way out, and the
 *         call is made again once it is continued); or `-EIO` for a read
 *         with `SIGTTIN` ignored or blocked, or from an orphaned group
 */
int session_background(struct session *session, int sig)
{
    struct proc *proc = curproc;

    if (session && proc->pgrp->session == session &&
        session->fg && proc->pgrp != session->fg) {
        if ((curthread->sigmask & (1UL << sig)) || proc->sigaction[sig].sa_handler == SIG_IGN)
            return sig == SIGTTIN ? -EIO : 0;

        /* an orphaned group isn't stopped: no one would continue it */
        if (pgrp_orphaned(proc->pgrp, NULL))
            return -EIO;

        signal_pgrp_send(proc->pgrp, sig);
        return -ERESTARTSYS;
    }

    return 0;
}
