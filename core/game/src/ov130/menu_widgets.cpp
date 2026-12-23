#include "ov130/sound_engine.h"
#include "ov127/common.h"
#include "ov130/object_archive_loading.h"
#include "types.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/archive_slots.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/second_startup_screen.h"
#include "main/connection_callback_queue.h"
#include "main/save_blocks.h"
#include "main/sub_screen_animation.h"
#include "main/screen_transition_process.h"
#include "main/course_table.h"
#include "main/g3x_init.h"
#include "main/minigames_text_screen.h"
#include "main/set_next_and_loaded_object_id.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/approach_target_values.h"
#include "sound_main_init_and_channel_locks.h"
#include "sound_archive_item_loading.h"
#include "stream_main_and_output_effects.h"
#include "sound_command_queue_7.h"
#include "ov130/animation_file.h"
#include "ov130/menu_widgets.h"
#include "main/nameplate_screen.h"
#include "main/textured_strip.h"
#include "main/remembered_game_state.h"
#include "main/slot_players.h"
#include "main/file_slot_loading.h"
#include "main/common.h"
#include "autoload_2/vector.h"
#include "geometry_buffer_op_write.h"
#include "fixed_vector_math_3.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "model_material_set.h"
#include "animation_object_calc.h"
#include "render_object_animation_objects.h"
#include "model_draw_state.h"
#include "parent_start_and_heap_forwarding.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "render_object_resources.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "render_object_init_function.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov000/reactive_object.h"
#include "main/file_slot.h"
#include "flush_memcmp_raise_and_string_copy.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/main_oam_entries.h"
#include "ov130/common.h"
#include "ov130/hub_screen.h"
#include "model_set_and_texture_getters.h"
#include "main/oam_source_entry_tables.h"

u8 gRowSpacingByPlayerCount[4] = {0x00, 0x38, 0x2c, 0x24};
u8 gFirstRowByPlayerCount[4] = {0x00, 0x2a, 0x1e, 0x12};
u8 gSlideRowByPlayerCountAndPlayer[4][4] = {
    {0x60, 0xd0, 0xd0, 0xd0},
    {0x30, 0x80, 0xd0, 0xd0},
    {0x20, 0x60, 0xa0, 0xd0},
    {0x18, 0x48, 0x78, 0xa8},
};

void *InitModelFileAndReturn(void *file, u32 fileId) {
    InitReferenceCountedFileAndReturn(file, fileId);
    return file;
}

ReferenceCountedFile *SetModelFileIdGlobalAndReturnFile(ReferenceCountedFile *referenceCountedFile) {
    SetFileIdGlobal(referenceCountedFile);
    return referenceCountedFile;
}

BOOL NopAlwaysTrueAfterResSetup(ReferenceCountedFile *referenceCountedFile) {
    return TRUE;
}

NNSG3dResFileHeader *AcquireFileHeaderWithResSetup(ReferenceCountedFile *referenceCountedFile) {
    NNSG3dResFileHeader *fileHeader = (NNSG3dResFileHeader *) AcquireFileReference(referenceCountedFile);
    if (referenceCountedFile->mReferenceCount == 1 && fileHeader != NULL) {
        NNS_G3dResDefaultSetup((u32 *) fileHeader);
        NopAlwaysTrueAfterResSetup(referenceCountedFile);
    }
    return fileHeader;
}

void *InitAnimationFileAndReturn(void *file, u32 fileId) {
    InitReferenceCountedFileAndReturn(file, fileId);
    return file;
}

ReferenceCountedFile *SetAnimationFileIdGlobalAndReturnFile(ReferenceCountedFile *referenceCountedFile) {
    SetFileIdGlobal(referenceCountedFile);
    return referenceCountedFile;
}

NNSG3dResFileHeader *AcquireFileHeader(ReferenceCountedFile *referenceCountedFile) {
    return (NNSG3dResFileHeader *) AcquireFileReference(referenceCountedFile);
}

Widget::Widget() {}

Widget::~Widget() {}

void Widget::InitWidget(s32 touchKind, s32 centerColumn, s32 centerRow, s16 halfWidth, s16 halfHeight) {
    mTouchKind = touchKind;
    mPosX = centerColumn;
    mPosY = centerRow;
    mTouchHalfWidth = halfWidth;
    mTouchHalfHeight = halfHeight;
    mFlipTimer = 0;
    mIsAlternateImage = 0;
    mWasInside = 0;
    if (mTouchKind >= 1) {
        mIsEnabled = 1;
    }
    mFlipTimerMax = 10;
}

