#include <stdio.h> // snprintf
#include <string.h> // memcpy, memset
#include <coreinit/cache.h>
#include <coreinit/memorymap.h>
#include <coreinit/title.h>
#include <mutex>
#include <notifications/notifications.h>
#include "tcpgecko/libs/kernel/syscalls.h"
#include "utils/logger.h"
#include "tcpgecko/libs/fs/sd_fat_devoptab.h"
#include "tcpgecko/libs/fs/fs_utils.h"
#include "code_handler_mode.h"
#include "install.h"
#include "tcp_gecko.h"

#define CODE_HANDLER_ENABLED_ADDRESS (code_handler_mode == CODE_HANDLER_MODE_GENERAL ? 0x10014CFC : 0x10014EFC)
#define CODE_LIST_START_ADDRESS 0x01133000

#define EXTENSION_SIZE 6
#define SD_FILE_PATH_HEADER "fs:/vol/external01/codes/"
#define SD_FILE_PATH_HEADER_LENGTH sizeof(SD_FILE_PATH_HEADER) - 1
#define TITLE_ID_LEADING_ZEROS 3
#define TITLE_ID_LENGTH 16
#define CODES_FILE_PATH_SIZE (SD_FILE_PATH_HEADER_LENGTH + TITLE_ID_LENGTH + EXTENSION_SIZE)

unsigned long long int cachedTitleID;

alignas(0x40) static unsigned char sdCheatKernelCopyStagingBuffer[DATA_BUFFER_SIZE];
static std::mutex sdCheatKernelCopyStagingMutex;

void kernelCopyData2(unsigned char *destinationBuffer, const unsigned char *sourceBuffer, unsigned int length) {
	std::lock_guard<std::mutex> lock(sdCheatKernelCopyStagingMutex);

	unsigned int offset = 0;
	while (offset < length) {
		const unsigned int remaining = length - offset;
		const unsigned int chunkSize = remaining > sizeof(sdCheatKernelCopyStagingBuffer)
									   ? sizeof(sdCheatKernelCopyStagingBuffer)
									   : remaining;

		memcpy(sdCheatKernelCopyStagingBuffer, sourceBuffer + offset, chunkSize);
		DCFlushRange(sdCheatKernelCopyStagingBuffer, chunkSize);

		unsigned char *chunkDestination = destinationBuffer + offset;
		SC0x25_KernelCopyData((unsigned int) OSEffectiveToPhysical((uint32_t) chunkDestination),
							  OSEffectiveToPhysical((uint32_t) sdCheatKernelCopyStagingBuffer),
							  chunkSize);
		DCFlushRange(chunkDestination, chunkSize);

		offset += chunkSize;
	}
}

void setCodeHandlerEnabled(bool enabled) {
	unsigned int *codeHandlerEnabled = (unsigned int *) CODE_HANDLER_ENABLED_ADDRESS;
	*codeHandlerEnabled = (unsigned int) enabled;
	DEBUG_FUNCTION_LINE("Code handler status: %i", enabled);
}
void considerApplyingSDCheats() {
	unsigned long long int currentTitleID = OSGetTitleID();

	if (cachedTitleID == currentTitleID) {
		// DEBUG_FUNCTION_LINE("Title ID NOT changed");
	} else {
		DEBUG_FUNCTION_LINE("Title ID changed");
		cachedTitleID = currentTitleID;
		DEBUG_FUNCTION_LINE("Mounting...");
		int result = mount_sd_fat("sd");

		if (result < 0) {
			DEBUG_FUNCTION_LINE("Mounting error: %i", result);
			return;
		} else {
			DEBUG_FUNCTION_LINE("Mounted!");
		}

		// Construct the file path
		unsigned char filePath[CODES_FILE_PATH_SIZE];
		memset(filePath, '0', sizeof(filePath));
		memcpy(filePath, SD_FILE_PATH_HEADER, SD_FILE_PATH_HEADER_LENGTH); // File path header
		char asciiTitleID[TITLE_ID_LENGTH];
		snprintf(asciiTitleID, TITLE_ID_LENGTH, "%llX", currentTitleID);
		DEBUG_FUNCTION_LINE("Title ID: %s", asciiTitleID);
		memcpy(filePath + SD_FILE_PATH_HEADER_LENGTH + TITLE_ID_LEADING_ZEROS, asciiTitleID,
			   TITLE_ID_LENGTH); // Title ID
		memcpy(filePath + SD_FILE_PATH_HEADER_LENGTH + TITLE_ID_LENGTH, ".gctu", EXTENSION_SIZE); // Extension
		filePath[CODES_FILE_PATH_SIZE - 1] = '\0'; // Null-terminated
		DEBUG_FUNCTION_LINE("File Path: %s", filePath);

		unsigned char *codes = NULL;
		unsigned int codesSize = 0;
		result = LoadFileToMem((const char *) filePath, &codes, &codesSize);

		if (result < 0) {
			DEBUG_FUNCTION_LINE("LoadFileToMem() error: %i", result);
			NotificationModule_AddInfoNotification("SD cheats: The gctu file with this title cannot be found.");
			setCodeHandlerEnabled(false);
			// Error, we won't write any codes
			goto CLEANUP;
		}

		DEBUG_FUNCTION_LINE("Copying...");
		kernelCopyData2((unsigned char *) CODE_LIST_START_ADDRESS, codes, (unsigned int) codesSize);
		DEBUG_FUNCTION_LINE("Copied!");
		setCodeHandlerEnabled(true);

		NotificationModule_AddInfoNotification("SD cheats: The gctu for this title has been applied!");

		CLEANUP:

		DEBUG_FUNCTION_LINE("Unmounting...");
		result = unmount_sd_fat("sd");

		if (result < 0) {
			DEBUG_FUNCTION_LINE("Unmounting error: %i", result);
		} else {
			DEBUG_FUNCTION_LINE("Unmouted!");
		}
	}
}

