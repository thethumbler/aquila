/** \file
 * Mounting: a filesystem on a directory, by type (`mount()`), and the
 * root filesystem from a disk partition. `/proc/mounts` lists the mounts.
 */

#include <core/system.h>
#include <core/string.h>
#include <fs/vfs.h>
#include <fs/pagecache.h>
#include <mm/vm.h>
#include <fs/devfs.h>
#include <ds/queue.h>

/* the mounts, for /proc/mounts */
struct queue *mounts = QUEUE_NEW();

MALLOC_DEFINE(M_MOUNTPOINT, "mountpoint", "mount point structure");

/**
 * Mounts a filesystem of a type on a directory, for `mount()`.
 *
 * @param type   the filesystem's name (`"ext2"`, `"procfs"`, ...)
 * @param dir    the directory's path
 * @param flags  passed on to the filesystem
 * @param data   the filesystem's arguments (its device, its options)
 * @param uio    who is asking
 * @return 0, `-EINVAL` for an unknown type, `-ENOTDIR`, `-EBUSY` if
 *         something is mounted there already, or the filesystem's error
 */
int vfs_mount(const char *type, const char *dir, int flags, void *data, struct uio *uio)
{
    struct fs *fs = NULL;

    /* find the filesystem */
    for (struct fs_list *entry = registered_fs; entry; entry = entry->next) {
        if (!strcmp(entry->name, type)) {
            fs = entry->fs;
            break;
        }
    }

    if (!fs)
        return -EINVAL;

    /* the directory it goes on */
    struct vnode *covered = NULL;
    int err;

    if ((err = vfs_lookup(dir, uio, &covered)))
        return err;

    if (!S_ISDIR(covered->mode)) {
        vfs_close(covered);
        return -ENOTDIR;
    }

    if (covered->mounted) {
        vfs_close(covered);
        return -EBUSY;
    }

    /* where it is, for /proc/mounts */
    char *path = kmalloc(1024, &M_BUFFER, 0);

    if (!path || vfs_vnode_path(covered, NULL, path, 1024))
        err = path ? -ENAMETOOLONG : -ENOMEM;
    else
        err = fs->mount(covered, flags, data);

    /* a filesystem on a disk: the page cache's flusher writes back what's
     * written to its files through shared mappings */
    if (err == 0 && fs->cached)
        vm_cache_flusher_start();

    /* record the mount for /proc/mounts; with no memory for that, the
     * mount stays but isn't listed, and a name that couldn't be copied
     * shows as "?" */
    struct mountpoint *mp;

    if (err == 0 && (mp = kmalloc(sizeof(struct mountpoint), &M_MOUNTPOINT, 0))) {
        struct {
            char *dev;
            char *opt;
        } *args = data;

        const char *dev = (args && args->dev) ? strdup(args->dev) : "none";
        const char *t = strdup(type), *p = strdup(path);

        mp->dev  = dev ? dev : "?";
        mp->type = t ? t : "?";
        mp->path = p ? p : "?";
        mp->options = "";

        if (!enqueue(mounts, mp))
            kfree(mp);
    }

    kfree(path);
    vfs_close(covered);

    return err;
}

/**
 * Mounts the root filesystem from a block device (the `root=/dev/hda2`
 * kernel argument, which the device layer turns into a number). There are
 * no device nodes yet at boot, so the device's vnode is made here, as the
 * RAM disk's is.
 *
 * @param rdev  the device's number
 * @param type  the filesystem's type (`rootfstype=`), or NULL for ext2
 * @return 0, `-EINVAL` for an unknown type, or the filesystem's error
 */
int vfs_mount_root_dev(dev_t rdev, const char *type)
{
    struct fs *fs = NULL;
    int err;

    if (!type)
        type = "ext2";

    for (struct fs_list *entry = registered_fs; entry; entry = entry->next) {
        if (!strcmp(entry->name, type)) {
            fs = entry->fs;
            break;
        }
    }

    if (!fs || !fs->load)
        return -EINVAL;

    struct vnode *dev = kmalloc(sizeof(struct vnode), &M_VNODE, M_ZERO);
    if (!dev) return -ENOMEM;

    dev->mode = S_IFBLK;
    dev->rdev = rdev;
    dev->fs   = &devfs;
    dev->ref  = 1;

    struct vnode *root = NULL;

    if ((err = fs->load(dev, &root))) {
        kfree(dev);
        return err;
    }

    printk("kernel: root is device %d:%d (%s)\n", DEV_MAJOR(rdev), DEV_MINOR(rdev), type);

    if (fs->cached)
        vm_cache_flusher_start();

    return vfs_mount_root(root);
}
