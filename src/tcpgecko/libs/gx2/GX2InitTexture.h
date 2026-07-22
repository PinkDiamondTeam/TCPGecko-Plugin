#pragma once

#include <gx2/texture.h>

void GX2InitTexture(GX2Texture *tex, unsigned int width, unsigned int height, unsigned int depth, unsigned int num_mips, GX2SurfaceFormat format, GX2SurfaceDim dimension, GX2TileMode tile);