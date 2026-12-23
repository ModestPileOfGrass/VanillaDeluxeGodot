#include "geometry_clear_fog_and_matrix_stack.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "cpu_copy_clear_16.h"
#include "registers.h"
#include "geometry_render_state_2.h"
#include "fifo_clear_nop.h"

// Resets the geometry engine and its registers to the start state: clears the FIFO and the matrix stacks, sets the
// clear color, depth, fog and BG0 registers, clears the tables and sets the default polygon attributes.
void G3X_Init(void) {
    G3X_ClearFifo();
    reg_G3_END_VTXS = 0;
    while (reg_G3X_GXSTAT & 0x8000000) {
    }
    reg_G3X_DISP3DCNT = 0;
    reg_G3X_GXSTAT = 0;
    reg_G2_BG0OFS = 0;
    reg_G3X_DISP3DCNT |= REG_G3X_DISP3DCNT_GO_MASK;
    reg_G3X_DISP3DCNT |= REG_G3X_DISP3DCNT_RO_MASK;
    reg_G3X_DISP3DCNT &= ~(REG_G3X_DISP3DCNT_GO_MASK | REG_G3X_DISP3DCNT_RO_MASK | REG_G3X_DISP3DCNT_THS_MASK);
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~(REG_G3X_DISP3DCNT_GO_MASK | REG_G3X_DISP3DCNT_RO_MASK)) | 0x10;
    reg_G3X_DISP3DCNT &= (u16) ~(REG_G3X_DISP3DCNT_GO_MASK | REG_G3X_DISP3DCNT_RO_MASK | REG_G3X_DISP3DCNT_ATE_MASK);
    reg_G3X_GXSTAT |= 0x8000;
    reg_G3X_GXSTAT = (reg_G3X_GXSTAT & ~0xc0000000) | 0x80000000;
    G3X_InitMtxStack();
    reg_G3X_CLEAR_COLOR = 0;
    reg_G3X_CLEAR_DEPTH = 0x7fff;
    reg_G3X_CLRIMAGE_OFFSET = 0;
    reg_G3X_FOG_COLOR = 0;
    reg_G3X_FOG_OFFSET = 0;
    reg_G2_BG0CNT &= ~REG_G2_BG0CNT_PRIORITY_MASK;
    G3X_InitTable();
    reg_G3_POLYGON_ATTR = 0x1f0080;
    reg_G3_TEXIMAGE_PARAM = 0;
    reg_G3_TEXPLTT_BASE = 0;
}

// Waits for the geometry engine, resets the matrix stacks and sets the default polygon attributes, texture
// parameters and palette base.
void G3X_Reset(void) {
    while (reg_G3X_GXSTAT & 0x8000000) {
    }
    reg_G3X_GXSTAT |= 0x8000;
    reg_G3X_DISP3DCNT |= REG_G3X_DISP3DCNT_GO_MASK;
    reg_G3X_DISP3DCNT |= REG_G3X_DISP3DCNT_RO_MASK;
    G3X_ResetMtxStack();
    reg_G3_POLYGON_ATTR = 0x1f0080;
    reg_G3_TEXIMAGE_PARAM = 0;
    reg_G3_TEXPLTT_BASE = 0;
}

// Writes 128 zero words to the geometry FIFO, then waits for the geometry engine.
void G3X_ClearFifo(void) {
    GXi_NopClearFifo128_((void *) &reg_G3X_GXFIFO);
    while (reg_G3X_GXSTAT & 0x8000000) {
    }
}

// Pops the projection and position vector stacks to their bottom and loads the identity matrix into the texture,
// projection and position vector matrices.
void G3X_InitMtxStack(void) {
    s32 positionLevel;
    s32 projectionLevel;

    reg_G3X_GXSTAT |= 0x8000;
    while (G3X_GetMtxStackLevelPV(&positionLevel) != 0) {
    }
    while (G3X_GetMtxStackLevelPJ(&projectionLevel) != 0) {
    }
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_MTX_MODE = 0;
    if (projectionLevel != 0) {
        reg_G3_MTX_POP = projectionLevel;
    }
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_MTX_MODE = 2;
    reg_G3_MTX_POP = positionLevel;
    reg_G3_MTX_IDENTITY = 0;
}

// As G3X_InitMtxStack, except that the projection matrix does not get the identity matrix.
void G3X_ResetMtxStack(void) {
    s32 positionLevel;
    s32 projectionLevel;

    reg_G3X_GXSTAT |= 0x8000;
    while (G3X_GetMtxStackLevelPV(&positionLevel) != 0) {
    }
    while (G3X_GetMtxStackLevelPJ(&projectionLevel) != 0) {
    }
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_MTX_MODE = 0;
    if (projectionLevel != 0) {
        reg_G3_MTX_POP = projectionLevel;
    }
    reg_G3_MTX_MODE = 2;
    reg_G3_MTX_POP = positionLevel;
    reg_G3_MTX_IDENTITY = 0;
}

// With enable nonzero, sets the fog offset and the fog mode and slope bits of DISP3DCNT and turns the fog on;
// otherwise clears the fog bits.
void G3X_SetFog(s32 enable, u32 fogMode, u32 fogSlope, u32 fogOffset) {
    if (enable != 0) {
        reg_G3X_FOG_OFFSET = fogOffset;
        reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~(REG_G3X_DISP3DCNT_GO_MASK | REG_G3X_DISP3DCNT_RO_MASK |
                                                   REG_G3X_DISP3DCNT_FOG_SHIFT_MASK | REG_G3X_DISP3DCNT_FMOD_MASK)) |
                            ((fogSlope << 8) | (fogMode << 6) | 0x80);
    } else {
        reg_G3X_DISP3DCNT = reg_G3X_DISP3DCNT &
                            (u16) ~(REG_G3X_DISP3DCNT_GO_MASK | REG_G3X_DISP3DCNT_RO_MASK | REG_G3X_DISP3DCNT_FME_MASK);
    }
}

// Copies the 16 words of the clip matrix to dest. Returns -1 while the geometry engine is busy, 0 otherwise.
s32 G3X_GetClipMtx(void *dest) {
    if (reg_G3X_GXSTAT & 0x8000000) {
        return -1;
    }
    MI_Copy64B((const void *) HW_PTR(0x04000640), dest);
    return 0;
}

// Copies the 9 words of the vector matrix to dest. Returns -1 while the geometry engine is busy, 0 otherwise.
s32 G3X_GetVectorMtx(void *dest) {
    if (reg_G3X_GXSTAT & 0x8000000) {
        return -1;
    }
    MI_Copy36B((const void *) HW_PTR(0x04000680), dest);
    return 0;
}

// Copies the 8 words of fogTable to the fog table registers.
void G3X_SetFogTable(const void *fogTable) {
    MI_Copy32B(fogTable, (void *) HW_PTR(0x04000360));
}

void G3X_SetToonTable(const u16 *toonTable) {
    MIi_CpuCopy16(toonTable, (void *) HW_PTR(0x04000380), 0x40);
}

void G3X_SetClearColor(u32 rgb, u32 alpha, u16 depth, u32 polygonID, s32 fog) {
    u32 value;

    value = rgb | (alpha << 16) | (polygonID << 24);
    if (fog != 0) {
        value |= 0x8000;
    }
    reg_G3X_CLEAR_COLOR = value;
    reg_G3X_CLEAR_DEPTH = depth;
}
