#pragma once

#include "types.h"

typedef struct AnimationRecord {
    /* 00 */ u32 mFileId;
    /* 04 */ s32 mEntryIndex;
    /* 08 */ s32 mAnimationSpeed;
    /* 0c */ u32 mClampBits;
    /* 10 */ u32 mUnk_10;
    /* 14 */ s32 mTexturePatternIndex;
} AnimationRecord;

extern const AnimationRecord gAnimationRecords[6];
extern const s32 gThirdRecordEntryByCharacter[2];
extern const s32 gSecondRecordEntryByCharacter[2];
extern const s32 gFirstRecordEntryByCharacter[2];
extern const s8 gBodyRows[6][2];
extern u16 gMaterialAmbient;
extern u16 gMaterialDiffuse;
