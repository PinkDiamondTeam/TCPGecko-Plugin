#pragma once

#include "tcpgecko/libs/common/fs_defs.h"
#include "utils/logger.h"
#include <gd.h>

typedef struct
{
	unsigned int img_size;
	unsigned int img_id;
	void * img_data;
} JpegData;

typedef struct _R8G8B8A8_COLOR {
	unsigned char R, G, B, A;
} R8G8B8A8_COLOR;

void UnormR8G8B8A8TogdImage(gdImagePtr *gdImgTmp, void *image_data, unsigned int width, unsigned int rows, unsigned int pitch) {
	*gdImgTmp = gdImageCreateTrueColor(width / 2, rows / 2);

	R8G8B8A8_COLOR *buffer = (R8G8B8A8_COLOR *) image_data;
	R8G8B8A8_COLOR val;
	for (unsigned int row = 0; row < rows; ++row) {
		for (unsigned int x = 0; x < width; ++x) {
			val = buffer[row * pitch + x];
			gdImageSetPixel(*gdImgTmp, x / 2, row / 2, gdTrueColor(val.R, val.G, val.B));
			++x;
		}
		++row;
	}
}

void UnormR8G8B8A82Yuv420p(unsigned char **destination_, void *image_data, int *dest_img_size, unsigned int width, unsigned int height, unsigned int pitch) {
	unsigned int image_size = width * height;
	unsigned int upos = image_size;
	unsigned int vpos = upos + upos / 4;
	*dest_img_size = (vpos + upos / 4);
	if (*destination_) {
		free(destination_);
	}
	*destination_ = (unsigned char *) malloc(sizeof(unsigned char) * *dest_img_size);
	unsigned char *destination = *destination_;
	if (!destination) {
		*dest_img_size = 0;
		return;
	}
	DEBUG_FUNCTION_LINE("allocated %d ", *dest_img_size);

	R8G8B8A8_COLOR *buffer = (R8G8B8A8_COLOR *) image_data;

	unsigned int i = 0;

	for (unsigned int line = 0; line < height; ++line) {
		if (!(line % 2)) {
			for (unsigned int x = 0; x < width; x += 2) {
				unsigned char r = buffer[line * pitch + x].R;
				unsigned char g = buffer[line * pitch + x].G;
				unsigned char b = buffer[line * pitch + x].B;

				destination[i++] = ((66 * r + 129 * g + 25 * b) >> 8) + 16;

				destination[upos++] = ((-38 * r + -74 * g + 112 * b) >> 8) + 128;
				destination[vpos++] = ((112 * r + -94 * g + -18 * b) >> 8) + 128;

				r = buffer[line * pitch + x].R;
				g = buffer[line * pitch + x].G;
				b = buffer[line * pitch + x].B;

				destination[i++] = ((66 * r + 129 * g + 25 * b) >> 8) + 16;
			}
		} else {
			for (unsigned int x = 0; x < width; x += 1) {
				unsigned char r = buffer[line * pitch + x].R;
				unsigned char g = buffer[line * pitch + x].G;
				unsigned char b = buffer[line * pitch + x].B;

				destination[i++] = ((66 * r + 129 * g + 25 * b) >> 8) + 16;
			}
		}
	}
	sleep(1);
	DEBUG_FUNCTION_LINE("done %d ", *dest_img_size);
}

void UnormR10G10B10A2TogdImage(gdImagePtr *gdImgTmp, void *image_data, unsigned int width, unsigned int rows, unsigned int pitch) {
	unsigned int *buffer = (unsigned int *) image_data;
	unsigned int val = 0;
	for (unsigned int row = 0; row < rows; ++row) {
		for (unsigned int x = 0; x < width; ++x) {
			/*
				R ((test >> 24) & 0xFF))
				G ((test >> 14) & 0xFF))
				B ((test >> 4) & 0xFF))
				alpha (test & 0x3);
			*/
			val = buffer[row * pitch + x];
			gdImageSetPixel(*gdImgTmp, x, row, gdTrueColor(((val >> 24) & 0xFF),
														   ((val >> 14) & 0xFF),
														   ((val >> 4) & 0xFF)));
		}
	}
}