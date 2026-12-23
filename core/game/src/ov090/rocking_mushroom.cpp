#include "ov090/rocking_mushroom.h"
#include "fixed12.h"
#include "ov090/rocking_mushroom_drawer.h"
#include "types.h"
#include "registers.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/quad_grid.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov000/tile_contact_find.h"
#include "main/file_slot_loading.h"
#include "ov000/reactive_object.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "geometry_flush_and_node_opcodes.h"
#include "signed_word_pair.h"
#include "background_pointer_getters.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sub_screen_animation.h"
#include "ov000/collider.h"
#include "main/emitter_managers.h"
#include "main/sound_requests.h"
#include "matrix_concat_and_fixed_division.h"
#include "fixed_vector_math_3.h"
#include "neighbor_slope_rules.h"
#include "main/frame_counter.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/textured_strip.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "ov090/common.h"
#include "heap_block_free_and_resize.h"
#include "func_step.h"

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

const u32 gMinHeights[] = {0x34000, 0x54000};

Process *CreateRockingMushroom(void) {
    return new RockingMushroom;
}

BOOL LoadRockingMushroomFiles(void) {
    LoadRockingMushroomDrawerFiles(0);
    LoadRockingMushroomDrawerFiles(1);
    return ResetNextZIndex();
}

BOOL RockingMushroom::TryCreateModelsOrLocateTexture() {
    return mDrawer.TryLocateTextures(mTextureTableIndex);
}

BOOL RockingMushroom::SetCurrentFunc(RockingMushroomFn newFunc, s32 funcArgument) {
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

void RockingMushroom::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void RockingMushroom::RefreshLines(PlaneVector *centerPos, s32 angle) {
    AngleLine *lines = mLines;
    s32 topOffset = mTopLineOffset;
    lines[0].mSideOffset = topOffset;
    lines[0].mOffset.mX = centerPos->mX;
    lines[0].mOffset.mY = centerPos->mY;
    lines[0].mAngle = angle;
    s32 halfWidth = mHalfWidth;
    s32 tableIndex = (angle >> 4) * 2;
    s32 cosine = FX_SinCosTable_[tableIndex + 1];
    s32 sine = FX_SinCosTable_[tableIndex];
    s32 rightHorizontal = MUL_FIXED12_ROUNDED(halfWidth, cosine);
    s32 topSineProduct = MUL_FIXED12_ROUNDED(topOffset, sine);
    rightHorizontal -= topSineProduct;
    s32 rightVertical = MUL_FIXED12_ROUNDED(halfWidth, sine);
    s32 topCosineProduct = MUL_FIXED12_ROUNDED(topOffset, cosine);
    rightVertical += topCosineProduct;
    s32 rightLineHorizontal = rightHorizontal + centerPos->mX;
    s32 rightLineVertical = rightVertical + centerPos->mY;
    lines[1].mOffset = PlaneVector(rightLineHorizontal, rightLineVertical);
    lines[1].mAngle = angle - 0x12e4;
    s32 leftHorizontal = MUL_FIXED12_ROUNDED(-halfWidth, cosine);
    leftHorizontal -= topSineProduct;
    s32 leftVertical = MUL_FIXED12_ROUNDED(-halfWidth, sine);
    leftVertical += topCosineProduct;
    s32 leftLineHorizontal = leftHorizontal + centerPos->mX;
    s32 leftLineVertical = leftVertical + centerPos->mY;
    lines[2].mOffset = PlaneVector(leftLineHorizontal, leftLineVertical);
    lines[2].mAngle = angle + 0x12e4;
}

BOOL RockingMushroom::IsPlayerOnLines() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 3;
    do {
        LineAttachment *attachment = line->mFirstRider;
        while (attachment != NULL) {
            ColliderObject *owner = attachment->mOwner;
            if (owner->mGroup == 1) {
                return TRUE;
            }
            attachment = attachment->mNextObject;
        }
        line++;
    } while (line < linesEnd);
    return FALSE;
}

BOOL RockingMushroom::AdvanceUntilRidden(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (IsPlayerOnLines() != 0) {
            SetCurrentFunc(&RockingMushroom::AdvanceRocking, 0);
        }
    }
    return TRUE;
}

BOOL RockingMushroom::AdvanceRocking(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mWaveAngle = mWaveAngle + mWaveAnglePerCall;
    }
    return TRUE;
}

