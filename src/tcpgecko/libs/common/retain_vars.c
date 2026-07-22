#include <gctypes.h>
#include "fs_defs.h"

unsigned char gSettingLaunchPyGecko __attribute__((section(".data"))) = 0;
unsigned char gSettingUseUpdatepath __attribute__((section(".data"))) = 0;
unsigned char gSettingPadconMode __attribute__((section(".data"))) = 0;
unsigned char gCursorInitDone __attribute__((section(".data"))) = 0;
unsigned char gPatchSDKDone __attribute__((section(".data"))) = 0;
unsigned char gHIDPADEnabled __attribute__((section(".data"))) = 0;
unsigned char gEnableDLC __attribute__((section(".data"))) = 0;
unsigned int gLoaderPhysicalBufferAddr __attribute__((section(".data"))) = 0;
unsigned int gLogUDP __attribute__((section(".data"))) = 0;
char gServerIP[16] __attribute__((section(".data")));
