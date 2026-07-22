#pragma once

#include <atomic>
#include <coreinit/cache.h>
#include <coreinit/debug.h>
#include <coreinit/memorymap.h>
#include <coreinit/thread.h>
#include <mutex>
#include <string.h>
#include "assertions.h"
#include "TCPGeckoControl.hpp"
#include "tcp_gecko.h"
#include "tcpgecko/libs/kernel/syscalls.h"
#include "utils/CThread.h"
#include "utils/logger.h"

// The kernel copy syscall needs a stable source address. Always stage data in
// this global buffer before translating the address and invoking the syscall.
alignas(0x40) static unsigned char kernelCopyStagingBuffer[DATA_BUFFER_SIZE];
static std::mutex kernelCopyStagingMutex;

void kernelCopyData(unsigned char *destinationBuffer, const unsigned char *sourceBuffer, unsigned int length) {
	std::lock_guard<std::mutex> lock(kernelCopyStagingMutex);

	unsigned int offset = 0;
	while (offset < length) {
		const unsigned int remaining = length - offset;
		const unsigned int chunkSize =
				remaining > sizeof(kernelCopyStagingBuffer) ? sizeof(kernelCopyStagingBuffer) : remaining;

		memcpy(kernelCopyStagingBuffer, sourceBuffer + offset, chunkSize);
		DCFlushRange(kernelCopyStagingBuffer, chunkSize);

		unsigned char *chunkDestination = destinationBuffer + offset;
		SC0x25_KernelCopyData(OSEffectiveToPhysical((uint32_t) chunkDestination),
							  OSEffectiveToPhysical((uint32_t) kernelCopyStagingBuffer),
							  chunkSize);
		DCFlushRange(chunkDestination, chunkSize);

		offset += chunkSize;
	}
}

unsigned char *kernelCopyBuffer[sizeof(int)];

void kernelCopyInt(unsigned char *destinationBuffer, unsigned char *sourceBuffer, unsigned int length) {
	memcpy(kernelCopyBuffer, sourceBuffer, length);
	unsigned int destinationAddress = (unsigned int) OSEffectiveToPhysical((uint32_t)destinationBuffer);
	SC0x25_KernelCopyData(destinationAddress, OSEffectiveToPhysical((unsigned int)&kernelCopyBuffer), length);
	DCFlushRange(destinationBuffer, (unsigned int) length);
}

void writeKernelMemory(const void *address, unsigned int value) {
	((int *) kernelCopyBuffer)[0] = value;
	kernelCopyInt((unsigned char *) address, (unsigned char *) kernelCopyBuffer, sizeof(int));
}

int readKernelMemory(const void *address) {
	// For addresses in that range use Chadderz' function to avoid crashing
	if (address > (const void *) 0xF0000000) {
		return kern_read(address);
	}

	unsigned char *readBuffer[sizeof(int)];
	kernelCopyInt((unsigned char *) readBuffer, (unsigned char *) address, sizeof(int));

	return ((int *) readBuffer)[0];
}

#define KERNEL_COPY_SOURCE_ADDRESS 0x10100000

CThread *kernelCopyServiceThread = nullptr;
std::atomic_bool kernelCopyServiceRunning{false};

int kernelCopyService(CThread *cThread, void *arg) {
	while (kernelCopyServiceRunning.load()) {
		cThread->setThreadPriority(TCPGeckoThreadPriority);
		// Read the destination address from the source address
		int destinationAddress = *(int *) KERNEL_COPY_SOURCE_ADDRESS;

		// Avoid crashing
		if (OSIsAddressValid((uint32_t) destinationAddress)) {
			// Perform memory copy
			unsigned char *valueBuffer = (unsigned char *) (KERNEL_COPY_SOURCE_ADDRESS + 4);
			kernelCopyInt((unsigned char *) destinationAddress, valueBuffer, 4);

			// "Consume" address and value for synchronization with the code handler for instance
			*(int *) KERNEL_COPY_SOURCE_ADDRESS = 0;
			*(((int *) KERNEL_COPY_SOURCE_ADDRESS) + 1) = 0;
		}
		OSSleepTicks(OSMicrosecondsToTicks(1000));
	}
	return 0;
}

void startKernelCopyService() {
	if (kernelCopyServiceThread != nullptr) {
		return;
	}

	kernelCopyServiceRunning.store(true);
	kernelCopyServiceThread = CThread::create(kernelCopyService, nullptr, CThread::eAttributeNone, 0);
	if (kernelCopyServiceThread == nullptr || kernelCopyServiceThread->getThread() == nullptr) {
		delete kernelCopyServiceThread;
		kernelCopyServiceThread = nullptr;
		kernelCopyServiceRunning.store(false);
		return;
	}
	OSMemoryBarrier();
	kernelCopyServiceThread->resumeThread();
}

void stopKernelCopyService() {
	kernelCopyServiceRunning.store(false);
	if (kernelCopyServiceThread != nullptr) {
		delete kernelCopyServiceThread;
		OSMemoryBarrier();
		kernelCopyServiceThread = nullptr;
	}
}

#define MINIMUM_KERNEL_COMPARE_LENGTH 4
#define KERNEL_MEMORY_COMPARE_STEP_SIZE 1

#include "tcpgecko/libs/kernel/syscalls.h"

int kernelMemoryCompare(const char *sourceBuffer,
						const char *destinationBuffer,
						int length) {
	if (length < MINIMUM_KERNEL_COMPARE_LENGTH) {
		ASSERT_MINIMUM_HOLDS(length, MINIMUM_KERNEL_COMPARE_LENGTH, "length");
	}

	bool loopEntered = false;
	while (kern_read(sourceBuffer) == kern_read(destinationBuffer)) {
		loopEntered = true;
		sourceBuffer = (char *) sourceBuffer + KERNEL_MEMORY_COMPARE_STEP_SIZE;
		destinationBuffer = (char *) destinationBuffer + KERNEL_MEMORY_COMPARE_STEP_SIZE;
		length -= KERNEL_MEMORY_COMPARE_STEP_SIZE;

		if (length <= MINIMUM_KERNEL_COMPARE_LENGTH - 1) {
			break;
		}
	}

	if (loopEntered) {
		sourceBuffer -= KERNEL_MEMORY_COMPARE_STEP_SIZE;
		destinationBuffer -= KERNEL_MEMORY_COMPARE_STEP_SIZE;
	}

	return kern_read(sourceBuffer) - kern_read(destinationBuffer);
}

void executeAssembly(unsigned char buffer[], unsigned int size) {
	// Write the assembly to an executable code region
	int destinationAddress = 0x10000000 - size;
	kernelCopyData((unsigned char *) destinationAddress, buffer, size);

	// Execute the assembly from there
	void (*function)() = (void (*)()) destinationAddress;
	function();

	// Clear the memory contents again
	memset((void *) buffer, 0, size);
	kernelCopyData((unsigned char *) destinationAddress, buffer, size);
}
