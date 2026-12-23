#include "ov090/seesaw_mushroom.h"
#include "fixed12.h"
#include "ov090/mushroom_drawers.h"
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
#include "timing.h"
#include "main/sound_ids.h"

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

ProcessKindRecord gSeesawMushroomRecord = {{CreateSeesawMushroom, 0xbe, 0xec}, LoadSeesawMushroomFiles};

Process *CreateSeesawMushroom(void) {
    return new SeesawMushroom;
}

BOOL LoadSeesawMushroomFiles(void) {
    LoadSeesawMushroomDrawerFiles();
    return ResetNextZIndex();
}

BOOL SeesawMushroom::TryCreateModelsOrLocateTexture() {
    return mDrawer.TryLocateTextures();
}

void SeesawMushroom::RefreshLinesAtAngle(u16 angle) {
    PlaneVector *lineCenter = &mLineCenter;
    s16 angleValue = angle;
    AngleLine *lines = mLines;
    lines[0].mAngle = angleValue;
    s32 limitState = 0;
    if (angleValue >= -0x2000 && angleValue <= 0x2000) {
        lines[0].mLineKind = 0;
    } else {
        lines[0].mLineKind = 1;
    }
    if (mTimer == 0) {
        if (angleValue >= -0x2c00 && angleValue <= 0x2c00) {
            lines[0].mTileType = 0;
            limitState = 2;
        } else {
            mTimer = 0;
            limitState = 1;
            if (angleValue < -0x2c00) {
                mAngle = -0x2c00;
            } else if (angleValue > 0x2c00) {
                mAngle = 0x2c00;
            }
        }
    }
    s32 tableIndex = (angle >> 4) * 2;
    s32 cosine = FX_SinCosTable_[tableIndex + 1];
    s32 sine = FX_SinCosTable_[tableIndex];
    s32 halfWidth = mHalfWidth;
    s32 topOffset = 0x3e000;
    PlaneVector rightPoint;
    rightPoint.mX = MUL_FIXED12_ROUNDED(halfWidth, cosine);
    s32 topSineProduct = MUL_FIXED12_ROUNDED(sine, topOffset);
    rightPoint.mX -= topSineProduct;
    rightPoint.mY = MUL_FIXED12_ROUNDED(halfWidth, sine);
    s32 topCosineProduct = MUL_FIXED12_ROUNDED(cosine, topOffset);
    rightPoint.mY += topCosineProduct;
    rightPoint.mX += lineCenter->mX;
    rightPoint.mY += lineCenter->mY;
    lines[1].mOffset.mX = rightPoint.mX;
    lines[1].mOffset.mY = rightPoint.mY;
    s16 rightAngle;
    if (angleValue < -0x1800) {
        rightAngle = angleValue;
    } else {
        rightAngle = angle - 0x12e4;
    }
    lines[1].mLineKind = 0;
    if (rightAngle >= -0x2000 && rightAngle <= 0x2000) {
        lines[1].mLineKind = 0;
    } else {
        lines[1].mLineKind = 1;
    }
    lines[1].mAngle = rightAngle;
    if (limitState != 1) {
        if (limitState == 2) {
            lines[1].mTileType = 0;
        }
    }
    PlaneVector leftPoint;
    leftPoint.mX = MUL_FIXED12_ROUNDED(-halfWidth, cosine);
    leftPoint.mX -= topSineProduct;
    leftPoint.mY = MUL_FIXED12_ROUNDED(-halfWidth, sine);
    leftPoint.mY += topCosineProduct;
    leftPoint.mX += lineCenter->mX;
    leftPoint.mY += lineCenter->mY;
    lines[2].mOffset.mX = leftPoint.mX;
    lines[2].mOffset.mY = leftPoint.mY;
    s16 leftAngle = angleValue;
    if (angleValue <= 0x1800) {
        leftAngle = angle + 0x12e4;
    }
    lines[2].mLineKind = 0;
    if (leftAngle >= -0x2000 && leftAngle <= 0x2000) {
        lines[2].mLineKind = 0;
    } else {
        lines[2].mLineKind = 1;
    }
    lines[2].mAngle = leftAngle;
    if (limitState == 1) {
        return;
    }
    if (limitState == 2) {
        lines[2].mTileType = 0;
    }
}

s32 SeesawMushroom::ComputeRestoringAcceleration() {
    u32 angleSpeed;
    s32 angle;
    angle = mAngle;
    angleSpeed = mAngleSpeed;
    angleSpeed = (s16) angleSpeed;
    angle = -angle;
    return (angle << 16 >> 18) - angleSpeed;
}

