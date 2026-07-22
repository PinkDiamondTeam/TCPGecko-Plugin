#include "tcpgecko/libs/common/os_defs.h"
#include "tcpgecko/libs/common/common.h"
#include "utils/logger.h"
#include "syscalls.h"

void SC0x25_KernelCopyData(unsigned int phys_dst, unsigned int phys_src, unsigned int length)
{
	asm volatile
	(
		"li 0, 0x2500\n"
		"sc\n"
		"blr\n"
	);
}

/* Read a 32-bit word with kernel permissions */
uint32_t __attribute__ ((noinline)) kern_read(const void *addr) {
	uint32_t result;
	asm volatile (
	"li 3,1\n"
			"li 4,0\n"
			"li 5,0\n"
			"li 6,0\n"
			"li 7,0\n"
			"lis 8,1\n"
			"mr 9,%1\n"
			"li 0,0x3400\n"
			"mr %0,1\n"
			"sc\n"
			"nop\n"
			"mr 1,%0\n"
			"mr %0,3\n"
	:    "=r"(result)
	:    "b"(addr)
	:    "memory", "ctr", "lr", "0", "3", "4", "5", "6", "7", "8", "9", "10",
	"11", "12"
	);

	return result;
}

/* Write a 32-bit word with kernel permissions */
void __attribute__ ((noinline)) kern_write(void *addr, uint32_t value) {
	asm volatile (
	"li 3,1\n"
			"li 4,0\n"
			"mr 5,%1\n"
			"li 6,0\n"
			"li 7,0\n"
			"lis 8,1\n"
			"mr 9,%0\n"
			"mr %1,1\n"
			"li 0,0x3500\n"
			"sc\n"
			"nop\n"
			"mr 1,%1\n"
	:
	:    "r"(addr), "r"(value)
	:    "memory", "ctr", "lr", "0", "3", "4", "5", "6", "7", "8", "9", "10",
	"11", "12"
	);
}