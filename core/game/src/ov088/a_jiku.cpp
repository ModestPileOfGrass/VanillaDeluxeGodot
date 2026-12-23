#include "ov088/a_jiku.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov088/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov010/tiled_part_quad_bar.h"
#include "main/remembered_game_state.h"
#include "main/smoothed_value.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov012/yajirusi.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/view_bounds_checks.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "heap_block_free_and_resize.h"
#include "func_step.h"

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

ProcessKindRecord gAJikuRecord = {{CreateAJiku, 0xba, 0xe7}, LoadAJikuFilesAndResetNextZIndex};

Process *CreateAJiku(void) {
    return new AJiku();
}

BOOL LoadAJikuFilesAndResetNextZIndex(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_A_JIKU_NSBMD, 0);
    LoadFileById(FILE_ENEMY_WHEEL_LIFT_NSBTX);
    return ResetNextZIndex();
}

BOOL AJiku::TryCreateModelsOrLocateTexture() {
    if (mAJikuNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_A_JIKU_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return mWheelLiftNsbtx.TryLocateTextureById(0x613);
}

void AJiku::NopDraw() {}

void AJiku::FlushBufferAndDrawWithModel() {
    NNS_G3dGeFlushBuffer();
    DrawAtFourOffsets();
    {
        Vector modelPosition = mPos;
        modelPosition.z = modelPosition.z - 0x400;
        WriteTranslationMatrix(&gScratchMatrix, modelPosition.x, modelPosition.y, modelPosition.z);
    }
    ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
    mAJikuNsbmd.mDrawMatrix = gScratchMatrix;
    mAJikuNsbmd.DrawWithScale(&mScale);
}

BOOL AJiku::SetCurrentFunc(AJikuFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void AJiku::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void AJiku::InitLines() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 4;
    do {
        line->SetupFromArgs(this, 0, 0, 0x8000, 0x34000, -0x34000, 0, 0, NULL);
        line++;
    } while (line < linesEnd);
}

void AJiku::RemoveLinesFromList() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 4;
    do {
        line->RemoveFromList();
        line++;
    } while (line < linesEnd);
}

void AJiku::UpdateLinePointsFromOwner() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 4;
    do {
        line->RefreshPointsFromOwner();
        line++;
    } while (line < linesEnd);
}

void AJiku::DrawAtFourOffsets() {
    AngleLine *record = mLines;
    AngleLine *recordsEnd = record + 4;
    do {
        Vector position = mPos;
        position.x = position.x + record->mOffset.mX;
        position.y = position.y + record->mOffset.mY;
        position.x = position.x & -0x1000;
        position.y = position.y & -0x1000;
        G3_LoadMtx43(&gViewMatrix);
        static Vector quadOffset(-0x30000, 0x8000, 0);
        mWheelLiftNsbtx.DrawQuadsOfLength(&position, &quadOffset, 0x60000, 0);
        record++;
    } while (record < recordsEnd);
}

void AJiku::UpdateLineOffsets() {
    s32 angle = mRotation.mAngleZ;
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 4;
    do {
        s32 tableIndex = (u16) angle >> 4;
        s32 horizontalOffset;
        horizontalOffset = FX_SinCosTable_[tableIndex * 2 + 1];
        horizontalOffset = horizontalOffset * 0x60U;
        line->mOffset = PlaneVector(horizontalOffset, FX_SinCosTable_[tableIndex * 2] * 0x60);
        angle += 0x4000;
        line++;
    } while (line < linesEnd);
}

void AJiku::RemoveLinesFromList2() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 4;
    do {
        line->RemoveFromList();
        line++;
    } while (line < linesEnd);
}

void AJiku::AddLinesToList() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 4;
    do {
        line->AddToList();
        line++;
    } while (line < linesEnd);
}

BOOL AJiku::AdvanceHiddenState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mDrawFunc = &AJiku::NopDraw;
        RemoveLinesFromList2();
    } else if (step != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            SetCurrentFunc(&AJiku::AdvanceShownState, 0);
        }
    }
    return TRUE;
}

BOOL AJiku::AdvanceShownState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mRotation.mAngleZ = 0;
        AddLinesToList();
        mDrawFunc = &AJiku::FlushBufferAndDrawWithModel;
    } else if (step != FUNC_STEP_EXIT) {
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            SetCurrentFunc(&AJiku::AdvanceHiddenState, 0);
        } else {
            mRotation.mAngleZ = mRotation.mAngleZ + mAnglePerCall;
            UpdateLineOffsets();
        }
    }
    return TRUE;
}

const s16 gAJikuAnglesPerCall[] = {0x80, -0x80};

s32 AJiku::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    mWheelLiftNsbtx.SetupWithFlipBits(0);
    mScale.x = 0x2000;
    mScale.y = 0x2000;
    mScale.z = 0x2000;
    mRotation.mAngleZ = 0;
    InitLines();
    UpdateLineOffsets();
    u32 parameter = mCreationParam;
    mAnglePerCall = gAJikuAnglesPerCall[(parameter & 0x10000) >> 16];
    mCurrentFunc = 0;
    u32 gatedBit = parameter & 0x10000000;
    mFlagGated = gatedBit;
    if (gatedBit != 0) {
        SetCurrentFunc(&AJiku::AdvanceHiddenState, 0);
    } else {
        SetCurrentFunc(&AJiku::AdvanceShownState, 0);
    }
    return TRUE;
}

BOOL AJiku::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    UpdateLinePointsFromOwner();
    return TRUE;
}

s32 AJiku::DrawObject() {
    (this->*mDrawFunc)();
    return TRUE;
}

s32 AJiku::Release() {
    RemoveLinesFromList();
    return TRUE;
}
