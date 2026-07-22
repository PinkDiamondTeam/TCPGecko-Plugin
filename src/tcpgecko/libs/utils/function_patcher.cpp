/****************************************************************************
 * Copyright (C) 2016 Maschell
 * With code from chadderz and dimok
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 ****************************************************************************/

#include <string.h>
#include <coreinit/cache.h>
#include <coreinit/debug.h>
#include <coreinit/dynload.h>
#include <coreinit/internal.h>
#include <coreinit/memorymap.h>
#include "tcpgecko/libs/kernel/syscalls.h"
#include "utils/logger.h"
#include "function_patcher.h"

#define CODE_RW_BASE_OFFSET                             0x00000000
#define DEBUG_LOG_DYN                                   1

void printFunctionHooks(FunctionHook *functionHooks, unsigned int functionHooksSize) {
	for (unsigned int functionHookIndex = 0; functionHookIndex < functionHooksSize; functionHookIndex++) {
		DEBUG_FUNCTION_LINE("Real address (%s): %08x", functionHooks[functionHookIndex].functionName,
				   functionHooks[functionHookIndex].realAddress);
	}
}

bool setRealAddress(FunctionHook functionHooks[], int functionHooksSize, const char *functionName, unsigned int address) {
	for (int functionHookIndex = 0; functionHookIndex < functionHooksSize; functionHookIndex++) {
		if (strncmp(functionName, functionHooks[functionHookIndex].functionName, 50) == 0) {
			functionHooks[functionHookIndex].realAddress = address;
			DEBUG_FUNCTION_LINE("Function %s defined with address %08x", functionHooks[functionHookIndex].functionName,
					   functionHooks[functionHookIndex].realAddress);
			// printFunctionHooks(functionHooks, functionHooksSize);

			return true;
		}
	}

	return false;
}

