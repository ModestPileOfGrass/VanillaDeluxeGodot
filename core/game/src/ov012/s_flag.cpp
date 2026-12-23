#include "ov012/goal_flag.h"
#include "ov012/yajirusi.h"
#include "types.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "ov010/common.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov000/common.h"
#include "ov000/tile_contact_find.h"
#include "main/file_slot.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/sound_requests.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov010/tile_follower.h"
#include "ov010/tile_follower_platform_scale.h"
#include "main/second_startup_screen.h"
#include "main/slot_players.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

Process *CreateSFlag(void) {
    return new SFlag();
}

BOOL LoadSFlagFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_S_FLAG_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_S_FLAG_NSBCA, 0);
    return TRUE;
}

BOOL TryCreateSFlag(void) {
    Vector position;
    position.x = gSFlagPosX;
    position.y = gSFlagPosY;
    position.z = -0x80000;
    if (CreateWithStartValues(PROCESS_KIND_S_FLAG, 0, &position, NULL, NULL, NULL) == NULL) {
        return FALSE;
    }
    return TRUE;
}

SFlag::SFlag() {
    mCurrentFunc = 0;
    mPrevFunc = 0;
}

SFlag::~SFlag() {}

BOOL SFlag::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_S_FLAG_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_S_FLAG_NSBCA);
    return mSFlagNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0;
}

s32 SFlag::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return 0;
    }
    gIsGoalPoleRunDone = 0;
    mDrawOffsetY = -0x30000;
    SetCurrentFunc(&SFlag::AdvanceUntilPoleRunDoneThenRise, 0);
    return 1;
}

s32 SFlag::DrawObject() {
    Vector drawPos(mPos.x, mPos.y + mDrawOffsetY, mPos.z);
    Rotation drawAngles = mRotation;
    CallWrapPositionFunc(&drawPos, &drawAngles, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    mSFlagNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mSFlagNsbmdAndNsbca.DrawWithScale(&mScale);
    return 1;
}

s32 SFlag::AdvanceOnExecute() {
    s32 positionY = gSFlagPosY;
    s32 positionX = gSFlagPosX;
    mPos.x = positionX;
    mPos.y = positionY;
    mPos.z = -0x80000;
    AdvanceCurrentFuncOrDefault(0);
    mSFlagNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    return 1;
}

BOOL SFlag::SetCurrentFunc(SFlagFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mPrevFunc = mCurrentFunc;
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void SFlag::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&SFlag::AdvanceUntilPoleRunDoneThenRise, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

BOOL SFlag::AdvanceUntilPoleRunDoneThenRise(s32 funcArgument) {
    s32 step;
    step = mCurrentFuncStep;
    if (step != FUNC_STEP_EXIT) {
        switch (step) {
            case FUNC_STEP_ENTER:
                mCurrentFuncStep = step + 1;
                break;
            default:
                step = mCurrentFuncStep;
                if (step == 1) {
                    if (gIsGoalPoleRunDone != 0) {
                        mCurrentFuncStep = step + 1;
                        StartSoundId(SE_OBJ_FLAG_HATAMEKI, &mPos);
                        mDrawOffsetY = mDrawOffsetY + 0x2000;
                    }
                } else {
                    mDrawOffsetY = mDrawOffsetY + 0x2000;
                    if (mDrawOffsetY > -0x1000) {
                        mDrawOffsetY = -0x1000;
                    }
                }
                break;
        }
    }
    return TRUE;
}

s32 gIsGoalPoleRunDone;

ProcessKindRecord gSFlagRecord = {{CreateSFlag, 0xec, 0xc7}, LoadSFlagFiles};