void Widget::UpdateItem() {
    if (mFlipTimer <= 0) {
        return;
    }
    mFlipTimer = mFlipTimer - gIrqsPerFrame;
    if (mFlipTimer > 0) {
        return;
    }
    if (mIsAlternateImage != 0) {
        mIsAlternateImage = 0;
    } else {
        mIsAlternateImage = 1;
    }
}

void Widget::DrawItem() {}

BOOL Widget::TryTakePress(s32 slotIndex) {
    if (mIsEnabled == 0 || mFlipTimer != 0) {
        return FALSE;
    }
    if (slotIndex < 0) {
        slotIndex = gOwnParticipantIndex;
    }
    BOOL isTaken = FALSE;
    BOOL isInside = FALSE;
    if (gTouchRecords[slotIndex].mDown != 0) {
        s32 horizontalDistance = gTouchRecords[slotIndex].mX - mPosX;
        s32 verticalDistance = gTouchRecords[slotIndex].mY - mPosY;
        if (horizontalDistance >= -mTouchHalfWidth && horizontalDistance <= mTouchHalfWidth &&
            verticalDistance >= -mTouchHalfHeight && verticalDistance <= mTouchHalfHeight) {
            isInside = TRUE;
        }
    }
    if (isInside != 0) {
        s32 touchKind = mTouchKind;
        if ((touchKind == 1 && gTouchRecords[slotIndex].mDownChanged != 0) || (touchKind == 2 && mWasInside == 0)) {
            isTaken = TRUE;
        }
    }
    mWasInside = isInside;
    return isTaken;
}

void Widget::ShowAlternateImageOrFlip() {
    if (mIsAlternateImage == 0) {
        mIsAlternateImage = 1;
        return;
    }
    FlipImageAndStartTimer();
}

void Widget::FlipImageAndStartTimer() {
    if (mIsAlternateImage != 0) {
        mIsAlternateImage = 0;
    } else {
        mIsAlternateImage = 1;
    }
    mFlipTimer = mFlipTimerMax;
}

MovingWidget::MovingWidget() {}

MovingWidget::~MovingWidget() {}

void MovingWidget::InitMovingWidget(s32 touchKind, s32 centerColumn, s32 centerRow, s16 halfWidth, s16 halfHeight) {
    InitWidget(touchKind, centerColumn, centerRow, halfWidth, halfHeight);
    mMoveState = 0;
}

void MovingWidget::UpdateItem() {
    if (mMoveState != 0) {
        if (mMoveState == 2) {
            mFixedPos.ApproachTarget(&mTargetFixedPos, 0x400, mSpeedPerCall, 0x800);
        } else {
            ApproachTargetPairByDistance(&mFixedPos, &mTargetFixedPos, mSpeedPerCall);
        }
        mPosX = mFixedPos.mX >> 12;
        mPosY = mFixedPos.mY >> 12;
        if (mPosX == (s16) (mTargetFixedPos.mX >> 12) && mPosY == (s16) (mTargetFixedPos.mY >> 12)) {
            mMoveState = 0;
        }
    }
    Widget::UpdateItem();
}

BOOL MovingWidget::TryTakePressUnlessMoving(s32 slotIndex) {
    if (mMoveState != 0) {
        return FALSE;
    }
    return TryTakePress(slotIndex);
}

void MovingWidget::StartLinearMove(PlaneVector *targetPos, s32 speed) {
    if (mPosX == targetPos->mX >> 12 && mPosY == targetPos->mY >> 12) {
        return;
    }
    mFixedPos.mX = mPosX << 12;
    mFixedPos.mY = mPosY << 12;
    mTargetFixedPos.mX = targetPos->mX;
    mTargetFixedPos.mY = targetPos->mY;
    mSpeedPerCall = speed;
    mMoveState = 1;
}

void MovingWidget::StartEasedMove(PlaneVector *targetPos, s32 speed) {
    if (mMoveState == 2 && targetPos->IsEqualTo(&mTargetFixedPos.mX) != 0) {
        return;
    }
    if (mPosX == targetPos->mX >> 12 && mPosY == targetPos->mY >> 12) {
        return;
    }
    mFixedPos.mX = mPosX << 12;
    mFixedPos.mY = mPosY << 12;
    mTargetFixedPos.mX = targetPos->mX;
    mTargetFixedPos.mY = targetPos->mY;
    mSpeedPerCall = speed;
    mMoveState = 2;
}

BackButton::BackButton() {}

