#ifndef _SYS_WAITQ_H
#define _SYS_WAITQ_H

#include <stdint.h>
#include <ds/list.h>

struct thread;

/*
 * A wait queue holds the threads sleeping until something happens: data
 * to read, room to write, a child to exit, a disk transfer to finish. A
 * thread sleeps on one with waitq_sleep(); whatever it waits for wakes
 * them all up with waitq_wakeup() when it happens, and each thread looks
 * again. See sys/waitq.c.
 *
 * The threads are linked through their `run_link`, which is on the ready
 * list instead while they can run, so going to sleep or waking up
 * allocates nothing. `{0}` initializes a wait queue.
 */
struct waitq {
    struct list threads;
};

/* Puts the current thread to sleep until woken up, or until a signal. */
int  waitq_sleep(struct waitq *waitq);

/* Puts the current thread to sleep until woken up, whatever signals come. */
void waitq_sleep_unint(struct waitq *waitq);

/* Puts the current thread to sleep until woken up, a signal, or a deadline
 * (`arch_rtime_ns()` time, 0 for none). Returns 0 if woken up, 1 if the
 * deadline passed, or -ERESTARTSYS if a signal came. */
int  waitq_sleep_until(struct waitq *waitq, uint64_t until);

/* Whether the caller may sleep: processes run, and it is a thread (at
 * boot only the kernel runs, and an interrupt or the idle loop has no
 * thread to put to sleep). A driver polls instead when it can't. */
int  waitq_can_sleep(void);

/* Wakes up every thread on `waitq`, and every thread polling it. */
void waitq_wakeup(struct waitq *waitq);

/* Wakes up every thread on `waitq`, but not the threads polling it. */
void waitq_wakeup_nopoll(struct waitq *waitq);

/* Wakes up `thread`, if it is sleeping on a wait queue. */
void waitq_wake_thread(struct thread *thread);

/* Registers a wait queue that the current thread, in select() or poll(),
 * waits for (NULL: any). */
int  waitq_poll_register(struct waitq *waitq);

/* Removes the registrations of `thread`. */
void waitq_poll_unregister(struct thread *thread);

#endif /* ! _SYS_WAITQ_H */