/*
* Patches a function that is loaded at the start of each application. Its not required to restore, at least when they are really dynamic.
* "normal" functions should be patch with the normal patcher. Current Code by Maschell with the help of dimok. Orignal code by Chadderz.
*/
void patchIndividualMethodHooks(FunctionHook *functionHook, int hook_information_size,
								volatile unsigned int *dynamic_method_calls) {
	DEBUG_FUNCTION_LINE("Patching %d given functions", hook_information_size);
	/* Patch branches to it.  */
	volatile unsigned int *space = &dynamic_method_calls[0];

	int method_hooks_count = hook_information_size;

	unsigned int skipInstructionLength = 1;
	unsigned int myInstructionLength = 6;
	unsigned int instructionLength = myInstructionLength + skipInstructionLength;
	unsigned int flush_len = 4 * instructionLength;
	for (int functionIndex = 0; functionIndex < method_hooks_count; functionIndex++) {
		DEBUG_FUNCTION_LINE("Patching %s...", functionHook[functionIndex].functionName);
		if (functionHook[functionIndex].functionType == STATIC_FUNCTION &&
			functionHook[functionIndex].alreadyPatched == 1) {
			if (isDynamicFunction((unsigned int) OSEffectiveToPhysical((uint32_t) functionHook[functionIndex].realAddress))) {
				DEBUG_FUNCTION_LINE("The function %s is a dynamic function. Please fix that <3",
						   functionHook[functionIndex].functionName);
				functionHook[functionIndex].functionType = DYNAMIC_FUNCTION;
			} else {
				DEBUG_FUNCTION_LINE("Skipping %s, its already patched", functionHook[functionIndex].functionName);
				space += instructionLength;
				continue;
			}
		}

		unsigned int physical = 0;
		unsigned int replaceAddress = functionHook[functionIndex].replaceAddress;
		unsigned int callAddress = functionHook[functionIndex].replaceCall;

		unsigned int realAddress = functionHook[functionIndex].realAddress;

		if (realAddress == 0) {
			DEBUG_FUNCTION_LINE("The real address was NULL, we need to find it.");
			realAddress = getFunctionAddress(functionHook[functionIndex].library,
											 functionHook[functionIndex].functionName);
		} else {
			DEBUG_FUNCTION_LINE("The real address was not NULL! We patch it by the given address.");
		}

		if (realAddress == 0) {
			DEBUG_FUNCTION_LINE("[Patch] OSDynLoad_FindExport failed for %s", functionHook[functionIndex].functionName);
			space += instructionLength;
			continue;
		}

		if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("%s is located at %08X!", functionHook[functionIndex].functionName, realAddress);

		physical = (unsigned int) OSEffectiveToPhysical((uint32_t) realAddress);
		if (!physical) {
			DEBUG_FUNCTION_LINE("Error. Something is wrong with the physical address");
			space += instructionLength;
			continue;
		}

		if (DEBUG_LOG_DYN)
			DEBUG_FUNCTION_LINE("%s physical is located at %08X!", functionHook[functionIndex].functionName, physical);

		*(volatile unsigned int *) (callAddress) = (unsigned int) (space) - CODE_RW_BASE_OFFSET;

		SC0x25_KernelCopyData((unsigned int) space, physical, 4);
		space++;

		//Only works if skip_instr == 1
		functionHook[functionIndex].realAddress = realAddress;
		functionHook[functionIndex].restoreInstruction = *(space - 1);
		if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("method_hooks[i].realAddr = %08X!", functionHook[functionIndex].realAddress);
		if (DEBUG_LOG_DYN)
			DEBUG_FUNCTION_LINE("method_hooks[i].restoreInstruction = %08X!", functionHook[functionIndex].restoreInstruction);

		//adding jump to real function thx @ dimok for the assembler code
		/*
			90 61 ff e0     stw     r3,-32(r1)
			3c 60 12 34     lis     r3,4660
			60 63 56 78     ori     r3,r3,22136
			7c 69 03 a6     mtctr   r3
			80 61 ff e0     lwz     r3,-32(r1)
			4e 80 04 20     bctr*/
		*space = 0x9061FFE0;
		space++;
		*space = 0x3C600000 | (((realAddress + (skipInstructionLength * 4)) >> 16) & 0x0000FFFF); // lis r3, real_addr@h
		space++;
		*space = 0x60630000 | ((realAddress + (skipInstructionLength * 4)) & 0x0000ffff); // ori r3, r3, real_addr@l
		space++;
		*space = 0x7C6903A6; // mtctr   r3
		space++;
		*space = 0x8061FFE0; // lwz     r3,-32(r1)
		space++;
		*space = 0x4E800420; // bctr
		space++;
		DCFlushRange((void *) (space - instructionLength), flush_len);
		ICInvalidateRange((unsigned char *) (space - instructionLength), flush_len);

		//setting jump back
		unsigned int replace_instr = 0x48000002 | (replaceAddress & 0x03fffffc);
		DCFlushRange(&replace_instr, 4);

		SC0x25_KernelCopyData(physical, (unsigned int) OSEffectiveToPhysical(replace_instr), 4);
		ICInvalidateRange((void *) (realAddress), 4);

		functionHook[functionIndex].alreadyPatched = 1;
		DEBUG_FUNCTION_LINE("done!");
	}

	DEBUG_FUNCTION_LINE("Done with patching given functions!");
}