BackButton::~BackButton() {}

void BackButton::InitBackButton(s16 shownColumn, s16 shownRow, s32 isParentOrChooser, u8 isShownAtOnce) {
    if (isParentOrChooser != 0) {
        mImageIndex = 0x46;
    } else {
        mImageIndex = 0x9d;
    }
    mShownFixedPos.mX = shownColumn << 12;
    mShownFixedPos.mY = shownRow << 12;
    mIsShown = isShownAtOnce;
    if (isShownAtOnce == 0) {
        shownRow = (s16) (shownRow + 0x30);
    }
    InitMovingWidget(1, shownColumn, shownRow, 0x10, 0x10);
    s16 startColumn = mPosX;
    s16 startRow = mPosY;
    mStartFixedPos.mX = startColumn << 12;
    mStartFixedPos.mY = startRow << 12;
}

void BackButton::UpdateItem() {
    if (gLastSetObjectFade->IsFadeClear() != 0) {
        if (mIsShown != 0) {
            StartSlideToShownOrStart(1);
        } else {
            StartSlideToShownOrStart(0);
        }
    }
    MovingWidget::UpdateItem();
}

void BackButton::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[mImageIndex + mIsAlternateImage], mPosX, mPosY);
}

BOOL BackButton::TryTakeBackPress(s32 slotIndex) {
    BOOL isTaken;
    if (gLastSetObjectFade->IsFadeClear() == 0) {
        return FALSE;
    }
    isTaken = TryTakePressUnlessMoving(slotIndex);
    if (isTaken != 0) {
        ShowAlternateImageOrFlip();
        mIsEnabled = 0;
        StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
    }
    return isTaken;
}

void BackButton::StartSlideToShownOrStart(s32 useShownPos) {
    if (useShownPos != 0) {
        PlaneVector shownPos;
        shownPos.mX = mShownFixedPos.mX;
        shownPos.mY = mShownFixedPos.mY;
        StartLinearMove(&shownPos, 0x4000);
    } else {
        PlaneVector startPos;
        startPos.mX = mStartFixedPos.mX;
        startPos.mY = mStartFixedPos.mY;
        StartLinearMove(&startPos, 0x4000);
    }
}

CornerBadge::CornerBadge() {}

CornerBadge::~CornerBadge() {}

void CornerBadge::InitCornerBadge(s16 shownColumn, s16 shownRow, u8 isDrawn, u8 isShownAtOnce) {
    mImageIndex = 150;
    mShownFixedPos.mX = shownColumn << 12;
    mShownFixedPos.mY = shownRow << 12;
    mIsShown = isShownAtOnce;
    if (isShownAtOnce == 0) {
        shownRow = (s16) (shownRow - 0x30);
    }
    mIsDrawn = isDrawn;
    InitMovingWidget(0, shownColumn, shownRow, 8, 0x38);
}

void CornerBadge::UpdateItem() {
    if (gLastSetObjectFade->IsFadeClear() != 0 && mIsShown != 0) {
        StartSlideToShownPos();
    }
    MovingWidget::UpdateItem();
}

void CornerBadge::DrawItem() {
    if (mIsDrawn == 0) {
        return;
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[mImageIndex + mIsAlternateImage], mPosX, mPosY);
}

void CornerBadge::StartSlideToShownPos() {
    PlaneVector shownPos;
    shownPos.mX = mShownFixedPos.mX;
    shownPos.mY = mShownFixedPos.mY;
    StartLinearMove(&shownPos, 0x4000);
}

PlayerNameplate::PlayerNameplate() {}

PlayerNameplate::~PlayerNameplate() {}

void PlayerNameplate::InitPlayerNameplate(s32 playerIndex, s32 column, s32 row, s32 oamListKind) {
    InitMovingWidget(0, column, row, 0x58, 0x10);
    mNameImageIndex = playerIndex;
    mPlayerIndex = playerIndex;
    mOamListKind = oamListKind;
    mIsBlinking = 0;
    mCycle = 0;
    ParticipantInfo *slotRecord = &gParticipantInfos[playerIndex];
    if (slotRecord->mIsFilled == 0) {
        slotRecord = NULL;
    }
    slotRecord->RenderTextToObjVram(2, playerIndex, 0, 0);
}

