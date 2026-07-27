#include <coreinit/cache.h>
#include <coreinit/memorymap.h>
#include <coreinit/thread.h>

#include "code_handler.h"
#include "code_handler_mode.h"
#include "install.h"
#include "tcpgecko/libs/patcher/function_patcher_coreinit.h"
#include "tcpgecko/libs/patcher/function_patcher_gx2.h"
#include "tcpgecko/libs/kernel/syscalls.h"
#include "tcpgecko/libs/utils/function_patcher.h"
#include "tcp_gecko.h"
#include "utils/CThread.h"
#include "utils/logger.h"

bool isCodeHandlerInstalled = false;
bool areSDCheatsEnabled = false;

CThread *tcpgecko_thread = nullptr;

typedef enum {
	EXIT,
	TCP_GECKO
} LaunchMethod;

void applyFunctionPatches() {
	patchIndividualMethodHooks(method_hooks_gx2, method_hooks_size_gx2, method_calls_gx2);
	patchIndividualMethodHooks(method_hooks_coreinit, method_hooks_size_coreinit, method_calls_coreinit);
}

void installCodeHandler() {
	if(code_handler_mode == CODE_HANDLER_MODE_GENERAL){
		unsigned int physicalCodeHandlerAddress = (unsigned int) OSEffectiveToPhysical(
				CODE_HANDLER_INSTALL_ADDRESS);
		SC0x25_KernelCopyData((unsigned int) physicalCodeHandlerAddress, OSEffectiveToPhysical((unsigned int) generalCodeHandler), generalCodeHandlerLength);
		DCFlushRange((void *) CODE_HANDLER_INSTALL_ADDRESS, (unsigned int) generalCodeHandlerLength);
		isCodeHandlerInstalled = true;
	}
	else if(code_handler_mode == CODE_HANDLER_MODE_LATEST){
		unsigned int physicalCodeHandlerAddress = (unsigned int) OSEffectiveToPhysical(
				CODE_HANDLER_INSTALL_ADDRESS);
		SC0x25_KernelCopyData((unsigned int) physicalCodeHandlerAddress, OSEffectiveToPhysical((unsigned int) latestCodeHandler), latestCodeHandlerLength);
		DCFlushRange((void *) CODE_HANDLER_INSTALL_ADDRESS, (unsigned int) latestCodeHandlerLength);
		isCodeHandlerInstalled = true;
	}

	if (isCodeHandlerInstalled) {
		setCodeHandlerEnabled(true);
	}
}

int install_tcpgecko() {
	if (tcpgecko_thread != nullptr) {
		DEBUG_FUNCTION_LINE("TCPGecko is already installed");
		return 0;
	}

	DEBUG_FUNCTION_LINE("Starting TCP Gecko...");
	installCodeHandler();
	DEBUG_FUNCTION_LINE("Install CodeHandler...");
	tcpgecko_thread = CThread::create(startTCPGeckoThread,nullptr,CThread::eAttributeNone,0);
	if (tcpgecko_thread == nullptr || tcpgecko_thread->getThread() == nullptr) {
		DEBUG_FUNCTION_LINE_ERR("Failed to create the TCPGecko control thread");
		delete tcpgecko_thread;
		tcpgecko_thread = nullptr;
		isCodeHandlerInstalled = false;
		return -1;
	}
	OSMemoryBarrier();
	DEBUG_FUNCTION_LINE("Create TCPGeckoThread...");
	tcpgecko_thread->resumeThread();
	DEBUG_FUNCTION_LINE("Resume TCPGeckoThread...");
	return 1;
}

int uninstall_tcpgecko() {
	if (tcpgecko_thread == nullptr) {
		isCodeHandlerInstalled = false;
		return 0;
	}

	stopTCPGeckoThread();
	delete tcpgecko_thread;
	tcpgecko_thread = nullptr;
	isCodeHandlerInstalled = false;
	OSMemoryBarrier();
	DEBUG_FUNCTION_LINE("Delete TCPGeckoThread...");
	return 1;
}
