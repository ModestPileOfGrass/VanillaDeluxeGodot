#include "ov090/tilting_mushroom.h"
#include "fixed12.h"
#include "types.h"
#include "ov090/rocking_mushroom_drawer.h"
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
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "func_step.h"

const AngleAccelerations gAngleAccelerations = {{3, 6, 0xc, 0x180}};

ProcessKindRecord gTiltingMushroomRecord = {{CreateTiltingMushroom, 0x69, 0xa5}, LoadTiltingMushroomFiles};
u32 gStalkStripTextureCoords[] = {0x6400000, 0x6400180, 0x5780000, 0x5780180, 0x4b00000, 0x4b00180,
                                  0x3e80000, 0x3e80180, 0x3200000, 0x3200180, 0x2580000, 0x2580180,
                                  0x1900000, 0x1900180, 0xc80000,  0xc80180,  0,         0x180};

Process *CreateTiltingMushroom(void) {
    return new TiltingMushroom;
}

void StalkStrip::ReadTextureParams(s32 tiltAngle) {
    u32 imageParam;
    mTextureHolder.TryReadImageParam(&imageParam, 0);
    imageParam = imageParam & ~0xf0000;
    mTexImageParam = imageParam;
    u32 paletteBase;
    mTextureHolder.TryReadPaletteBase(&paletteBase, 0);
    mTexPlttBase = paletteBase;
}

void StalkStrip::RefreshStripPoints(Vector *tipPosition, s32 tiltAngle) {
    s32 bendStep;
    s32 pointIndex;
    s16 bendAngle;
    s32 segmentNumber;
    s32 pathHorizontal;
    s32 pathVertical;
    s32 tipDepth;
    bendStep = (s16) (tiltAngle / 7);
    pointIndex = 2;
    tipDepth = 0x1000;
    mStripPoints[0][0] = -192;
    mStripPoints[0][1] = -800;
    mStripPoints[1][0] = 192;
    mStripPoints[1][1] = -800;
    bendAngle = 0;
    pathHorizontal = 0;
    pathVertical = -0x32000;
    segmentNumber = 1;
    do {
        s32 sineBend = FX_SinIdx((u16) (bendAngle + 0x4000));
        s32 cosineBend = FX_CosIdx((u16) (bendAngle + 0x4000));
        PlaneVector forwardStep(MUL_FIXED12_ROUNDED(cosineBend, 0xc800), MUL_FIXED12_ROUNDED(sineBend, 0xc800));
        pathHorizontal += forwardStep.mX;
        pathVertical += forwardStep.mY;
        if (segmentNumber == 7) {
            *tipPosition = Vector(pathHorizontal, pathVertical, tipDepth);
        }
        s32 sineSide = FX_SinIdx((u16) bendAngle);
        s32 cosineSide = FX_CosIdx((u16) bendAngle);
        PlaneVector sideStep(MUL_FIXED12_ROUNDED(cosineSide, 0xc000), MUL_FIXED12_ROUNDED(sineSide, 0xc000));
        mStripPoints[pointIndex][0] = (pathHorizontal - sideStep.mX) >> 8;
        mStripPoints[pointIndex][1] = (pathVertical - sideStep.mY) >> 8;
        mStripPoints[pointIndex + 1][0] = (pathHorizontal + sideStep.mX) >> 8;
        mStripPoints[pointIndex + 1][1] = (pathVertical + sideStep.mY) >> 8;
        segmentNumber++;
        bendAngle = bendAngle + bendStep;
        pointIndex += 2;
    } while (segmentNumber < 9);
}

void StalkStrip::SetStripAndDrawTexturedStrip(Vector *drawPos, u16 unusedTiltAngle) {
    Vector unusedVector(0x100000, 0x100000, 0x100000);
    gStripPoints = (u16 *) mStripPoints;
    gStripPointCount = 0x12;
    gStripTextureCoords = gStalkStripTextureCoords;
    gStripScale.y = (gStripScale.x = 0x100000);
    gStripScale.z = 0x100000;
    gStripTextureImageParam = mTexImageParam;
    gStripTexturePaletteBase = mTexPlttBase;
    Vector stripDrawPos = *drawPos;
    DrawTexturedStrip(&stripDrawPos);
}

void MushroomCap::RefreshOutline() {
    s32 halfWidth = (mSizeIndex + 2) << 16;
    mOutlinePoints[0].mX = -halfWidth;
    mOutlinePoints[0].mY = 0xc800;
    mOutlinePoints[1].mX = 0x8000 - halfWidth;
    mOutlinePoints[1].mY = 0x18800;
    mOutlinePoints[2].mX = halfWidth - 0x8000;
    mOutlinePoints[2].mY = 0x18800;
    mOutlinePoints[3].mX = halfWidth;
    mOutlinePoints[3].mY = 0xc800;
}

