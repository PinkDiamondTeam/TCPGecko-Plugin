#ifndef _AXSOUND_H_
#define _AXSOUND_H_

#include "snd_core/ax_functions.h"
#include <cstring>

class Voice
{
public:

    enum VoicePriorities
    {
        PRIO_MIN = 1,
        PRIO_MAX = 31
    };

    enum VoiceStates
    {
        STATE_STOPPED,
        STATE_START,
        STATE_PLAYING,
        STATE_STOP,
    };

    Voice(int prio)
        : state(STATE_STOPPED)
    {
        lastLoopCounter = 0;
        nextBufferSize = 0;

        voice = AXAcquireVoice_old(prio, 0, 0);
        if(voice)
        {
            AXVoiceBegin_old(voice);
            AXSetVoiceType_old(voice, 0);
            setVolume(0x80000000);

            unsigned int mix[24];
            memset(mix, 0, sizeof(mix));
            mix[0] = 0x80000000;
            mix[4] = 0x80000000;

            AXSetVoiceDeviceMix_old(voice, 0, 0, mix);
            AXSetVoiceDeviceMix_old(voice, 1, 0, mix);

            AXVoiceEnd_old(voice);
        }
    }

    ~Voice()
    {
        if(voice)
        {
            AXFreeVoice_old(voice);
        }
    }

    void play(const unsigned char *buffer, unsigned int bufferSize, const unsigned char *nextBuffer, unsigned int nextBufSize, unsigned short format, unsigned int sampleRate)
    {
        if(!voice)
            return;

        memset(&voiceBuffer, 0, sizeof(voiceBuffer));

        voiceBuffer.samples = buffer;
        voiceBuffer.format = format;
        voiceBuffer.loop = (nextBuffer == NULL) ? 0 : 1;
        voiceBuffer.cur_pos = 0;
        voiceBuffer.end_pos = bufferSize >> 1;
        voiceBuffer.loop_offset = ((nextBuffer - buffer) >> 1);
        nextBufferSize = nextBufSize;

        unsigned int samplesPerSec = (AXGetInputSamplesPerSec_old != 0) ? AXGetInputSamplesPerSec_old() : 32000;

        ratioBits[0] = (unsigned int)(0x00010000 * ((f32)sampleRate / (f32)samplesPerSec));
        ratioBits[1] = 0;
        ratioBits[2] = 0;
        ratioBits[3] = 0;

        AXSetVoiceOffsets_old(voice, &voiceBuffer);
        AXSetVoiceSrc_old(voice, ratioBits);
        AXSetVoiceSrcType_old(voice, 1);
        AXSetVoiceState_old(voice, 1);
    }

    void stop()
    {
        if(voice)
            AXSetVoiceState_old(voice, 0);
    }

    void setVolume(unsigned int vol)
    {
        if(voice)
            AXSetVoiceVe_old(voice, &vol);
    }


    void setNextBuffer(const unsigned char *buffer, unsigned int bufferSize)
    {
        voiceBuffer.loop_offset = ((buffer - voiceBuffer.samples) >> 1);
        nextBufferSize = bufferSize;

        AXSetVoiceLoopOffset_old(voice, voiceBuffer.loop_offset);
    }

    bool isBufferSwitched()
    {
        unsigned int loopCounter = AXGetVoiceLoopCount_old(voice);
        if(lastLoopCounter != loopCounter)
        {
            lastLoopCounter = loopCounter;
            AXSetVoiceEndOffset_old(voice, voiceBuffer.loop_offset  + (nextBufferSize >> 1));
            return true;
        }
        return false;
    }

    unsigned int getInternState() const {
        if(voice)
            return ((unsigned int *)voice)[1];
        return 0;
    }
    unsigned int getState() const {
        return state;
    }
    void setState(unsigned int s) {
        state = s;
    }

    void * getVoice() const {
        return voice;
    }

private:
    void *voice;
    unsigned int ratioBits[4];

    typedef struct _ax_buffer_t {
        unsigned short format;
        unsigned short loop;
        unsigned int loop_offset;
        unsigned int end_pos;
        unsigned int cur_pos;
        const unsigned char *samples;
    } ax_buffer_t;

    ax_buffer_t voiceBuffer;
    unsigned int state;
    unsigned int nextBufferSize;
    unsigned int lastLoopCounter;
};

#endif // _AXSOUND_H_