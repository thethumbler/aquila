#ifndef _FS_DEVNO_H
#define _FS_DEVNO_H

#include <core/system.h>

/*
 * Device numbers: what a vnode's `rdev` is (a device node's), and what
 * `stat()` reports. A number is its driver's major and the device's minor
 * (the device layer finds the driver by the major, dev/dev.h).
 */

#define DEV(major, minor) ((dev_t)(((major) & 0xFF) << 8) | ((minor) & 0xFF))
#define DEV_MAJOR(dev)    ((devid_t)(((dev) >> 8) & 0xFF))
#define DEV_MINOR(dev)    ((devid_t)(((dev) >> 0) & 0xFF))

#endif /* ! _FS_DEVNO_H */
