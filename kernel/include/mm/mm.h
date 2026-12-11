#ifndef _MM_MM_H
#define _MM_MM_H

#include <core/system.h>

/* Physical memory, and page faults (mm/mm.c, mm/fault.c). */

/* An address rounded down, or up, to a page. */
#define PAGE_ALIGN(ptr) ((ptr) & ~PAGE_MASK)
#define PAGE_ROUND(ptr) (((ptr) + PAGE_MASK) & ~PAGE_MASK)

#include <boot/boot.h>

/* What a page fault is: a page was mapped there; a read, a write or an
 * instruction fetch; from user mode. */
#define PF_PRESENT  0x001
#define PF_READ     0x002
#define PF_WRITE    0x004
#define PF_EXEC     0x008
#define PF_USER     0x010

struct pmap;

/* How much memory there is, and what it is used for. */
struct mm_stats {
    size_t total;           /* RAM, in bytes */
    size_t used;            /* of it, what isn't free */
    size_t kvmem_used;      /* what the kernel's allocator holds in objects */
    size_t kvmem_objs;      /* how many objects */
    size_t slab_used;       /* what the slabs' pages are */
};

void   mm_stats(struct mm_stats *stats);

/* How many free blocks of an order (a page's size times two to the order)
 * a zone (`BUDDY_ZONE_*`) has. */
size_t mm_free_blocks(int zone, int order);

/* Memory the allocators' own tables take at boot (mm/mm.c). */
void *mm_boot_alloc(size_t size, size_t align);

/* The counters behind mm_stats() (mm/buddy.c, mm/kvmem.c, mm/slab.c). */
extern size_t k_total_mem, k_used_mem, kvmem_used, kvmem_obj_cnt, slab_used;

/* Sets up physical memory at boot. */
void mm_setup(struct boot *boot);

/* Allocates and frees pages, and counts their references. */
struct vm_page *mm_page_alloc(void);
void   mm_page_incref(paddr_t paddr);
void   mm_page_decref(paddr_t paddr);
size_t mm_page_ref(paddr_t paddr);
void mm_page_dealloc(paddr_t paddr);

/* Memory that is only borrowed, and given back when there is none left:
 * `reclaim()` frees up to `want` pages, and returns how many it freed
 * (the page cache's, fs/vm_object.c). */
int  mm_shrinker_register(size_t (*reclaim)(size_t want));

/* Maps and unmaps pages in an address space. */
int  mm_page_map(struct pmap *pmap, vaddr_t vaddr, paddr_t paddr, int flags);
int  mm_map(struct pmap *pmap, paddr_t paddr, vaddr_t vaddr, size_t size, int flags);
void mm_unmap_full(struct pmap *pmap, vaddr_t vaddr, size_t size);

/* Handles a page fault in the current process. */
struct vm_space;
int  mm_page_fault(struct vm_space *vm_space, vaddr_t vaddr, int flags);

#endif /* !_MM_MM_H */
