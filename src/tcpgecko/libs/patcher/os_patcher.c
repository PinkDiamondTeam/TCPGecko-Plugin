/****************************************************************************
 * Copyright (C) 2015
 * by Dimok
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any
 * damages arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any
 * purpose, including commercial applications, and to alter it and
 * redistribute it freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you
 * must not claim that you wrote the original software. If you use
 * this software in a product, an acknowledgment in the product
 * documentation would be appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and
 * must not be misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source
 * distribution.
 ***************************************************************************/
#include <coreinit/debug.h>
#include <coreinit/dynload.h>
#include "tcpgecko/libs/common/common.h"
#include "os_patcher.h"

#define FLUSH_DATA_BLOCK(addr)          asm volatile("dcbf 0, %0; sync" : : "r"(((addr) & ~31)))
#define INVAL_DATA_BLOCK(addr)          asm volatile("dcbi 0, %0; sync" : : "r"(((addr) & ~31)))

#define EXPORT_DECL(res, func, ...)     res (* func)(__VA_ARGS__) __attribute__((section(".data"))) = 0;
#define EXPORT_VAR(type, var)           type var __attribute__((section(".data")));


#define EXPORT_FUNC_WRITE(func, val)    *(u32*)(((u32)&func) + 0) = (u32)val