void restoreIndividualInstructions(FunctionHook *functionHooks, int hook_information_size) {
	DEBUG_FUNCTION_LINE("Restoring given functions!");
	int method_hooks_count = hook_information_size;
	for (int functionIndex = 0; functionIndex < method_hooks_count; functionIndex++) {
		DEBUG_FUNCTION_LINE("Restoring %s... ", functionHooks[functionIndex].functionName);
		if (functionHooks[functionIndex].restoreInstruction == 0 || functionHooks[functionIndex].realAddress == 0) {
			DEBUG_FUNCTION_LINE("I don't have the information for the restore =( skip");
			continue;
		}

		unsigned int realAddress = functionHooks[functionIndex].realAddress;

		if (realAddress == 0) {
			DEBUG_FUNCTION_LINE("The real address was NULL, we need to find it.");
			realAddress = getFunctionAddress(functionHooks[functionIndex].library,
											 functionHooks[functionIndex].functionName);
		} else {
			DEBUG_FUNCTION_LINE("The real address was not NULL! We patch it by the given address.");
		}

		if (!realAddress) {
			DEBUG_FUNCTION_LINE("[Restore] OSDynLoad_FindExport failed for %s", functionHooks[functionIndex].functionName);
			continue;
		}

		unsigned int physical = (unsigned int) OSEffectiveToPhysical(realAddress);
		if (!physical) {
			DEBUG_FUNCTION_LINE("Something is wrong with the physical address");
			continue;
		}

		if (isDynamicFunction((unsigned int) physical)) {
			DEBUG_FUNCTION_LINE("%s is a dynamic function. It does not need to be restored.",
					   functionHooks[functionIndex].functionName);
		} else {
			physical = (unsigned int) OSEffectiveToPhysical(
					functionHooks[functionIndex].realAddress); //When its an static function, we need to use the old location
			if (DEBUG_LOG_DYN)
				DEBUG_FUNCTION_LINE("Restoring %08X to %08X", (unsigned int) functionHooks[functionIndex].restoreInstruction, physical);
			SC0x25_KernelCopyData(physical, (unsigned int) &functionHooks[functionIndex].restoreInstruction, 4);
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("ICInvalidateRange %p", (void *) functionHooks[functionIndex].realAddress);
			ICInvalidateRange((void *) functionHooks[functionIndex].realAddress, 4);
			DEBUG_FUNCTION_LINE("done");
		}
		functionHooks[functionIndex].alreadyPatched = 0; // In case a
	}

	//KernelRestoreInstructions();
	DEBUG_FUNCTION_LINE("Done with restoring given functions!");
}

bool isDynamicFunction(unsigned int physicalAddress) {
	return (physicalAddress & 0x80000000) == 0x80000000;
}

unsigned int coreinit_handle = 0;

unsigned int getRPLHandle(int library, const char *functionName) {
	unsigned int rplHandle = 0;
	unsigned int gx2_handle = 0;

	if(!coreinit_handle) OSDynLoad_Acquire("coreinit.rpl", (OSDynLoad_Module*)(&coreinit_handle));

	switch (library) {
		case LIB_CORE_INIT:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_CORE_INIT", functionName);
			if (coreinit_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_CORE_INIT not acquired");
				return 0;
			}
			rplHandle = coreinit_handle;
			break;

		case LIB_GX2:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_GX2", functionName);
			OSDynLoad_Acquire("gx2.rpl", (void**)(&gx2_handle));
			if (gx2_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_GX2 not acquired");
				return 0;
			}
			rplHandle = gx2_handle;
			break;

			/*case LIB_NSYSNET:
				if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_NSYSNET", functionName);
				if (nsysnet_handle == 0) {
					DEBUG_FUNCTION_LINE("LIB_NSYSNET not acquired");
					return 0;
				}
				rplHandle = nsysnet_handle;
				break;

			case LIB_AOC:
				if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_AOC", functionName);
				if (aoc_handle == 0) {
					DEBUG_FUNCTION_LINE("LIB_AOC not acquired");
					return 0;
				}
				rplHandle = aoc_handle;
				break;

			case LIB_AX:
				if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_AX", functionName);
				if (sound_handle == 0) {
					DEBUG_FUNCTION_LINE("LIB_AX not acquired");
					return 0;
				}
				rplHandle = sound_handle;
				break;*/

		case LIB_FS:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_FS", functionName);
			if (coreinit_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_FS not acquired");
				return 0;
			}
			rplHandle = coreinit_handle;
			break;

		case LIB_OS:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_OS", functionName);
			if (coreinit_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_OS not acquired");
				return 0;
			}
			rplHandle = coreinit_handle;
			break;

			/*
		case LIB_PADSCORE:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_PADSCORE", functionName);
			if (padscore_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_PADSCORE not acquired");
				return 0;
			}
			rplHandle = padscore_handle;
			break;

		case LIB_SOCKET:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_SOCKET", functionName);
			if (nsysnet_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_SOCKET not acquired");
				return 0;
			}
			rplHandle = nsysnet_handle;
			break;

		case LIB_SYS:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_SYS", functionName);
			if (sysapp_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_SYS not acquired");
				return 0;
			}
			rplHandle = sysapp_handle;
			break;

		case LIB_VPAD:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_VPAD", functionName);
			if (vpad_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_VPAD not acquired");
				return 0;
			}
			rplHandle = vpad_handle;
			break;

		case LIB_NN_ACP:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_NN_ACP", functionName);
			if (acp_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_NN_ACP not acquired");
				return 0;
			}
			rplHandle = acp_handle;
			break;

		case LIB_SYSHID:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_SYSHID", functionName);
			if (syshid_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_SYSHID not acquired");
				return 0;
			}
			rplHandle = syshid_handle;
			break;

		case LIB_VPADBASE:
			if (DEBUG_LOG_DYN)DEBUG_FUNCTION_LINE("FindExport of %s! From LIB_VPADBASE", functionName);
			if (vpadbase_handle == 0) {
				DEBUG_FUNCTION_LINE("LIB_VPADBASE not acquired");
				return 0;
			}
			rplHandle = vpadbase_handle;
			break; */

		default:;
			char messageBuffer[50];
			__os_snprintf(messageBuffer, 50, "Unhandled library %i", library);
			OSFatal(messageBuffer);
			break;
	}

	return rplHandle;
}

