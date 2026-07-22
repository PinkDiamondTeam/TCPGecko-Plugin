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
#include "ax_functions.h"

OSDynLoad_Module sound_handle = NULL;
OSDynLoad_Module sound_handle_old = NULL;

void (* AXInitWithParams_old)(unsigned int * params);
void (* AXInit_old)(void);
void (* AXQuit_old)(void);
unsigned int (* AXGetInputSamplesPerSec_old)(void);
int (* AXVoiceBegin_old)(void *v);
int (* AXVoiceEnd_old)(void *v);
void (* AXSetVoiceType_old)(void *v, unsigned short type);
void (* AXSetVoiceOffsets_old)(void *v, const void *buf);
void (* AXSetVoiceSrcType_old)(void *v, unsigned int type);
void (* AXSetVoiceVe_old)(void *v, const void *vol);
int (* AXSetVoiceDeviceMix_old)(void *v, int device, unsigned int id, void *mix);
void (* AXSetVoiceState_old)(void *v, unsigned short state);
void (* AXSetVoiceSrc_old)(void *v, const void *src);
int (* AXSetVoiceSrcRatio_old)(void *v, float ratio);
void * (* AXAcquireVoice_old)(unsigned int prio, void * callback, unsigned int arg);
void (* AXFreeVoice_old)(void *v);
void (* AXRegisterFrameCallback_old)(void * callback);
unsigned int (* AXGetVoiceLoopCount_old)(void * v);
void (* AXSetVoiceEndOffset_old)(void * v, unsigned int offset);
void (* AXSetVoiceLoopOffset_old)(void * v, unsigned int offset);

void InitAcquireAX(void) {

    AXInitWithParams_old = 0;
    AXGetInputSamplesPerSec_old = 0;

    OSDynLoad_Acquire("snd_core.rpl", &sound_handle);
    sound_handle_old = sound_handle;
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXInit", (void**)(&AXInit_old));
}


void InitAXFunctionPointers(void) {
    
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXQuit", (void**)(&AXQuit_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXVoiceBegin", (void**)(&AXVoiceBegin_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXVoiceEnd", (void**)(&AXVoiceEnd_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXSetVoiceType", (void**)(&AXSetVoiceType_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXSetVoiceOffsets", (void**)(&AXSetVoiceOffsets_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXSetVoiceSrcType", (void**)(&AXSetVoiceSrcType_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXSetVoiceVe", (void**)(&AXSetVoiceVe_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXSetVoiceDeviceMix", (void**)(&AXSetVoiceDeviceMix_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXSetVoiceState", (void**)(&AXSetVoiceState_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXSetVoiceSrc", (void**)(&AXSetVoiceSrc_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXSetVoiceSrcRatio", (void**)(&AXSetVoiceSrcRatio_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXAcquireVoice", (void**)(&AXAcquireVoice_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXFreeVoice", (void**)(&AXFreeVoice_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXRegisterFrameCallback", (void**)(&AXRegisterFrameCallback_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXGetVoiceLoopCount", (void**)(&AXGetVoiceLoopCount_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXSetVoiceEndOffset", (void**)(&AXSetVoiceEndOffset_old));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXSetVoiceLoopOffset", (void**)(&AXSetVoiceLoopOffset_old));
}

void ProperlyEndTransitionAudio(void) {
    OSDynLoad_Acquire("snd_core.rpl", &sound_handle);

    bool (* check_os_audio_transition_flag_old_)(void);
    void (* AXInit_old_)(void);
    void (* AXQuit_old_)(void);
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "check_os_audio_transition_flag", (void**)(&check_os_audio_transition_flag_old_));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXInit", (void**)(&AXInit_old_));
    OSDynLoad_FindExport(sound_handle, OS_DYNLOAD_EXPORT_FUNC, "AXQui", (void**)(&AXQuit_old_));

    if (check_os_audio_transition_flag_old_()) {
        AXInit_old_();
        AXQuit_old_();
    }
}

