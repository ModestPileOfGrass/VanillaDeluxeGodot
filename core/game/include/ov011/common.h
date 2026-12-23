#pragma once
#include "types.h"
#include "main/file_slot.h"

typedef struct TexturePatternRow {
    /* 00 */ u32 mAnimationIndex;
    /* 04 */ s32 mCounterFlags;
    /* 08 */ s32 mSpeedPerCall;
    /* 0c */ u16 mStartFrame;
    /* 0e */ u8 pad_0e[2];
} TexturePatternRow;

extern const TexturePatternRow *gTexturePatternRowsByCharacter[];

class ApproachPoint {
public:
    ApproachPoint();
    virtual ~ApproachPoint();

    /* 04 */ Vector mPos;
};

#define CAP_MODEL_KIND_GOAL_PUTON_CAP 5

#define CAP_MODEL_KIND_KISS 6

#define CAP_MODEL_KIND_SHY 7

#define CAP_MODEL_KIND_ESCORT 8

#define CHARACTER_MODEL_DRAW_FLAG_CAP 2

#define CHARACTER_MODEL_DRAW_FLAG_SHELL 0x10

#define CHARACTER_MODEL_DRAW_FLAG_PART_LOW 4

#define CHARACTER_MODEL_DRAW_FLAG_PART_HIGH 8
