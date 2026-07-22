#pragma once

#include <coreinit/dynload.h>
#include "utils/logger.h"
#include "assertions.h"
#include "tcpgecko/libs/common/fs_defs.h"
#include "kernel.h"

int (*AVMGetDRCScanMode)(int);

unsigned long getConsoleStatePatchAddress() {
	if (AVMGetDRCScanMode) {
		DEBUG_FUNCTION_LINE("Already acquired!");
	} else {
		// Acquire the RPL and function
		DEBUG_FUNCTION_LINE("Acquiring...");
		unsigned int avm_handle;
		OSDynLoad_Acquire("avm.rpl", (void**)(&avm_handle));
		ASSERT_ALLOCATED(avm_handle, "avm.rpl")
		OSDynLoad_FindExport((void*) avm_handle, OS_DYNLOAD_EXPORT_FUNC, "AVMGetDRCScanMode", (void**)(&AVMGetDRCScanMode));
		ASSERT_ALLOCATED(AVMGetDRCScanMode, "AVMGetDRCScanMode")
		DEBUG_FUNCTION_LINE("Acquired!");
	}

	return (unsigned long) ((char *) AVMGetDRCScanMode + 0x44);
}

typedef enum {
	PAUSED = 0x38000001,
	RUNNING = 0x38000000
} ConsoleState;

void writeConsoleState(ConsoleState state) {
	// Get the value to write
	int patchValue = state;
	DEBUG_FUNCTION_LINE("Patch value: %x", patchValue);

	// Write the value
	unsigned int patchAddress = getConsoleStatePatchAddress();
	DEBUG_FUNCTION_LINE("Patch address: %x", patchAddress);
	kernelCopyData((unsigned char *) patchAddress, (unsigned char *) &patchValue, 4);
}

bool isConsolePaused() {
	unsigned int patchAddress = getConsoleStatePatchAddress();
	DEBUG_FUNCTION_LINE("Patch address: %x", patchAddress);
	int value = *(unsigned int *) patchAddress;

	return value == PAUSED;
}