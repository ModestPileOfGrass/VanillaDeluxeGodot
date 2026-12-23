#include "ov008/world_map_character_model.h"
#include "main/file_slot_loading.h"
#include "ov008/world_map.h"
#include "ov011/common.h"
#include "ov011/character_model.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "ov011/cap_model.h"
#include "types.h"
#include "ov011/slot_player_state.h"
#include "animation_object_calc.h"

const s32 gThirdRecordEntryByCharacter[2] = {0, 6};
const s32 gSecondRecordEntryByCharacter[2] = {2, 8};
const s32 gFirstRecordEntryByCharacter[2] = {1, 7};
const s8 gBodyRows[6][2] = {{1, 0}, {0, 0}, {0, 1}, {1, 0}, {0, 0}, {0, 0}};
const AnimationRecord gAnimationRecords[6] = {
    {0x6e3, 9, 0x1000, 0, 10, 0}, {0x6e3, 2, 0x1000, 0, 5, 0},          {0x6e3, 0, 0x1000, 0, 5, 0},
    {0x6e3, 3, 0x1000, 0, 0, 0},  {0x6e3, 4, 0x1000, 0x40000000, 0, 0}, {0x6e3, 5, 0x1000, 0x40000000, 0, 0}};

WorldMapCharacterModel::WorldMapCharacterModel() {}

WorldMapCharacterModel::~WorldMapCharacterModel() {}

BOOL WorldMapCharacterModel::TryInitModel(u8 characterIndex, s32 power, s32 animationIndex) {
    if (mModel.TryInitModels(characterIndex, 0x6e3) == 0) {
        return FALSE;
    }
    mCharacterIndex = characterIndex;
    switch (power) {
        case 0:
        case 1:
        case 2:
            mBodyRowIndex = power;
            break;
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
            mBodyRowIndex = 4;
            break;
        default:
            mBodyRowIndex = 0;
            break;
    }
    mBodyRow = gBodyRows[mBodyRowIndex];
    mBodyIndex = mBodyRow[0];
    mModel.mBodyIndex = mBodyIndex;
    mModel.mDrawFlags = mModel.mDrawFlags & ~4;
    mAnimationIndex = -1;
    StartAnimation(animationIndex, 0);
    return TRUE;
}

void WorldMapCharacterModel::DrawWithMatrixAndScale(MtxFx43 *matrix, Vector *scale) {
    if (mBodyRowIndex == 4) {
        mModel.mDrawFlags = mModel.mDrawFlags | 0x10;
    } else {
        mModel.mDrawFlags = mModel.mDrawFlags & ~0x10;
    }
    mModel.Draw(matrix, scale, mBodyRow[1], 0, gMaterialDiffuse, gMaterialAmbient, 0);
}

void WorldMapCharacterModel::AdvanceAnimationUnlessFrozen(s32 freezeFlags) {
    if (freezeFlags != 0) {
        return;
    }
    mModel.UpdateAnimations();
}

void WorldMapCharacterModel::StartAnimation(s32 animationIndex, s32 keepCurrentFrame) {
    mAnimationIndex = animationIndex;
    const AnimationRecord *tableRow = &gAnimationRecords[mAnimationIndex];
    s32 entryIndex = tableRow->mEntryIndex;
    u16 startFrame;
    if (keepCurrentFrame == 0) {
        if (tableRow->mAnimationSpeed >= 0) {
            startFrame = 0;
        } else {
            startFrame = (mModel.GetAnimationFrameCount() - 1);
        }
    } else {
        startFrame = mModel.GetAnimationFrameIndex();
    }
    switch (mAnimationIndex) {
        case 0:
            if (mBodyIndex != 1) {
                entryIndex = gFirstRecordEntryByCharacter[mCharacterIndex];
            }
            break;
        case 1:
            entryIndex = gSecondRecordEntryByCharacter[mCharacterIndex];
            break;
        case 2:
            entryIndex = gThirdRecordEntryByCharacter[mCharacterIndex];
            break;
    }
    NNSG3dResFileHeader *animationFile = FindSlotFileData(tableRow->mFileId);
    if (animationFile != NULL) {
        void *animationResource = GetFileEntryByIndex(animationFile, entryIndex);
        if (animationResource != NULL) {
            mModel.StartBodyAnimation((AnimationResource *) animationResource, 0, tableRow->mClampBits,
                                      tableRow->mAnimationSpeed, startFrame);
        }
    }
    StartTexturePatternAnimation(tableRow->mTexturePatternIndex);
}

void WorldMapCharacterModel::StartTexturePatternAnimation(s32 animationIndex) {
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
    mModel.StartPartAnimation((AnimationResource *) texturePatternResource, row->mCounterFlags, row->mSpeedPerCall,
                              row->mStartFrame);
}
