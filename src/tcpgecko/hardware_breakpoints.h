#include <stdbool.h>
#include "tcpgecko/libs/system/exception_handler.h"
#include "tcpgecko/libs/common/common.h"
#include "utils/logger.h"
#include "software_breakpoints.h"

#ifndef TCPGECKO_HARDWARE_BREAKPOINTS_H
#define TCPGECKO_HARDWARE_BREAKPOINTS_H

#ifdef __cplusplus
extern "C" {
#endif

/*	Fix a gap in exception_handler.h
    Yes, this is the dsisr.
*/
#define dsisr exception_specific0
#define DSISR_DABR_MATCH 0x400000

extern /* kernelmode */ void KernelSetDABR(unsigned int dabr);

extern void SC0x2D_KernelSetDABR(unsigned int dabr);

static void RegisterDataBreakpointHandler(unsigned char (*breakpointHandler)(OSContext *ctx));

static void DataBreakpoints_Install();

static int DataBreakpoints_DSIHandler(OSContext *ctx);

static unsigned char (*bHandler)(OSContext *ctx);

static void RegisterDataBreakpointHandler(unsigned char (*breakpointHandler)(OSContext *ctx)) {
	bHandler = breakpointHandler;
}

static inline int getDABRAddress(void *interruptedContext) {
	OSContext *context = (OSContext *) interruptedContext;
	return (int) context->srr0; // Offset 0xA4
}

unsigned char basicDABRBreakpointHandler(OSContext *context) {
	// DEBUG_FUNCTION_LINE("Getting DABR address");
	int address = getDABRAddress(context);
	// DEBUG_FUNCTION_LINE("Got DABR address: %08x", address);

	if (OSIsAddressValid(address)) {
		// DEBUG_FUNCTION_LINE("Data breakpoint address: %x08", address);
	} else {
		// DEBUG_FUNCTION_LINE("Data breakpoint invalid address: %x08", address);
	}

	return 0;
}

static void SetDataBreakpoint(unsigned int address, bool read, bool write) {
	// DEBUG_FUNCTION_LINE("Before installing...");
	DataBreakpoints_Install();
	// DEBUG_FUNCTION_LINE("After installing...");
	RegisterDataBreakpointHandler(basicDABRBreakpointHandler);
	// DEBUG_FUNCTION_LINE("After registering...");

	unsigned int dabr = address & ~0b00000111; //GCC \o/
	// DEBUG_FUNCTION_LINE("DABR 1: %08x", dabr);
	dabr |= 0b00000100; //enable translation
	// DEBUG_FUNCTION_LINE("DABR 2: %08x", dabr);
	if (read) {
		dabr |= 0b00000001; //break on read
		// DEBUG_FUNCTION_LINE("DABR 3: %08x", dabr);
	}
	if (write) {
		dabr |= 0b00000010; //break on write
		// DEBUG_FUNCTION_LINE("DABR 4: %08x", dabr);
	}

	// DEBUG_FUNCTION_LINE("Setting DABR...");
	SC0x2D_KernelSetDABR(dabr);
	// DEBUG_FUNCTION_LINE("DABR set!");
}

static int DataBreakpoints_DSIHandler(OSContext *ctx) {
	// DEBUG_FUNCTION_LINE("DSI handler");
	/*OSContext *context = (OSContext *) ctx;
	if (context->dsisr & DSISR_DABR_MATCH) {
		// DEBUG_FUNCTION_LINE("Running BP handler");
		if (bHandler) {
			return bHandler(context);
		}
	}*/

	// DEBUG_FUNCTION_LINE("DSI exception");
	return dsi_exception_cb(ctx);
}

static void DataBreakpoints_Install() {
	//kern_write((void *) (OS_SPECIFICS->addr_KernSyscallTbl1 + (0x2D * 4)), (unsigned int) &KernelSetDABR);
	//kern_write((void *) (OS_SPECIFICS->addr_KernSyscallTbl2 + (0x2D * 4)), (unsigned int) &KernelSetDABR);
	//kern_write((void *) (OS_SPECIFICS->addr_KernSyscallTbl3 + (0x2D * 4)), (unsigned int) &KernelSetDABR);
	//kern_write((void *) (OS_SPECIFICS->addr_KernSyscallTbl4 + (0x2D * 4)), (unsigned int) &KernelSetDABR);
	//kern_write((void *) (OS_SPECIFICS->addr_KernSyscallTbl5 + (0x2D * 4)), (unsigned int) &KernelSetDABR);

	OSSetExceptionCallback(OSExceptionType::OS_EXCEPTION_TYPE_DSI, &DataBreakpoints_DSIHandler);
}

// Special purpose registers
#define IABR 0x3F2
#define DABR 0x3F5

// http://www.ds.ewi.tudelft.nl/vakken/in1006/instruction-set/mtspr.html
#define mtspr(spr, value)                        \
    __asm__ __volatile__ ("mtspr %0, %1" : : "K" (spr), "r" (value))    \


// https://www.ibm.com/support/knowledgecenter/en/ssw_aix_71/com.ibm.aix.alangref/idalangref_isync_ics_instrs.htm
static inline void isync() {
	__asm__ __volatile__ ("isync" : : : "memory");
}

// https://www.ibm.com/support/knowledgecenter/en/ssw_aix_61/com.ibm.aix.alangref/idalangref_eieio_instrs.htm
static inline void eieio() {
	__asm__ __volatile__ ("eieio" : : : "memory");
}

// https://www.ibm.com/support/knowledgecenter/ssw_aix_71/com.ibm.aix.alangref/idalangref_rfi_retfinter_instrs.htm
static inline void rfi() {
	__asm__ __volatile__ ("rfi" : : : "memory");
}

// https://www.manualslib.com/manual/606065/Ibm-Powerpc-750gx.html?page=64
static inline void setIABR(unsigned int address) {
	mtspr(IABR, address);
	eieio();
	isync();
}

static inline int getIABRAddress() {
	return mfspr(IABR);
}

static inline int getIABRMatch(void *interruptedContext) {
	OSContext *context = (OSContext *) interruptedContext;
	return (int) context->dar; // Offset 0x98
}

int breakPointHandler(OSContext *interruptedContext);

void registerBreakPointHandler() {
	// DEBUG_FUNCTION_LINE("Registering breakpoint handler...");
	// TODO Not working, never called?
	// OSSetExceptionCallback((unsigned char) OS_EXCEPTION_DSI, &breakPointHandler);
	// OSSetExceptionCallback((unsigned char) OS_EXCEPTION_ISI, &breakPointHandler);
	// OSSetExceptionCallback((unsigned char) OS_EXCEPTION_PROGRAM, &breakPointHandler);
	OSSetExceptionCallbackEx(OSExceptionMode::OS_EXCEPTION_MODE_GLOBAL_ALL_CORES, OSExceptionType::OS_EXCEPTION_TYPE_PROGRAM, &breakPointHandler);
	// __OSSetInterruptHandler((unsigned char) OS_EXCEPTION_PROGRAM, &breakPointHandler);
	// DEBUG_FUNCTION_LINE("Breakpoint handler(s) registered!");
}

/*void forceDebuggerInitialized() {
	unsigned char patchBytes[] = {0x38, 0x60, 0x00, 0x01};
	patchFunction(OSIsDebuggerInitialized, (char *) patchBytes, sizeof(patchBytes), 0x1C);
}

void forceDebuggerPresent() {
	unsigned char patchBytes[] = {0x38, 0x60, 0x00, 0x01, 0x60, 0x00, 0x00, 0x00};
	patchFunction(OSIsDebuggerPresent, (char *) patchBytes, sizeof(patchBytes), 0x0);
}*/

static inline void setupBreakpointSupport() {
	/*// DEBUG_FUNCTION_LINE("Clear and enable...");
	__OSClearAndEnableInterrupt();
	// DEBUG_FUNCTION_LINE("Restore...");
	OSRestoreInterrupts();
	// DEBUG_FUNCTION_LINE("Enable...");
	OSEnableInterrupts();
	forceDebuggerPresent();
	forceDebuggerInitialized();*/

	registerBreakPointHandler();
}

void setDataBreakpoint(int address, bool read, bool write) {
	setupBreakpointSupport();
	// DEBUG_FUNCTION_LINE("Setting DABR...");
	// OSSetDABR(1, address, read, write);
	// DEBUG_FUNCTION_LINE("DABR set");
	// int enabled = OSIsInterruptEnabled();
	// DEBUG_FUNCTION_LINE("Interrupts enabled: %i", enabled);
}

void setInstructionBreakpoint(unsigned int address) {
	setupBreakpointSupport();

	// int returnedAddress;

	// DEBUG_FUNCTION_LINE("Setting IABR #1...");
	// OSSetIABR(1, address);
	setIABR(address);
	// DEBUG_FUNCTION_LINE("IABR set #1...");
	/*
	// TODO Causes crash
	returnedAddress = getIABRAddress();
	// DEBUG_FUNCTION_LINE("IABR spr value: %08x", returnedAddress);

	// DEBUG_FUNCTION_LINE("Setting IABR #2...");
	setIABR(address);
	// DEBUG_FUNCTION_LINE("IABR set #2...");
	returnedAddress = mfspr(IABR);
	// DEBUG_FUNCTION_LINE("IABR spr value: %08x", returnedAddress);*/
}

int breakPointHandler(OSContext *interruptedContext) {
	// Check for data breakpoints
	int dataAddress = getDABRAddress(interruptedContext);
	if (OSIsAddressValid(dataAddress)) {
		// DEBUG_FUNCTION_LINE("Data breakpoint address: %x08", dataAddress);
	} else {
		// DEBUG_FUNCTION_LINE("Data breakpoint invalid address: %x08", dataAddress);

		// Check for instruction breakpoints
		int instructionAddress = getIABRMatch(interruptedContext);
		if (OSIsAddressValid(instructionAddress)) {
			// DEBUG_FUNCTION_LINE("Instruction breakpoint address: %x08", dataAddress);
		} else {
			// DEBUG_FUNCTION_LINE("Instruction breakpoint failed!");
		}
	}

	setDataBreakpoint(0, false, false);
	setInstructionBreakpoint(0);

	rfi();

	return 0;
}

#ifdef __cplusplus
} //extern "C"
#endif

#endif //TCPGECKO_HARDWARE_BREAKPOINTS_H
