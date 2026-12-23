#include "ov009/title_character_model.h"
#include "ov011/common.h"
#include "ov009/title_flasher.h"
#include "ov009/title_koopajr.h"
#include "ov009/shell_green_b.h"
#include "ov009/title_character.h"
#include "types.h"
#include "ov009/common.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "ov011/character_model.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "ov011/cap_model.h"
#include "animation_object_calc.h"

const s8 gTitleCharacterBodyRows[2][2] = {{1, 0}, {0, 0}};
const u32 gFileAnimationIndexByAnimation[18] = {0x0, 0x2, 0x1, 0x3, 0x4, 0x5, 0x6, 0x7,  0x8,
                                                0x9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf, 0x10, 0x11};
const TitleAnimationRecord gTitleAnimationRecords[18] = {
    {0x6e5, 0x0, 0x2000, 0x0, 0x5, 0x0},        {0x6e5, 0x2, 0x3000, 0x0, 0x5, 0x0},
    {0x6e5, 0x1, 0x4000, 0x0, 0x5, 0x0},        {0x6e5, 0x3, 0x1000, 0x40000000, 0x5, 0x0},
    {0x6e5, 0x4, 0x1000, 0x40000000, 0x5, 0x0}, {0x6e5, 0x5, 0x1000, 0x40000000, 0x5, 0x0},
    {0x6e5, 0x6, 0x1000, 0x40000000, 0x5, 0x0}, {0x6e5, 0x7, 0x1000, 0x40000000, 0x5, 0x0},
    {0x6e5, 0x8, 0x1000, 0x40000000, 0x5, 0x0}, {0x6e5, 0x9, 0x1000, 0x0, 0x5, 0x0},
    {0x6e5, 0xa, 0x1000, 0x40000000, 0x5, 0x0}, {0x6e5, 0xb, 0x1000, 0x0, 0x5, 0x0},
    {0x6e5, 0xc, 0x1000, 0x40000000, 0x5, 0x0}, {0x6e5, 0xd, 0x1000, 0x40000000, 0x5, 0x0},
    {0x6e5, 0xe, 0x1000, 0x0, 0x5, 0x0},        {0x6e5, 0xf, 0x4000, 0x0, 0x5, 0x0},
    {0x6e5, 0x10, 0x2000, 0x0, 0x5, 0x0},       {0x6e5, 0x11, 0x2000, 0x0, 0x5, 0x0},
};

TitleCharacterModel::TitleCharacterModel() {}

TitleCharacterModel::~TitleCharacterModel() {}

BOOL TitleCharacterModel::TryInitModel(u8 characterIndex, s32 animationIndex) {
    if (!mCharacterModel.TryInitModels(characterIndex, 0x6e5)) {
        return FALSE;
    }
    mCharacterIndex = characterIndex;
    mBodyRowIndex = 1;
    mBodyRow = gTitleCharacterBodyRows[mBodyRowIndex];
    mBodyIndex = mBodyRow[0];
    mCharacterModel.mBodyIndex = mBodyIndex;
    mCharacterModel.mDrawFlags = mCharacterModel.mDrawFlags & ~4;
    mAnimationIndex = -1;
    StartAnimation(animationIndex, 0);
    return TRUE;
}

void TitleCharacterModel::DrawWithScale(Vector *scale) {
    mCharacterModel.mDrawFlags = mCharacterModel.mDrawFlags & ~0x10;
    mCharacterModel.Draw(&gScratchMatrix, scale, mBodyRow[1], 0, gMaterialDiffuse, gMaterialAmbient, 0);
}

void TitleCharacterModel::AdvanceAnimation() {
    mCharacterModel.UpdateAnimations();
}

void TitleCharacterModel::StartAnimation(s32 animationIndex, s32 keepCurrentFrame) {
    mAnimationIndex = animationIndex;
    const TitleAnimationRecord *tableRow = &gTitleAnimationRecords[mAnimationIndex];
    u16 startFrame;
    if (keepCurrentFrame == 0) {
        if (tableRow->mAnimationSpeed >= 0) {
            startFrame = 0;
        } else {
            startFrame = (mCharacterModel.GetAnimationFrameCount() - 1);
        }
    } else {
        startFrame = mCharacterModel.GetAnimationFrameIndex();
    }
    u32 fileAnimationIndex = gFileAnimationIndexByAnimation[animationIndex];
    NNSG3dResFileHeader *animationFile = FindSlotFileData(tableRow->mFileId);
    if (animationFile != NULL) {
        void *animationResource = GetFileEntryByIndex(animationFile, fileAnimationIndex);
        if (animationResource != NULL) {
            mCharacterModel.StartBodyAnimation((AnimationResource *) animationResource, 0, tableRow->mClampBits,
                                               tableRow->mAnimationSpeed, startFrame);
        }
    }
    StartTexturePatternAnimation(tableRow->mTexturePatternIndex);
}

void TitleCharacterModel::StartTexturePatternAnimation(s32 animationIndex) {
    if (mTexturePatternAnimationIndex == animationIndex) {
        return;
    }
    mTexturePatternAnimationIndex = animationIndex;
    u8 characterIndex = mCharacterIndex;
    const TexturePatternRow *row = gTexturePatternRowsByCharacter[characterIndex] + mTexturePatternAnimationIndex;
    NNSG3dResFileHeader *texturePatternFile = FindSlotFileData(gTexturePatternFileIdByCharacter[characterIndex]);
    if (texturePatternFile == NULL) {
        return;
    }
    void *texturePatternResource = GetFileEntryByIndex(texturePatternFile, row->mAnimationIndex);
    if (texturePatternResource == NULL) {
        return;
    }
    mCharacterModel.StartPartAnimation((AnimationResource *) texturePatternResource, row->mCounterFlags,
                                       row->mSpeedPerCall, row->mStartFrame);
}

void TitleCharacterModel::SetBodyRowIndex(s32 bodyRowIndex) {
    if (bodyRowIndex == mBodyRowIndex) {
        return;
    }
    mBodyRowIndex = bodyRowIndex;
    mBodyRow = gTitleCharacterBodyRows[mBodyRowIndex];
    SetBodyIndex(mBodyRow[0]);
}

void TitleCharacterModel::SetBodyIndex(s32 bodyIndex) {
    if (bodyIndex == mBodyIndex) {
        return;
    }
    mCharacterModel.MoveAnimationObjects(mBodyIndex, bodyIndex);
    mBodyIndex = bodyIndex;
    mCharacterModel.mBodyIndex = mBodyIndex;
}