void MushroomCap::AddLinesAtOwner(TiltingMushroom *owner) {
    if (owner == NULL) {
        return;
    }
    Vector *ownerPosPtr = &owner->mPos;
    Vector savedPos = *ownerPosPtr;
    PlaneVector outline[4];
    RotateOutlinePoints(outline, owner->mTiltAngle);
    Vector *drawPosPtr = &owner->mDrawPos;
    s32 lineIndex;
    for (lineIndex = 0; lineIndex < 3; lineIndex++) {
        s32 shiftedHorizontal = drawPosPtr->x + mTipOffset.x;
        s32 shiftedDepth = drawPosPtr->z + mTipOffset.z;
        s32 shiftedVertical = drawPosPtr->y + mTipOffset.y;
        owner->mPos.x = shiftedHorizontal;
        owner->mPos.y = shiftedVertical;
        owner->mPos.z = shiftedDepth;
        {
            PlaneVector lineStart;
            lineStart.mX = outline[lineIndex].mX;
            lineStart.mY = outline[lineIndex].mY;
            PlaneVector lineEnd;
            lineEnd.mX = outline[lineIndex + 1].mX;
            lineEnd.mY = outline[lineIndex + 1].mY;
            mLines[lineIndex].SetupFromPoints(owner, &lineStart, &lineEnd);
        }
        mLines[lineIndex].AddToList();
    }
    owner->mPos.x = savedPos.x;
    owner->mPos.y = savedPos.y;
    owner->mPos.z = savedPos.z;
}

void MushroomCap::RefreshLinePoints(TiltingMushroom *owner) {
    if (owner == NULL) {
        return;
    }
    Vector *ownerPosPtr = &owner->mPos;
    Vector savedPos = *ownerPosPtr;
    PlaneVector outline[4];
    RotateOutlinePoints(outline, owner->mTiltAngle);
    Vector *drawPosPtr = &owner->mDrawPos;
    s32 lineIndex;
    for (lineIndex = 0; lineIndex < 3; lineIndex++) {
        s32 shiftedHorizontal = drawPosPtr->x + mTipOffset.x;
        s32 shiftedDepth = drawPosPtr->z + mTipOffset.z;
        s32 shiftedVertical = drawPosPtr->y + mTipOffset.y;
        owner->mPos.x = shiftedHorizontal;
        owner->mPos.y = shiftedVertical;
        owner->mPos.z = shiftedDepth;
        mLines[lineIndex].RefreshPointsFromOwner();
    }
    owner->mPos.x = savedPos.x;
    owner->mPos.y = savedPos.y;
    owner->mPos.z = savedPos.z;
}

void MushroomCap::RotateOutlinePoints(PlaneVector *rotatedPoints, s32 angle) {
    u32 pointIndex;
    s32 sineValue = FX_SinIdx((u16) angle);
    s32 cosineValue = FX_CosIdx((u16) angle);
    for (pointIndex = 0; pointIndex < 4; pointIndex++) {
        rotatedPoints[pointIndex].mX =
            (cosineValue * mOutlinePoints[pointIndex].mX - sineValue * mOutlinePoints[pointIndex].mY) >> 12;
        rotatedPoints[pointIndex].mY =
            (sineValue * mOutlinePoints[pointIndex].mX + cosineValue * mOutlinePoints[pointIndex].mY) >> 12;
    }
}

s32 MushroomCap::GetPlayerSideOnCap(s32 ownerX) {
    s32 lineIndex;
    for (lineIndex = 0; lineIndex < 3; lineIndex++) {
        LineAttachment *lineAttachment = mLines[lineIndex].mFirstRider;
        while (lineAttachment != NULL) {
            ColliderObject *attachedObject = lineAttachment->mOwner;
            if (attachedObject->mGroup == 1) {
                s32 distance = attachedObject->mPos.x - ownerX;
                if (distance > 0xc000) {
                    return 2;
                }
                if (distance < -0xc000) {
                    return 1;
                }
            }
            lineAttachment = lineAttachment->mNextObject;
        }
    }
    return 0;
}

void MushroomCap::FlushBufferAndDrawAtOffsetPosition(Vector *basePos, u16 angle) {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    reg_G3_MTX_PUSH = 0;
    Vector drawPos;
    drawPos.x = basePos->x + mTipOffset.x;
    drawPos.y = basePos->y + mTipOffset.y;
    drawPos.z = basePos->z + mTipOffset.z;
    mCapDrawer.DrawAtAngle(&drawPos, angle);
    reg_G3_MTX_POP = 1;
}

BOOL LoadTiltingMushroomFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KINOKO_KUKI_S_NSBTX, 0);
    LoadCapTextureFileByTableIndex(2);
    return TRUE;
}

BOOL TiltingMushroom::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *fileData = FindSlotFileData(FILE_ENEMY_I_KINOKO_KUKI_S_NSBTX);
    BOOL isLocated = mStalk.mTextureHolder.LocateTexture(fileData) != 0;
    if (isLocated == 0) {
        return FALSE;
    }
    return mCap.mCapDrawer.TryLocateTextureByTableIndex(2);
}