#define OS_FIND_EXPORT(handle, func)    funcPointer = 0;                                                                \
                                        OSDynLoad_FindExport(handle, 0, # func, &funcPointer);                          \
                                        if(!funcPointer)                                                                \
                                            OSFatal("Function " # func " is NULL");                                     \
                                        EXPORT_FUNC_WRITE(func, funcPointer);

#define OS_FIND_EXPORT_EX(handle, func, func_p)                                                                         \
                                        funcPointer = 0;                                                                \
                                        OSDynLoad_FindExport(handle, 0, # func, &funcPointer);                          \
                                        if(!funcPointer)                                                                \
                                            OSFatal("Function " # func " is NULL");                                     \
                                        EXPORT_FUNC_WRITE(func_p, funcPointer);

// u32 coreinit_handle = 0;
// unsigned int zlib_handle = 0;

//!----------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//! Loader functions (not real rpl)
//!----------------------------------------------------------------------------------------------------------------------------------------------------------------------------
EXPORT_DECL(int, LiWaitIopComplete, int unknown_syscall_arg_r3, int *remaining_bytes);

EXPORT_DECL(int, LiWaitIopCompleteWithInterrupts, int unknown_syscall_arg_r3, int *remaining_bytes);

EXPORT_DECL(void, addr_LiWaitOneChunk, void);

EXPORT_DECL(void, addr_sgIsLoadingBuffer, void);

EXPORT_DECL(void, addr_gDynloadInitialized, void);

//void InitOSFunctionPointers(void) {
//	if (OS_FIRMWARE == 532 || OS_FIRMWARE == 540) {
//		EXPORT_FUNC_WRITE(LiWaitIopComplete, (int (*)(int, int *)) 0x0100FFA4);                // loader.elf
//		EXPORT_FUNC_WRITE(LiWaitIopCompleteWithInterrupts, (int (*)(int, int *)) 0x0100FE90);  // loader.elf
//		EXPORT_FUNC_WRITE(addr_LiWaitOneChunk, (int (*)(int, int *)) 0x010007EC);              // loader.elf
//		EXPORT_FUNC_WRITE(addr_PrepareTitle_hook, (int (*)(int, int *)) 0xFFF18558);           // kernel.elf
//
//		EXPORT_FUNC_WRITE(addr_sgIsLoadingBuffer, (int (*)(int, int *)) 0xEFE19D00);           // loader.elf
//		EXPORT_FUNC_WRITE(addr_gDynloadInitialized, (int (*)(int, int *)) 0xEFE13C3C);         // loader.elf
//	} else if (OS_FIRMWARE == 500 || OS_FIRMWARE == 510) {
//		EXPORT_FUNC_WRITE(LiWaitIopComplete, (int (*)(int, int *)) 0x0100FBC4);
//		EXPORT_FUNC_WRITE(LiWaitIopCompleteWithInterrupts, (int (*)(int, int *)) 0x0100FAB0);
//		EXPORT_FUNC_WRITE(addr_LiWaitOneChunk, (int (*)(int, int *)) 0x010007EC);
//		EXPORT_FUNC_WRITE(addr_PrepareTitle_hook, (int (*)(int, int *)) 0xFFF18534);
//
//		EXPORT_FUNC_WRITE(addr_sgIsLoadingBuffer, (int (*)(int, int *)) 0xEFE19D00);
//		EXPORT_FUNC_WRITE(addr_gDynloadInitialized, (int (*)(int, int *)) 0xEFE13C3C);
//	} else if (OS_FIRMWARE == 410) {
//		EXPORT_FUNC_WRITE(LiWaitIopComplete, (int (*)(int, int *)) 0x0100F78C);
//		EXPORT_FUNC_WRITE(LiWaitIopCompleteWithInterrupts, (int (*)(int, int *)) 0x0100F678);
//		EXPORT_FUNC_WRITE(addr_LiWaitOneChunk, (int (*)(int, int *)) 0x010007F8);
//		EXPORT_FUNC_WRITE(addr_PrepareTitle_hook, (int (*)(int, int *)) 0xFFF166DC);
//
//		EXPORT_FUNC_WRITE(addr_sgIsLoadingBuffer, (int (*)(int, int *)) 0xEFE19CC0);
//		EXPORT_FUNC_WRITE(addr_gDynloadInitialized, (int (*)(int, int *)) 0xEFE13BFC);
//	} else if (OS_FIRMWARE == 400) //same for 402 and 403
//	{
//		EXPORT_FUNC_WRITE(LiWaitIopComplete, (int (*)(int, int *)) 0x0100F78C);
//		EXPORT_FUNC_WRITE(LiWaitIopCompleteWithInterrupts, (int (*)(int, int *)) 0x0100F678);
//		EXPORT_FUNC_WRITE(addr_LiWaitOneChunk, (int (*)(int, int *)) 0x010007F8);
//		EXPORT_FUNC_WRITE(addr_PrepareTitle_hook, (int (*)(int, int *)) 0xFFF15E70);
//
//		EXPORT_FUNC_WRITE(addr_sgIsLoadingBuffer, (int (*)(int, int *)) 0xEFE19CC0);
//		EXPORT_FUNC_WRITE(addr_gDynloadInitialized, (int (*)(int, int *)) 0xEFE13BFC);
//	} else if (OS_FIRMWARE == 550) {
//		EXPORT_FUNC_WRITE(LiWaitIopComplete, (int (*)(int, int *)) 0x01010180);
//		EXPORT_FUNC_WRITE(LiWaitIopCompleteWithInterrupts, (int (*)(int, int *)) 0x0101006C);
//		EXPORT_FUNC_WRITE(addr_LiWaitOneChunk, (int (*)(int, int *)) 0x0100080C);
//		EXPORT_FUNC_WRITE(addr_PrepareTitle_hook, (int (*)(int, int *)) 0xFFF184E4);
//
//		EXPORT_FUNC_WRITE(addr_sgIsLoadingBuffer, (int (*)(int, int *)) 0xEFE19E80);
//		EXPORT_FUNC_WRITE(addr_gDynloadInitialized, (int (*)(int, int *)) 0xEFE13DBC);
//	} else if (OS_FIRMWARE == 310) {
//		EXPORT_FUNC_WRITE(LiWaitIopComplete, (int (*)(int, int *)) 0x0100C4E4);
//		EXPORT_FUNC_WRITE(LiWaitIopCompleteWithInterrupts, (int (*)(int, int *)) 0x0100C3D4);
//		EXPORT_FUNC_WRITE(addr_LiWaitOneChunk, (int (*)(int, int *)) 0x010004D8);
//		EXPORT_FUNC_WRITE(addr_PrepareTitle_hook, (int (*)(int, int *)) 0xFFF15A0C);
//
//		EXPORT_FUNC_WRITE(addr_sgIsLoadingBuffer, (int (*)(int, int *)) 0xEFE19340);
//		EXPORT_FUNC_WRITE(addr_gDynloadInitialized, (int (*)(int, int *)) 0xEFE1329C);
//	} else if (OS_FIRMWARE == 300) {
//		EXPORT_FUNC_WRITE(LiWaitIopComplete, (int (*)(int, int *)) 0x0100C4E4);
//		EXPORT_FUNC_WRITE(LiWaitIopCompleteWithInterrupts, (int (*)(int, int *)) 0x0100C3D4);
//		EXPORT_FUNC_WRITE(addr_LiWaitOneChunk, (int (*)(int, int *)) 0x010004D8);
//		EXPORT_FUNC_WRITE(addr_PrepareTitle_hook, (int (*)(int, int *)) 0xFFF15974);
//
//		EXPORT_FUNC_WRITE(addr_sgIsLoadingBuffer, (int (*)(int, int *)) 0xEFE19340);
//		EXPORT_FUNC_WRITE(addr_gDynloadInitialized, (int (*)(int, int *)) 0xEFE1329C);
//	} else {
//		OSFatal("Missing all OS specific addresses.");
//	}
//}
