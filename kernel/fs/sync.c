/** \file
 * Syncing vnodes and filesystems to their disks. None of it is
 * implemented yet: writes go to the disk (through the block cache) when
 * they are made.
 */

#include <core/system.h>
#include <fs/vfs.h>
#include <aquila/errno.h>

/**
 * Would write a vnode's data and metadata to its disk. Not implemented.
 *
 * @param vnode  the vnode
 * @param mode   what to sync
 * @return `-ENOTSUP`
 */
int vfs_vsync(struct vnode *vnode, int mode)
{
    return -ENOTSUP;
}

/**
 * Would write a filesystem's data and metadata to its disk. Not
 * implemented.
 *
 * @param super  the filesystem's root vnode
 * @param mode   what to sync
 * @return `-ENOTSUP`
 */
int vfs_fssync(struct vnode *super, int mode)
{
    return -ENOTSUP;
}

/**
 * Would write every filesystem's data and metadata to its disk. Not
 * implemented.
 *
 * @param mode  what to sync
 * @return `-ENOTSUP`
 */
int vfs_sync(int mode)
{
    return -ENOTSUP;
}

static int (*media_sync)(void);

/**
 * Registers what writes the disks' cached writes to the media, which the
 * device layer knows how to do.
 *
 * @param sync  the function
 */
void vfs_media_sync_register(int (*sync)(void))
{
    media_sync = sync;
}

/**
 * Has the disks write what their caches hold to the media (all of it: the
 * caches don't know whose it is), for `sync()`, `fsync()`, `msync()` and
 * before the system stops.
 *
 * @return 0, or a negative errno if a write failed
 */
int vfs_media_sync(void)
{
    return media_sync ? media_sync() : 0;
}
