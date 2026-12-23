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
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "func_step.h"

inline ModelObject::~ModelObject() {}

Process *CreateYajirusi(void) {
    return new Yajirusi();
}

BOOL LoadYajirusiFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_YAJIRUSI_L_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_YAJIRUSI_R_NSBMD, 0);
    return TRUE;
}

BOOL Yajirusi::SetCurrentFunc(YajirusiFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void Yajirusi::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gYajirusiHandler);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL Yajirusi::NopAlwaysFalse() {
    return FALSE;
}

BOOL Yajirusi::AdvanceDefaultFunc() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        NopAlwaysFalse();
    }
    return TRUE;
}

BOOL Yajirusi::TryCreateModelsOrLocateTexture() {
    if ((mCreationParam & 1) == 0) {
        if (mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_YAJIRUSI_L_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    } else {
        if (mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_YAJIRUSI_R_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 Yajirusi::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    u32 creationParam = mCreationParam;
    mIsScaled = (creationParam >> 16) & 0xf;
    mRotation.mAngleZ = gYajirusiAngleZTable[(creationParam >> 4) & 0xf];
    if (mIsScaled == 0) {
        mPos.x += gYajirusiOffsetsX[(creationParam >> 12) & 0xf];
        mPos.y += gYajirusiOffsetsY[(creationParam >> 8) & 0xf];
    } else {
        mPos.x += gYajirusiScaledOffsetsX[(creationParam >> 12) & 0xf];
        mPos.y += gYajirusiScaledOffsetsY[(creationParam >> 8) & 0xf];
    }
    mPos.z = 0;
    if (mIsScaled != 0) {
        mScale.x = 0x900;
        mScale.y = 0x900;
        mScale.z = 0x900;
        mRotationOffset.mX = 0;
        mRotationOffset.mY = ANGLE_THREE_QUARTER_TURN;
        mDrawOffset.mX = 0;
        mDrawOffset.mY = 0;
    } else {
        mScale.x = 0x1200;
        mScale.y = 0x1200;
        mScale.z = 0x1200;
        mRotationOffset.mX = 0;
        mRotationOffset.mY = 0x18000;
        mDrawOffset.mX = 0;
        mDrawOffset.mY = 0;
    }
    mAlpha = 0xff;
    mUnk_49c = 0;
    SetCurrentFunc(&gYajirusiHandler);
    return 1;
}

BOOL Yajirusi::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 Yajirusi::DrawObject() {
    Vector drawPos(mPos);
    Rotation drawRotation(mRotation);
    RefreshDrawScale();
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatTranslationMatrix(&gScratchMatrix, 0, mRotationOffset.mY, 0);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    ConcatTranslationMatrix(&gScratchMatrix, 0, -mRotationOffset.mY, 0);
    mModel.mDrawMatrix = gScratchMatrix;
    mModel.DrawWithScale(&mDrawScale);
    return 1;
}

void Yajirusi::NotifyEndRequested() {}

s32 Yajirusi::Release() {
    return 1;
}

YajirusiFn gYajirusiHandler = &Yajirusi::AdvanceDefaultFunc;

const s32 gYajirusiOffsetsX[3] = {0, -0x20000, 0x20000};
const s16 gYajirusiAngleZTable[8] = {0, 0x2000, 0x4000, 0x6000, -0x8000, -0x6000, -0x4000, -0x2000};
const s32 gYajirusiOffsetsY[4] = {0, -0x20000, -0x40000, -0x60000};
const s32 gYajirusiScaledOffsetsY[7] = {0, -0x4000, -0x8000, -0xc000, -0x10000, -0x18000, -0x1c000};
const s32 gYajirusiScaledOffsetsX[9] = {0, -0x4000, 0x4000, -0x8000, 0x8000, -0x10000, 0x10000, -0x14000, 0x14000};
ProcessKindRecord gYajirusiRecord = {{CreateYajirusi, 0x4d, 0x59}, LoadYajirusiFiles};