s32 RockingMushroom::TryInitOnCreate() {
    u32 widthBits;
    s32 height;
    s32 halfHeight;
    AngleLine *lines;
    u32 creationValue;
    u32 isHeightOscillating;
    s32 halfWidth;
    creationValue = mCreationParam;
    mTextureTableIndex = (creationValue & 0x800000) >> 23;
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    mWaveAngle = 0;
    mAngle = 0;
    mWaveAnglePerCall = (s32) ((creationValue & 0x3f) << 26) >> 20;
    mAngleAmplitude = ((creationValue & 0x700) >> 8) << 11;
    widthBits = (creationValue & 0x7000) >> 12;
    s32 extraHeight = creationValue & 0x30000;
    s32 minHeight = gMinHeights[(creationValue & 0x40000) >> 18];
    isHeightOscillating = creationValue & 0x200000;
    mMinHeight = minHeight;
    if (isHeightOscillating != 0) {
        height = extraHeight + minHeight;
        mHeightAmplitude = extraHeight >> 1;
    } else {
        height = extraHeight + 0x34000;
    }
    mTopLineRise = 0xc000;
    mPos.y = mPos.y - height;
    halfHeight = height >> 1;
    mDrawPos.x = mPos.x;
    mDrawPos.y = mPos.y;
    mDrawPos.z = mPos.z;
    lines = mLines;
    mDrawPos.y = mDrawPos.y + halfHeight;
    halfWidth = (widthBits << 16) + 0xe000;
    mHalfWidth = halfWidth;
    lines[0].SetupFromArgs(this, 0, halfHeight, halfHeight + 0xc000, halfWidth, -halfWidth, 0, 0, NULL);
    lines[0].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[0].mLineFlags = POINT_LINE_FLAG_START_BLOCKED | POINT_LINE_FLAG_END_BLOCKED;
    lines[0].mLineFlags = lines[0].mLineFlags | (POINT_LINE_FLAG_NO_START_EXTENSION | POINT_LINE_FLAG_NO_END_EXTENSION);
    lines[1].SetupFromArgs(this, 0, 0, 0, 0x14330, 0, 0, 0, NULL);
    lines[1].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[1].mLineFlags = POINT_LINE_FLAG_START_BLOCKED;
    lines[1].mLineFlags = lines[1].mLineFlags | POINT_LINE_FLAG_NO_START_EXTENSION;
    lines[2].SetupFromArgs(this, 0, 0, 0, 0, -0x14330, 0, 0, NULL);
    lines[2].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[2].mLineFlags = POINT_LINE_FLAG_END_BLOCKED;
    lines[2].mLineFlags = lines[2].mLineFlags | POINT_LINE_FLAG_NO_END_EXTENSION;
    mTopLineOffset = halfHeight + 0xc000;
    {
        PlaneVector centerPos(0, halfHeight);
        RefreshLines(&centerPos, 0);
    }
    if (isHeightOscillating != 0) {
        s32 heightAmplitude = mHeightAmplitude;
        s32 tableIndex = (u16) ((u16) (mWaveAngle * 2) + 0x8000) >> 4;
        height = MUL_FIXED12_ROUNDED(heightAmplitude, FX_SinCosTable_[tableIndex * 2 + 1]);
        height += heightAmplitude;
        height += mMinHeight;
        mDrawPos.y = mPos.y + (height >> 1);
        mTopLineOffset = mTopLineRise + (height >> 1);
    }
    AngleLine *firstLine = mLines;
    firstLine[0].AddToList();
    firstLine[1].AddToList();
    firstLine[2].AddToList();
    mDrawer.InitSizes(height, widthBits, 0xc000);
    if (creationValue & 0x80000) {
        SetCurrentFunc(&RockingMushroom::AdvanceUntilRidden, 0);
    } else {
        SetCurrentFunc(&RockingMushroom::AdvanceRocking, 0);
    }
    return TRUE;
}

BOOL RockingMushroom::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    u16 waveAngle = mWaveAngle;
    if (mCreationParam & 0x200000) {
        s32 heightAmplitude = mHeightAmplitude;
        u16 angle = waveAngle * 2;
        angle += 0x8000;
        s32 tableIndex = angle >> 4;
        s32 height = MUL_FIXED12_ROUNDED(heightAmplitude, FX_SinCosTable_[tableIndex * 2 + 1]);
        height += heightAmplitude;
        height += mMinHeight;
        mDrawer.SetHeight(height);
        mDrawPos.y = mPos.y + (height >> 1);
        mTopLineOffset = mTopLineRise + (height >> 1);
    }
    u32 angle = (u16) ((mAngleAmplitude * FX_SinIdx(waveAngle)) >> 12);
    mAngle = angle;
    {
        PlaneVector centerOffset;
        centerOffset.mX = mDrawPos.x - mPos.x;
        centerOffset.mY = mDrawPos.y - mPos.y;
        RefreshLines(&centerOffset, angle);
    }
    AngleLine *lines = mLines;
    lines[0].RefreshPointsFromOwner();
    lines[1].RefreshPointsFromOwner();
    lines[2].RefreshPointsFromOwner();
    return TRUE;
}

s32 RockingMushroom::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    Vector drawPos = mDrawPos;
    Rotation rotation = mRotation;
    CallWrapPositionFunc(&drawPos, &rotation, 1);
    mDrawer.DrawAtAngle(&drawPos, mAngle);
    return TRUE;
}

s32 RockingMushroom::Release() {
    AngleLine *lines = mLines;
    lines[0].RemoveFromList();
    lines[1].RemoveFromList();
    lines[2].RemoveFromList();
    return TRUE;
}

void RockingMushroom::RefreshFromWaveAngle() {
    u16 waveAngle = mWaveAngle;
    u16 heightAngle = waveAngle * 2;
    heightAngle += 0x8000;
    s32 tableIndex = heightAngle >> 4;
    s32 heightAmplitude = mHeightAmplitude;
    s32 height = MUL_FIXED12_ROUNDED(heightAmplitude, FX_SinCosTable_[tableIndex * 2 + 1]);
    height += heightAmplitude;
    height += mMinHeight;
    height = (u32) height;
    mDrawer.SetHeight(height);
    mDrawPos.y = mPos.y + (height >> 1);
    mTopLineOffset = mTopLineRise + (height >> 1);
    u16 angle = mAngleAmplitude * FX_SinIdx(waveAngle) >> 12;
    mAngle = angle;
    PlaneVector centerOffset;
    centerOffset.mX = mDrawPos.x - mPos.x;
    centerOffset.mY = mDrawPos.y - mPos.y;
    RefreshLines(&centerOffset, angle);
}

ProcessKindRecord gRockingMushroomRecord = {{CreateRockingMushroom, 0xbd, 0xeb}, LoadRockingMushroomFiles};