BOOL TiltingMushroom::SetCurrentFunc(TiltingMushroomFn newFunc, s32 funcArgument) {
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

BOOL TiltingMushroom::AdvanceTilt(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCap.AddLinesAtOwner(this);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceTiltAngle(mCap.GetPlayerSideOnCap(mPos.x));
        BOOL hasChanged = mTiltAngle != mAppliedTiltAngle;
        if (hasChanged != 0) {
            Vector tipPos;
            mStalk.RefreshStripPoints(&tipPos, mTiltAngle);
            mCap.mTipOffset.x = tipPos.x;
            mCap.mTipOffset.y = tipPos.y;
            mCap.mTipOffset.z = tipPos.z;
            mCap.AddLinesAtOwner(this);
            mAppliedTiltAngle = mTiltAngle;
        } else {
            mCap.RefreshLinePoints(this);
        }
    }
    return TRUE;
}

void TiltingMushroom::AdvanceTiltAngle(s32 side) {
    switch (side) {
        case 0: {  // PORT: braces, a jump may not skip an initializer
            if (mSide != 0) {
                mAngleAcceleration = mAngleSpeed >> 3;
                if (mAngleAcceleration < 0) {
                    mAngleAcceleration = -mAngleAcceleration;
                }
                mAngleSpeed = 0;
            }
            mAngleSpeed = mAngleSpeed + mAngleAcceleration;
            if (mAngleSpeed > 0x180) {
                mAngleSpeed = 0x180;
            }
            s16 angle = mTiltAngle;
            if (angle > 0) {
                mTiltAngle = angle - mAngleSpeed;
                if (mTiltAngle < 0) {
                    mTiltAngle = 0;
                }
            } else if (angle < 0) {
                mTiltAngle = angle + mAngleSpeed;
                if (mTiltAngle > 0) {
                    mTiltAngle = 0;
                }
            } else {
                mAngleSpeed = 0;
            }
            mSide = 0;
            break;
        }
        case TILTING_MUSHROOM_SIDE_INCREASE_ANGLE:
            if (mSide == 0) {
                AngleAccelerations accelerationTable = gAngleAccelerations;
                mAngleAcceleration = accelerationTable.mAngleAccelerationByCreationParam[mCreationParam & 3];
            }
            mAngleSpeed = mAngleSpeed + mAngleAcceleration;
            if (mAngleSpeed > 0x180) {
                mAngleSpeed = 0x180;
            }
            mTiltAngle = mTiltAngle + mAngleSpeed;
            if (mTiltAngle > 0x3000) {
                mTiltAngle = 0x3000;
            }
            mSide = TILTING_MUSHROOM_SIDE_INCREASE_ANGLE;
            break;
        case TILTING_MUSHROOM_SIDE_DECREASE_ANGLE:
            if (mSide == 0) {
                AngleAccelerations accelerationTable = gAngleAccelerations;
                mAngleAcceleration = accelerationTable.mAngleAccelerationByCreationParam[mCreationParam & 3];
            }
            mAngleSpeed = mAngleSpeed + mAngleAcceleration;
            if (mAngleSpeed > 0x180) {
                mAngleSpeed = 0x180;
            }
            mTiltAngle = mTiltAngle - mAngleSpeed;
            if (mTiltAngle < -0x3000) {
                mTiltAngle = -0x3000;
            }
            mSide = TILTING_MUSHROOM_SIDE_DECREASE_ANGLE;
            break;
    }
}

BOOL TiltingMushroom::AdvanceCurrentFunc(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        return FALSE;
    }
    (this->*mCurrentFunc)(funcArgument);
}

s32 TiltingMushroom::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mTiltAngle = 0;
    mAppliedTiltAngle = 0x8001;
    mSide = 0;
    mAngleSpeed = 0;
    AngleAccelerations accelerationTable = gAngleAccelerations;
    mAngleAcceleration = accelerationTable.mAngleAccelerationByCreationParam[mCreationParam & 3];
    s32 drawDepth = mPos.z;
    s32 drawHorizontal = mPos.x;
    u32 drawVertical = mPos.y - 0x32000;
    mDrawPos.x = drawHorizontal;
    mDrawPos.y = drawVertical;
    mDrawPos.z = drawDepth;
    mStalk.ReadTextureParams(mTiltAngle);
    s32 sizeIndex = mCreationParam >> 4 & 3;
    mCap.mSizeIndex = sizeIndex;
    mCap.RefreshOutline();
    mCap.mCapDrawer.SetupWithOffsetAndWidthIndex(0xc800, sizeIndex);
    SetCurrentFunc(&TiltingMushroom::AdvanceTilt, 0);
    return TRUE;
}

BOOL TiltingMushroom::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 TiltingMushroom::DrawObject() {
    mCap.FlushBufferAndDrawAtOffsetPosition(&mDrawPos, mTiltAngle);
    mStalk.SetStripAndDrawTexturedStrip(&mDrawPos, mTiltAngle);
    return TRUE;
}

void TiltingMushroom::NotifyEndRequested() {}

s32 TiltingMushroom::Release() {
    return TRUE;
}