s32 SeesawMushroom::ComputeRiderAccelerationOrHold() {
    s32 riderAcceleration = 0;
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 3;
    do {
        LineAttachment *attachment = line->mFirstRider;
        while (attachment != NULL) {
            SlotPlayer *player = (SlotPlayer *) attachment->mOwner;
            if (player->mGroup == 1) {
                if (player->mContactFlags & SLOT_PLAYER_CONTACT_X_BLOCKED_MASK) {
                    mTimer = 4;
                    return 0;
                }
                s32 offset = player->mPos.x;
                offset = offset - mPos.x;
                if (offset < 0) {
                    offset = offset + 0x4000;
                    if (offset >= 0) {
                        offset = 0;
                    }
                } else {
                    offset = offset - 0x4000;
                    if (offset < 0) {
                        offset = 0;
                    }
                }
                riderAcceleration = riderAcceleration - (MUL_FIXED12_ROUNDED(offset, 0x1000) >> 12);
            }
            attachment = attachment->mNextObject;
        }
        line++;
    } while (line < linesEnd);
    return riderAcceleration;
}

s32 SeesawMushroom::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    s32 widthIndex = (mCreationParam & 0x30) >> 4;
    mDrawer.InitSizes(widthIndex);
    mPos.y = mPos.y - 0x64000;
    AngleLine *lines = mLines;
    mDrawPos.x = mPos.x;
    mDrawPos.y = mPos.y;
    mDrawPos.z = mPos.z;
    mDrawPos.y = mDrawPos.y + 0x32000;
    s32 halfWidth = (widthIndex << 16) + 0xe000;
    mHalfWidth = halfWidth;
    lines[0].SetupFromArgs(this, 0, 0x32000, 0x3e000, halfWidth, -halfWidth, 0, 0, NULL);
    lines[0].mLineFlags = POINT_LINE_FLAG_START_BLOCKED | POINT_LINE_FLAG_END_BLOCKED;
    lines[0].mLineKind = 1;
    lines[0].mLineFlags = lines[0].mLineFlags | (POINT_LINE_FLAG_NO_START_EXTENSION | POINT_LINE_FLAG_NO_END_EXTENSION);
    lines[1].SetupFromArgs(this, 0, 0, 0, 0x14330, 0, 0, 0, NULL);
    lines[1].mLineFlags = POINT_LINE_FLAG_START_BLOCKED;
    lines[1].mLineKind = 1;
    lines[1].mLineFlags = lines[1].mLineFlags | POINT_LINE_FLAG_NO_START_EXTENSION;
    lines[2].SetupFromArgs(this, 0, 0, 0, 0, -0x14330, 0, 0, NULL);
    lines[2].mLineFlags = POINT_LINE_FLAG_END_BLOCKED;
    lines[2].mLineKind = 1;
    lines[2].mLineFlags = lines[2].mLineFlags | POINT_LINE_FLAG_NO_END_EXTENSION;
    mLineCenter.mX = 0;
    mLineCenter.mY = 0x32000;
    RefreshLinesAtAngle(0);
    mLines[0].AddToList();
    lines[1].AddToList();
    lines[2].AddToList();
    mAngleSpeed = 0;
    mAngle = 0;
    mTimer = 0;
    return TRUE;
}

BOOL SeesawMushroom::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    s32 acceleration = ComputeRiderAccelerationOrHold();
    s32 restoringAcceleration = ComputeRestoringAcceleration();
    if (acceleration != 0) {
        if ((acceleration ^ restoringAcceleration) >= 0) {
            acceleration = acceleration + restoringAcceleration;
        }
    } else {
        acceleration = restoringAcceleration;
    }
    if (acceleration < -192) {
        acceleration = -192;
    } else if (acceleration > 192) {
        acceleration = 192;
    }
    mAngleSpeed = mAngleSpeed + acceleration;
    if (mAngle > -1 && mAngle < 1 && mAngleSpeed > -1 && mAngleSpeed < 1) {
        mAngleSpeed = 0;
        mAngle = 0;
    }
    if (mTimer != 0) {
        mAngleSpeed = 0;
        mTimer = mTimer - 1;
    }
    if (mAngleSpeed > 384) {
        mAngleSpeed = 384;
    } else if (mAngleSpeed < -384) {
        mAngleSpeed = -384;
    }
    mAngle = mAngle + mAngleSpeed;
    if (mAngle < -0x3000) {
        mAngle = -0x3000;
    } else if (mAngle > 0x3000) {
        mAngle = 0x3000;
    }
    RefreshLinesAtAngle(mAngle);
    AngleLine *lines = mLines;
    lines[0].RefreshPointsFromOwner();
    lines[1].RefreshPointsFromOwner();
    lines[2].RefreshPointsFromOwner();
    if ((mAngle < -256 && mAngleSpeed < 0) || (mAngle > 256 && mAngleSpeed > 0)) {
        StartSoundIdUnlessRunning(SE_OBJ_SISO_KINO, &mPos);
    }
    return TRUE;
}

s32 SeesawMushroom::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mDrawer.DrawAtAngle(&mDrawPos, mAngle);
    return TRUE;
}

s32 SeesawMushroom::Release() {
    AngleLine *lines = mLines;
    lines[0].RemoveFromList();
    lines[1].RemoveFromList();
    lines[2].RemoveFromList();
    return TRUE;
}
