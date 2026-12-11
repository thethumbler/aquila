#ifndef _AARCH64_CONFIG_H
#define _AARCH64_CONFIG_H

/* aarch64's build-time settings, completing the kernel's config.h. */

#define ARCH AARCH64
#define ARCH_BITS 64

#define UTSNAME_MACHINE  "aarch64"

/* The ELF class (bits) and machine of the programs it runs, and of its own
 * file (sys/elf.h, sys/binfmt/elf.c). */
#define ELF_BITS         64
#define ELF_CLASS        2        /* ELFCLASS64 */
#define ELF_MACHINE      0x00B7   /* EM_AARCH64 */

#include_next <config.h>

#endif /* ! _AARCH64_CONFIG_H */
