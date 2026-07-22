#ifndef TCPGECKO_UTILITIES_H
#define TCPGECKO_UTILITIES_H

#include "utils/logger.h"
#include "kernel.h"
#include <stddef.h> /* size_t */

void writeCode(unsigned int address, unsigned int instruction) {
	unsigned int *pointer = (unsigned int *) (address + 0xA0000000);
	*pointer = instruction;
	DCFlushRange(pointer, 4);
	ICInvalidateRange(pointer, 4);
}

void patchFunction(char *function, char *patchBytes, unsigned int patchBytesSize, int functionOffset) {
	DEBUG_FUNCTION_LINE("Patching function...");
	void *patchAddress = function + functionOffset;
	DEBUG_FUNCTION_LINE("Patch address: %p", patchAddress);
	kernelCopyInt((unsigned char *) patchAddress, (unsigned char *) patchBytes, patchBytesSize);
	DEBUG_FUNCTION_LINE("Successfully patched!");
}

int memoryCompare(const void *s1, const void *s2, size_t n) {
	const unsigned char *p1 = static_cast<const unsigned char *>(s1);
	const unsigned char *p2 = static_cast<const unsigned char *>(s2);
	while (n--)
		if (*p1 != *p2)
			return *p1 - *p2;
		else
			p1++, p2++;
	return 0;
}

#endif