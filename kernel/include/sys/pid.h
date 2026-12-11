#ifndef _SYS_PID_H
#define _SYS_PID_H

#include <core/system.h>

/*
 * Processes found by their ID (sys/proc.c), for a driver that remembers a
 * process that asked for something (a terminal in `VT_PROCESS` mode) and
 * must not keep a pointer to it, which is freed when the process ends.
 */

/* whether a process with this ID is running */
int pid_alive(pid_t pid);

/* sends it a signal: 0, `-ESRCH` if there is none, `-EINVAL` for a signal
 * that isn't one */
int pid_signal(pid_t pid, int signal);

#endif /* ! _SYS_PID_H */
