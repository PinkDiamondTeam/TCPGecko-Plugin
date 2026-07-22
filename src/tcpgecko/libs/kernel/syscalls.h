#ifndef __SYSCALLS_H_
#define __SYSCALLS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <gctypes.h>

void SC0x25_KernelCopyData(unsigned int phys_dst, unsigned int phys_src, unsigned int length);

uint32_t __attribute__ ((noinline)) kern_read(const void *addr);

void __attribute__ ((noinline)) kern_write(void *addr, uint32_t value);

#ifdef __cplusplus
}
#endif

#endif