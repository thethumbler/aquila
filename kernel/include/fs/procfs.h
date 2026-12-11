#ifndef _FS_PROCFS_H
#define _FS_PROCFS_H

#include <core/system.h>

/* procfs (fs/procfs/): what the kernel shows in /proc. A subsystem adds its
 * own file to the top directory with procfs_register(), so that procfs
 * needn't know of it. */

int procfs_register(char *name, ssize_t (*read)(off_t off, size_t size, char *buf));

#endif /* ! _FS_PROCFS_H */