void PlayerNameplate::DrawItem() {
    s32 upperField;
    if (mIsBlinking != 0) {
        mCycle++;
        if (mCycle >= 60) {
            mCycle = 0;
        }
        if (mCycle >= 36) {
            upperField = 5;
        } else {
            upperField = 6;
        }
    } else {
        upperField = -1;
    }
    CopyableS16Point drawPosition;
    drawPosition.x = mPosX;
    drawPosition.y = mPosY;
    if (mOamListKind != 1) {
        AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[mPlayerIndex + 0xd3], drawPosition.x, drawPosition.y, -1,
                                       -1, 0x1000, 0x1000, 0, -1);
        AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[mNameImageIndex], drawPosition.x, drawPosition.y,
                                       upperField, -1, 0x1000, 0x1000, 0, -1);
    }
    if (mOamListKind != 0) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[mPlayerIndex + 0xd3], drawPosition.x, drawPosition.y);
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[mNameImageIndex], drawPosition.x, drawPosition.y, upperField,
                                    -1);
    }
}

void PlayerNameplate::StartBlinkIfOwnPlayer() {
    if (mPlayerIndex == gOwnParticipantIndex) {
        mIsBlinking = 1;
        mCycle = 0;
    }
}

SlidingPlayerNameplate::SlidingPlayerNameplate() {}

SlidingPlayerNameplate::~SlidingPlayerNameplate() {}

void SlidingPlayerNameplate::InitSlidingPlayerNameplate(s32 playerIndex) {
    InitPlayerNameplate(playerIndex, 0x180, 0x60, 1);
}

void SlidingPlayerNameplate::StartSlideIn() {
    if (mPlayerIndex != gOwnParticipantIndex) {
        mPosX = 0x168;
        mPosY = gSlideRowByPlayerCountAndPlayer[gPresentParticipantCount - 1][mPlayerIndex];
    }
    s32 fixedRow = gSlideRowByPlayerCountAndPlayer[gPresentParticipantCount - 1][mPlayerIndex] << 12;
    PlaneVector a(0x80000, fixedRow);
    {
        PlaneVector targetPos(0x80000, fixedRow);
        StartEasedMove(&targetPos, 0x20000);
    }
    ParticipantInfo *slotRecord = &gParticipantInfos[mPlayerIndex];
    if (slotRecord->mIsFilled == 0) {
        slotRecord = NULL;
    }
    slotRecord->RenderTextToObjVram(1, mPlayerIndex, 0, 0);
}

PlayerRow::PlayerRow() {}

PlayerRow::~PlayerRow() {}

void PlayerRow::InitPlayerRow(s32 playerIndex, s32 oamListKind, s32 isRankAndCountShown) {
    u8 orderIndex;
    s32 lastIndex;
    s32 row;
    for (orderIndex = 0; playerIndex != gPlayerByOrder[orderIndex]; orderIndex++) {
    }
    lastIndex = gPresentParticipantCount - 1;
    row = (u8) (orderIndex * gRowSpacingByPlayerCount[lastIndex] + gFirstRowByPlayerCount[lastIndex]);
    if (isRankAndCountShown != 0) {
        InitPlayerNameplate(playerIndex, (s16) (orderIndex * 12 + 120), row, oamListKind);
    } else {
        InitPlayerNameplate(playerIndex, 0x80, row, oamListKind);
    }
    StartBlinkIfOwnPlayer();
    mCount = gPlayerCounts[gPlayerByOrder[orderIndex]];
    mRank = gPlayerRanks[(u8) playerIndex];
    lastIndex = gPresentParticipantCount - 1;
    if (mRank >= lastIndex) {
        mRank = lastIndex;
    }
    mIsRankAndCountShown = isRankAndCountShown;
}

void PlayerRow::DrawItem() {
    if (mIsRankAndCountShown != 0) {
        AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[mRank + 0x35], mPosX - 88, mPosY + 8, -1, -1, 0x1000,
                                       0x1000, 0, -1);
        s32 remainingCount = mCount;
        BOOL isHundredsDrawn = FALSE;
        if (remainingCount >= 100) {
            AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[remainingCount / 100 + 4], mPosX + 60, mPosY + 4, -1,
                                           -1, 0x1000, 0x1000, 0, -1);
            remainingCount = remainingCount % 100;
            isHundredsDrawn = TRUE;
        }
        if (isHundredsDrawn != 0 || remainingCount >= 10) {
            AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[remainingCount / 10 + 4], mPosX + 68, mPosY + 4, -1,
                                           -1, 0x1000, 0x1000, 0, -1);
        }
        AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[remainingCount % 10 + 4], mPosX + 76, mPosY + 4, -1, -1,
                                       0x1000, 0x1000, 0, -1);
    }
    PlayerNameplate::DrawItem();
}