unsigned int getFunctionAddress(unsigned int library, const char *functionName) {
	unsigned int realAddress = 0;

	if (strcmp(functionName, "OSDynLoad_Acquire") == 0) {
		memcpy(&realAddress, (const void*)(&OSDynLoad_Acquire), 4);
		return realAddress;
	} else if (strcmp(functionName, "LiWaitOneChunk") == 0) {
		realAddress = (unsigned int)(OS_FIRMWARE == 532 || OS_FIRMWARE == 540 ? 0x010007EC : (OS_FIRMWARE == 500 || OS_FIRMWARE == 510 ? 0x010007EC : (OS_FIRMWARE == 410 ? 0x010007F8 : (OS_FIRMWARE == 400 ? 0x010007F8 : (OS_FIRMWARE == 550 ? 0x0100080C : (OS_FIRMWARE == 310 ? 0x010004D8 : (OS_FIRMWARE == 300 ? 0x010004D8 : 0)))))));
		return realAddress;
	} else if (strcmp(functionName, "LiBounceOneChunk") == 0) {
		//! not required on firmwares above 3.1.0
		if (OS_FIRMWARE >= 400)
			return 0;

		unsigned int addr_LiBounceOneChunk = 0x010003A0;
		realAddress = addr_LiBounceOneChunk;
		return realAddress;
	}

	unsigned int rpl_handle = getRPLHandle(library, functionName);

	if (!rpl_handle) {
		DEBUG_FUNCTION_LINE("Failed to find the RPL handle for %s", functionName);
		return 0;
	}

	OSDynLoad_FindExport((OSDynLoad_Module) rpl_handle, OS_DYNLOAD_EXPORT_FUNC, functionName, (void**)(&realAddress));

	if (!realAddress) {
		DEBUG_FUNCTION_LINE("[Get] OSDynLoad_FindExport failed for %s", functionName);
		return 0;
	}

	if ((unsigned int) (*(volatile unsigned int *) (realAddress) & 0x48000002) == 0x48000000) {
		unsigned int address_diff = (unsigned int) (*(volatile unsigned int *) (realAddress) & 0x03FFFFFC);
		if ((address_diff & 0x03000000) == 0x03000000) {
			address_diff |= 0xFC000000;
		}
		realAddress += (int) address_diff;
		if ((unsigned int) (*(volatile unsigned int *) (realAddress) & 0x48000002) == 0x48000000) {
			return 0;
		}
	}

	return realAddress;
}
