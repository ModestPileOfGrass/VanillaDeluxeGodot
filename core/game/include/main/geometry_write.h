#pragma once

#include "registers.h"
#include "types.h"

// Geometry-engine register writes for texture coordinates and vertices.
// The variants differ in which packed half carries a narrowing cast: both, one of them, or neither.

static inline void WriteTexCoord(s16 horizontalTextureCoord, s16 verticalTextureCoord) {
    reg_G3_TEXCOORD = (u16) horizontalTextureCoord | (verticalTextureCoord << 16);
}

static inline void WriteTexCoordSignExtended(s16 horizontalTextureCoord, s16 verticalTextureCoord) {
    reg_G3_TEXCOORD = horizontalTextureCoord | (verticalTextureCoord << 16);
}

static inline void WriteVertexXYZ(s16 x, s16 y, s16 z) {
    reg_G3_VTX_16 = (u16) x | ((u16) y << 16);
    reg_G3_VTX_16 = z;
}

static inline void WriteVertexXYZSignExtendedY(s16 x, s16 y, s16 z) {
    reg_G3_VTX_16 = (u16) x | (y << 16);
    reg_G3_VTX_16 = z;
}

static inline void WriteVertexXY(s16 x, s16 y) {
    reg_G3_VTX_XY = (u16) x | ((u16) y << 16);
}

static inline void WriteTexCoordAndVertexXY(u32 texCoord, u16 x, u16 y) {
    reg_G3_TEXCOORD = texCoord;
    reg_G3_VTX_XY = x | (y << 16);
}

static inline void WriteTexCoordAndVertexXYZ(u32 texCoord, u16 x, u16 y, u16 z) {
    reg_G3_TEXCOORD = texCoord;
    reg_G3_VTX_16 = x | (y << 16);
    reg_G3_VTX_16 = z;
}

static inline void WriteVertexXYZFromWideX(s32 xCoord, s16 yCoord, s16 zCoord) {
    reg_G3_VTX_16 = (u16) xCoord | (u16) yCoord << 16;
    reg_G3_VTX_16 = zCoord;
}

static inline void WriteTexCoordFromWide(s32 sCoord, s32 tCoord) {
    reg_G3_TEXCOORD = sCoord | (u16) tCoord << 16;
}
