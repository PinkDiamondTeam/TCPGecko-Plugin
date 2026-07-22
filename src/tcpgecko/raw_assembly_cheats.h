#pragma once

#include "code_handler_mode.h"
#include "kernel.h"

#define ENDING_ADDRESS 0x10000000
unsigned int assemblySize = 0;

unsigned int getStartAddress() {
	return ENDING_ADDRESS - assemblySize;
}

void persistAssembly(unsigned char buffer[], unsigned int size) {
	assemblySize = size;

	// Write the assembly to an executable code region
	unsigned int startAddress = getStartAddress();
	kernelCopyData((unsigned char *) startAddress, buffer, assemblySize);
}

void executeAssembly() {
	int startAddress = getStartAddress();
	DEBUG_FUNCTION_LINE("[Execute assembly] Start address: %i", startAddress);
	void (*function)() = (void (*)()) startAddress;
	function();
	DEBUG_FUNCTION_LINE("[Execute assembly] Executed!");
}

void clearAssembly() {
	assemblySize = 0;
	DEBUG_FUNCTION_LINE("[Clear assembly] Assembly size 0\n");
}