void considerApplyingSDCheats(unsigned int startAdd) {
	unsigned long long int currentTitleID = OSGetTitleID();
	DEBUG_FUNCTION_LINE("Title ID changed");
	cachedTitleID = currentTitleID;
	DEBUG_FUNCTION_LINE("Mounting...");
	int result = mount_sd_fat("sd");

	if (result < 0) {
		DEBUG_FUNCTION_LINE("Mounting error: %i", result);
		return;
	} else {
		DEBUG_FUNCTION_LINE("Mounted!");
	}

	// Construct the file path
	unsigned char filePath[CODES_FILE_PATH_SIZE];
	memset(filePath, '0', sizeof(filePath));
	memcpy(filePath, SD_FILE_PATH_HEADER, SD_FILE_PATH_HEADER_LENGTH); // File path header
	char asciiTitleID[TITLE_ID_LENGTH];
	snprintf(asciiTitleID, TITLE_ID_LENGTH, "%llX", currentTitleID);
	DEBUG_FUNCTION_LINE("Title ID: %s", asciiTitleID);
	memcpy(filePath + SD_FILE_PATH_HEADER_LENGTH + TITLE_ID_LEADING_ZEROS, asciiTitleID,
			TITLE_ID_LENGTH); // Title ID
	memcpy(filePath + SD_FILE_PATH_HEADER_LENGTH + TITLE_ID_LENGTH, ".gctu", EXTENSION_SIZE); // Extension
	filePath[CODES_FILE_PATH_SIZE - 1] = '\0'; // Null-terminated
	DEBUG_FUNCTION_LINE("File Path: %s", filePath);

	unsigned char *codes = NULL;
	unsigned int codesSize = 0;
	result = LoadFileToMem((const char *) filePath, &codes, &codesSize);

	if (result < 0) {
		DEBUG_FUNCTION_LINE("LoadFileToMem() error: %i", result);
		NotificationModule_AddInfoNotification("SD cheats: The gctu file with this title cannot be found.");
		setCodeHandlerEnabled(false);
		// Error, we won't write any codes
		goto CLEANUP;
	}

	DEBUG_FUNCTION_LINE("Copying...");
	kernelCopyData2((unsigned char *) startAdd, codes, (unsigned int) codesSize);
	DEBUG_FUNCTION_LINE("Copied!");
	setCodeHandlerEnabled(true);

	NotificationModule_AddInfoNotification("SD cheats: The code has been combined with the code sent and applied!");

	CLEANUP:

	DEBUG_FUNCTION_LINE("Unmounting...");
	result = unmount_sd_fat("sd");

	if (result < 0) {
		DEBUG_FUNCTION_LINE("Unmounting error: %i", result);
	} else {
		DEBUG_FUNCTION_LINE("Unmouted!");
	}
}
