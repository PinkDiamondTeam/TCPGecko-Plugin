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
#ifndef __AX_FUNCTIONS_H_
#define __AX_FUNCTIONS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <coreinit/dynload.h>

extern OSDynLoad_Module sound_handle;
extern OSDynLoad_Module sound_handle_old;

void InitAXFunctionPointers(void);
void InitAcquireAX(void);
void ProperlyEndTransitionAudio(void);

extern void (* AXInitWithParams_old)(unsigned int * params);
extern void (* AXInit_old)(void);
extern void (* AXQuit_old)(void);
extern unsigned int (* AXGetInputSamplesPerSec_old)(void);
extern int (* AXVoiceBegin_old)(void *v);
extern int (* AXVoiceEnd_old)(void *v);
extern void (* AXSetVoiceType_old)(void *v, unsigned short type);
extern void (* AXSetVoiceOffsets_old)(void *v, const void *buf);
extern void (* AXSetVoiceSrcType_old)(void *v, unsigned int type);
extern void (* AXSetVoiceVe_old)(void *v, const void *vol);
extern int (* AXSetVoiceDeviceMix_old)(void *v, int device, unsigned int id, void *mix);
extern void (* AXSetVoiceState_old)(void *v, unsigned short state);
extern void (* AXSetVoiceSrc_old)(void *v, const void *src);
extern int (* AXSetVoiceSrcRatio_old)(void *v, float ratio);
extern void * (* AXAcquireVoice_old)(unsigned int prio, void * callback, unsigned int arg);
extern void (* AXFreeVoice_old)(void *v);
extern void (* AXRegisterFrameCallback_old)(void * callback);
extern unsigned int (* AXGetVoiceLoopCount_old)(void * v);
extern void (* AXSetVoiceEndOffset_old)(void * v, unsigned int offset);
extern void (* AXSetVoiceLoopOffset_old)(void * v, unsigned int offset);

#ifdef __cplusplus
}
#endif

#endif // __VPAD_FUNCTIONS_H_
