#ifndef _FS_PAGECACHE_H
#define _FS_PAGECACHE_H

#include <core/system.h>
#include <fs/vfs.h>
#include <mm/vm.h>

/*
 * The page cache (fs/vm_object.c): a file's pages in memory, kept by its
 * vnode's vm object. Its pager (`vnode_pager`) is what `mm` asks for the
 * pages, and it takes memory back when `mm` is out of it
 * (`mm_shrinker_register()`). See docs/kernel/memory.md.
 */

/* a vnode's vm object, made the first time */
struct vm_object *vm_object_vnode(struct vnode *vnode);

/* the vnode an object is the pages of, or NULL if it isn't a file's */
struct vnode *vnode_of_object(struct vm_object *vm_object);

/* what changed in a file's range, and a file that is freed */
void vnode_pages_update(struct vnode *vnode, off_t start, off_t end);
void vnode_pages_free(struct vnode *vnode);

ssize_t vm_cache_read(struct vnode *vnode, off_t off, struct iobuf *io);
size_t vm_cache_pages(void);
size_t vm_cache_dirty_pages(void);
int  vm_cache_flush(struct vnode *vnode);
int  vm_cache_flush_all(void);
void vm_cache_flusher_start(void);
int  vfs_flusher_add(void (*periodic)(void));

#endif /* ! _FS_PAGECACHE_H */
