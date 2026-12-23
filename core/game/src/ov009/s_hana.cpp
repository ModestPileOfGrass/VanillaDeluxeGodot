#include "ov009/s_hana.h"
#include "ov009/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "ov009/title_menu.h"
#include "ov009/s_logo.h"
#include "ov009/title_bird.h"
#include "ov009/title_character.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/save_blocks.h"
#include "main/text_reader_and_canvas.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/textured_strip.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"

ProcessKindRecord gSHanaRecord = {{CreateSHana, PROCESS_KIND_S_HANA, 0x12f}, LoadSHanaFiles};

Process *CreateSHana(void) {
    return new SHana();
}

const s32 gSHanaStartPosXs[2] = {0xb1d9c, 0x130d9c};

s32 SHana::TryInitOnCreate() {
    return TryCreateFittedHeap(0x80, gProcessHeap);
}

void ResetTitleSHana(SHana *sHana) {
    sHana->mPos.x = gSHanaStartPosXs[sHana->mCreationParam];
    sHana->mPos.y = -0xa0000;
    sHana->mPos.z = -0xc8000;
    sHana->mScale.x = 0x1000;
    sHana->mScale.y = 0x1000;
    sHana->mScale.z = 0x1000;
    sHana->mSHanaNsbmdAndNsbca.StartAnimation(0, 0, 0x1000, 0);
    sHana->mTriggerObject = NULL;
}

BOOL SHana::TryCreateModelsOrLocateTexture() {
    if (mCreationParam == 0) {
        NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_S_HANA1_NSBMD);
        NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_S_HANA_NSBCA);
        if (!mSHanaNsbmdAndNsbca.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0)) {
            return FALSE;
        }
    } else {
        NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_S_HANA2_NSBMD);
        NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_S_HANA_NSBCA);
        if (!mSHanaNsbmdAndNsbca.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0)) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 SHana::Release() {
    return TRUE;
}

void SHana::NotifyEndRequested() {}

s32 SHana::DrawObject() {
    Vector scrolledPos(mPos);
    scrolledPos.x = scrolledPos.x - mCreator->mScrollOffset;
    WriteTranslationMatrix(&gScratchMatrix, scrolledPos.x, scrolledPos.y, scrolledPos.z);
    mSHanaNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mSHanaNsbmdAndNsbca.DrawWithScale(&mScale);
    return TRUE;
}

s32 SHana::AdvanceOnExecute() {
    BackgroundPriority backgroundPriority = mCreator->mBackgroundPriority;
    if (backgroundPriority.mBackgroundTwoInFront == 0) {
        mPos.z = -0xc8000;
    } else {
        mPos.z = 0xc8000;
    }
    mSHanaNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    switch (mSHanaNsbmdAndNsbca.mAnimationIndex) {
        case 1:
        case 2:
            if (mSHanaNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd()) {
                mSHanaNsbmdAndNsbca.StartAnimation(0, 0, 0x1000, 0);
                mTriggerObject = NULL;
            }
            break;
    }
    return TRUE;
}

void StartSHanaAnimationForObject(SHana *sHana, WorldObject *triggerObject, s32 animationIndex) {
    if (triggerObject == sHana->mTriggerObject && animationIndex == sHana->mSHanaNsbmdAndNsbca.mAnimationIndex) {
        return;
    }
    sHana->mTriggerObject = triggerObject;
    sHana->mSHanaNsbmdAndNsbca.StartAnimation(animationIndex, 0x40000000, 0x1000, 0);
}

BOOL LoadSHanaFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_S_HANA1_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_S_HANA2_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_S_HANA_NSBCA, 0);
    return TRUE;
}
