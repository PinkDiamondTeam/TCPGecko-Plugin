/***************************************************************************
 * Copyright (C) 2010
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
 *
 * for WiiXplorer 2010
 ***************************************************************************/
#ifndef WAVDECODER_HPP_
#define WAVDECODER_HPP_

#include "SoundDecoder.hpp"

typedef struct
{
	unsigned int magicRIFF;
	unsigned int size;
	unsigned int magicWAVE;
} SWaveHdr;

typedef struct
{
	unsigned int magicFMT;
	unsigned int size;
	unsigned short format;
	unsigned short channels;
	unsigned int freq;
	unsigned int avgBps;
	unsigned short alignment;
	unsigned short bps;
} SWaveFmtChunk;

typedef struct
{
	unsigned int magicDATA;
	unsigned int size;
} SWaveChunk;

class WavDecoder : public SoundDecoder
{
	public:
		WavDecoder(const char * filepath);
		WavDecoder(const unsigned char * snd, int len);
		virtual ~WavDecoder();
		int Read(unsigned char * buffer, int buffer_size, int pos);
	protected:
		void OpenFile();
		void CloseFile();
		unsigned int DataOffset;
		unsigned int DataSize;
		bool Is16Bit;
};

#endif