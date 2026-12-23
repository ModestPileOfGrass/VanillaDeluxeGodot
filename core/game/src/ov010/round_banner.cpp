#include "autoload_3/slot_and_material_texture_state.h"
#include "itcm/irq_wake.h"
#include "main/screen_transition.h"
#include "main/file_slot_loading.h"
#include "main/main_oam_entries.h"
#include "main/sound_requests.h"
#include "main/slot_players.h"
#include "ov000/course_scene.h"
#include "types.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/slot_zoom.h"
#include "ov010/round_banner.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/slot_player_value_tables.h"
#include "ov010/slot_player.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/file_slot.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "main/line_rider.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov054/slide_in_oam_source_entries.h"
#include "main/display_and_geometry_init.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "ov000/world_object.h"
#include "ov052/slot_value_digit_oam_entries.h"
#include "timing.h"
#include "sequence_archive_slot_control.h"
#include "main/sound_ids.h"

// mState: which banner handler set is running (the handler tables below are indexed by it).
#define ROUND_BANNER_STATE_START 0
#define ROUND_BANNER_STATE_SLIDE_IN 1
#define ROUND_BANNER_STATE_DROP_IN 2
#define ROUND_BANNER_STATE_SCALE_OR_END 3
#define ROUND_BANNER_STATE_SCALE_IN_THEN_COMPARE 4
#define ROUND_BANNER_STATE_HOLD_THEN_SLIDE 5
#define ROUND_BANNER_STATE_HOLD_THEN_DROP 6

// mStep of AdvanceStart.
#define ROUND_BANNER_START_STEP_FADE_THEN_DELAY 0
#define ROUND_BANNER_START_STEP_LOCAL_DELAY 1
#define ROUND_BANNER_START_STEP_LINK_HANDSHAKE 2
#define ROUND_BANNER_START_STEP_START_MUSIC 3
#define ROUND_BANNER_START_STEP_UNBLOCK_EXECUTE 4
#define ROUND_BANNER_START_STEP_SCROLL_THEN_END 6
#define ROUND_BANNER_START_DELAY_FRAMES 10

// mStep of AdvanceSlideInAndOut.
#define ROUND_BANNER_SLIDE_STEP_SLIDE_IN 0
#define ROUND_BANNER_SLIDE_STEP_HOLD 1
#define ROUND_BANNER_SLIDE_STEP_PULSE 2
#define ROUND_BANNER_SLIDE_STEP_WAIT_FLAG 3
#define ROUND_BANNER_SLIDE_STEP_SLIDE_OUT 4
#define ROUND_BANNER_SLIDE_STEP_WAIT_END 5
#define ROUND_BANNER_SLIDE_HOLD_FRAMES 20

// mStep of AdvanceDropInAndOut.
#define ROUND_BANNER_DROP_STEP_DELAY 0
#define ROUND_BANNER_DROP_STEP_FALL 1
#define ROUND_BANNER_DROP_STEP_SQUASH 2
#define ROUND_BANNER_DROP_STEP_SPRING 3
#define ROUND_BANNER_DROP_STEP_WAIT_FLAG 6
#define ROUND_BANNER_DROP_STEP_FALL_OUT 7
#define ROUND_BANNER_DROP_STEP_WAIT_END 8
#define ROUND_BANNER_DROP_DELAY_FRAMES 20

// mStep of AdvanceScaleInThenCompare.
#define ROUND_BANNER_COMPARE_STEP_SCALE_IN 0
#define ROUND_BANNER_COMPARE_STEP_HOLD 1
#define ROUND_BANNER_COMPARE_STEP_WAIT_END 2

extern u32 gDropInFileIdByVariant[2];

extern u8 *gRoundBannerDrawArgumentsByVariant[2];

extern u32 gSlideInFileIdByVariant[2];

extern OamSourceEntry *gSlideInOamSourceEntryByVariant[2];

extern u32 gLinkSlideInFileIdByVariant[2];

extern OamSourceEntry *gLinkSlideInOamSourceEntryByVariant[2];

u8 gRoundBannerDrawArgumentsByVariant0[12] = {14, 14, 14, 14, 15, 15, 15, 15, 1, 1, 0, 0};
s32 gPulseScales[11] = {4096, 4352, 4608, 4864, 4915, 4915, 4864, 4608, 4352, 4096, 0};
OamSourceEntry *gDropInOamSourceEntryByVariant[2] = {gDropInOamSourceEntries, gDropInOamSourceEntries};

static inline BOOL IsLinkSessionActive(void) {
    return gLinkSessionKind != 0;
}

inline RoundBannerFn RoundBanner::InitScaleInOnCreate() {
    return &RoundBanner::InitScaleIn;
}

Process *CreateRoundBanner(void) {
    return new RoundBanner();
}

s32 RoundBanner::TryInitOnCreate() {
    u32 argument = mCreationParam;
    mState = argument & 0xf;
    mVariant = (argument >> 4) & 1;
    mInitialState = mState;
    if (mVariant != 0) {
        mDrawArgument = 3;
    } else {
        mDrawArgument = 1;
    }
    mGroupMask = 0x80;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    if (argument == 0) {
        if (IsLinkSessionActive() == 0) {
            gIsSeqResumeAllowed = 0;
        }
    }
    static RoundBannerFn handlers[7] = {&RoundBanner::InitStart,         InitSlideInOnCreate(),
                                        &RoundBanner::InitDropIn,        InitScaleInOnCreate(),
                                        &RoundBanner::InitRecordAndY,    &RoundBanner::InitSlideInWithHold,
                                        &RoundBanner::InitDropInWithHold};
    (this->*handlers[mState])();
    return 1;
}

s32 RoundBanner::Release() {
    if (IsLinkSessionActive() != 0) {
        HideAllWinMarks();
    }
    return 1;
}

void RoundBanner::NotifyEndRequested() {}

s32 RoundBanner::DrawObject() {
    static RoundBannerFn handlers[7] = {&RoundBanner::NopDraw,         &RoundBanner::DrawAtPosition,
                                        &RoundBanner::DrawWithStretch, &RoundBanner::DrawAtScreenCenter,
                                        &RoundBanner::DrawAtCenterX,   &RoundBanner::DrawAtPosition,
                                        &RoundBanner::DrawWithStretch};
    (this->*handlers[mState])();
    return 1;
}

s32 RoundBanner::AdvanceOnExecute() {
    static RoundBannerFn handlers[7] = {&RoundBanner::AdvanceStart,
                                        &RoundBanner::AdvanceSlideInAndOut,
                                        &RoundBanner::AdvanceDropInAndOut,
                                        &RoundBanner::AdvanceScaleOrRequestEnd,
                                        &RoundBanner::AdvanceScaleInThenCompare,
                                        &RoundBanner::AdvanceHoldThenSlide,
                                        &RoundBanner::AdvanceHoldThenDrop};
    (this->*handlers[mState])();
    return 1;
}

void RoundBanner::InitStart() {
    mStep = ROUND_BANNER_START_STEP_FADE_THEN_DELAY;
    mScaleTableIndex = 0;
    mUnk_138 = 3;
    mTimer = FRAMES_PER_SECOND / 2;
    mScale.x = 0;
    mScale.y = 0;
    mScale.z = 0;
}

void RoundBanner::NopDraw() {}

void RoundBanner::AdvanceStart() {
    if (mStep == ROUND_BANNER_START_STEP_FADE_THEN_DELAY) {
        if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() == 0) {
            return;
        }
        mTimer = mTimer - 1;
        if (mTimer != 0) {
            return;
        }
        if (IsLinkSessionActive() == 0) {
            mStep = ROUND_BANNER_START_STEP_LOCAL_DELAY;
            mTimer = ROUND_BANNER_START_DELAY_FRAMES;
        } else {
            mStep = ROUND_BANNER_START_STEP_LINK_HANDSHAKE;
        }
        return;
    }
    if (mStep == ROUND_BANNER_START_STEP_LOCAL_DELAY) {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            mStep = ROUND_BANNER_START_STEP_START_MUSIC;
        }
        return;
    }
    if (mStep == ROUND_BANNER_START_STEP_LINK_HANDSHAKE) {
        if (gTileMapView->TryCompleteHandshake() != 0) {
            mStep = ROUND_BANNER_START_STEP_START_MUSIC;
        }
        return;
    }
    if (mStep == ROUND_BANNER_START_STEP_START_MUSIC) {
        if (IsLinkSessionActive() == 0) {
            gIsSeqResumeAllowed = 1;
            StartSeqRememberingId(GetSlotSeqId(gCurrentSlot));
            SlotPlayer *player = GetObjectBySlot(gCurrentSlot);
            if (GetInvincibleTimer(gCurrentSlot) > 60) {
                player->RequestSoundForCurrentSlot(2);
            } else if (GetColorTimer(gCurrentSlot) != 0) {
                player->RequestSoundForCurrentSlot(3);
            }
        }
        mStep = ROUND_BANNER_START_STEP_UNBLOCK_EXECUTE;
        return;
    }
    if (mStep == ROUND_BANNER_START_STEP_UNBLOCK_EXECUTE) {
        if ((gCourseSceneFlags & COURSE_SCENE_FLAG_EXECUTE_UNBLOCKED) != 0 || IsLinkSessionActive() != 0) {
            gExecuteBlockedMask = 0;
        } else {
            gExecuteBlockedMask &= ~2;
            gCourseSceneFlags |= COURSE_SCENE_FLAG_UNBLOCK_PENDING;
        }
        gTimeRemainingGateFlags &= ~1;
        mStep = ROUND_BANNER_START_STEP_SCROLL_THEN_END;
        mTimer = 1;
        return;
    }
    if (mStep != ROUND_BANNER_START_STEP_SCROLL_THEN_END) {
        return;
    }
    gTileMapView->StartScrollCatchUp(gCurrentSlot);
    mTimer = mTimer - 1;
    if (mTimer != 0) {
        return;
    }
    gCourseGateFlags &= ~COURSE_START_BANNER_ACTIVE;
    this->RequestEnd();
}

static inline BOOL IsEndBitClear(void) {
    return (gScreenTransitionHolder.mScreenTransition.mLevelFlags[gCurrentSlot] &
            SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY) == 0;
}

static inline BOOL IsLinkSessionForSlideIn(void) {
    return gLinkSessionKind != 0;
}

void RoundBanner::InitSlideIn() {
    mPos.x = 0x180000;
    mStep = ROUND_BANNER_SLIDE_STEP_SLIDE_IN;
    mScaleTableIndex = 0;
    if (IsLinkSessionForSlideIn() != 0) {
        mOamSourceEntry = gLinkSlideInOamSourceEntryByVariant[mVariant];
        UploadSlotFileToMainObjVram(gLinkSlideInFileIdByVariant[mVariant], 0);
    } else {
        mOamSourceEntry = gSlideInOamSourceEntryByVariant[mVariant];
        UploadSlotFileToMainObjVram(gSlideInFileIdByVariant[mVariant], 0);
    }
}

OamSourceEntry *gSlideInOamSourceEntryByVariant[2] = {gSlideInOamSourceEntries, gSlideInOamSourceEntries};

void RoundBanner::DrawAtPosition() {
    AddMainOamEntriesWithScale(mOamSourceEntry, mPos.x >> 12, mPos.y, 0, mDrawArgument, 0, (PlaneVector *) &mScale, 0,
                               NULL, 0);
    DrawSlotValues();
}

void RoundBanner::AdvanceSlideInAndOut() {
    if (mStep == ROUND_BANNER_SLIDE_STEP_SLIDE_IN) {
        mPos.x = mPos.x - 0xc000;
        if (mPos.x > 0x80000) {
            return;
        }
        mPos.x = 0x80000;
        mTimer = ROUND_BANNER_SLIDE_HOLD_FRAMES;
        mStep = ROUND_BANNER_SLIDE_STEP_HOLD;
        return;
    }
    if (mStep == ROUND_BANNER_SLIDE_STEP_HOLD) {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            mStep = ROUND_BANNER_SLIDE_STEP_PULSE;
        }
        return;
    }
    if (mStep == ROUND_BANNER_SLIDE_STEP_PULSE) {
        if (AdvanceScaleTable(gPulseScales, gRoundBannerDrawArgumentsByVariant[mVariant]) == 0) {
            return;
        }
        if (mVariant != 0) {
            mDrawArgument = 3;
        } else {
            mDrawArgument = 1;
        }
        if (mInitialState == ROUND_BANNER_STATE_SCALE_IN_THEN_COMPARE) {
            mValuesVisible = 1;
            mStep = ROUND_BANNER_SLIDE_STEP_WAIT_END;
        } else {
            mStep = ROUND_BANNER_SLIDE_STEP_WAIT_FLAG;
        }
        return;
    }
    if (mStep == ROUND_BANNER_SLIDE_STEP_WAIT_FLAG) {
        if ((gCourseEndFlags & 0x4000) != 0) {
            mStep = ROUND_BANNER_SLIDE_STEP_SLIDE_OUT;
        }
        return;
    }
    if (mStep == ROUND_BANNER_SLIDE_STEP_SLIDE_OUT) {
        mPos.x = mPos.x - 0xc000;
        if (mPos.x <= -0x80000) {
            mStep = mStep + 1;
        }
        return;
    }
    if (mStep != ROUND_BANNER_SLIDE_STEP_WAIT_END) {
        return;
    }
    if (IsEndBitClear() != 0) {
        return;
    }
    this->RequestEnd();
}

void RoundBanner::InitDropIn() {
    mTargetPosY = (mPos.y + 16) << 12;
    mPos.x = 0x80000;
    mPos.y = -0x14000;
    mMoveSpeed = 0;
    mStep = ROUND_BANNER_DROP_STEP_DELAY;
    mScaleTableIndex = 0;
    mTimer = ROUND_BANNER_DROP_DELAY_FRAMES;
    mOamSourceEntry = gDropInOamSourceEntryByVariant[mVariant];
    UploadSlotFileToMainObjVram(gDropInFileIdByVariant[mVariant], 0);
}

void RoundBanner::DrawWithStretch() {
    RotationCenter rotationCenter;
    s32 fixedX = mPos.x;
    s32 fixedY = mPos.y;
    rotationCenter.mCenterX = 0;
    rotationCenter.mCenterY = 16;
    mScale.x = ((0x1000 - mScale.y) >> 2) + 0x1000;
    AddMainOamEntriesWithScale(mOamSourceEntry, fixedX >> 12, fixedY >> 12, 0, mDrawArgument, 0,
                               (PlaneVector *) &mScale, 0, &rotationCenter, 0);
    DrawSlotValues();
}

OamSourceEntry *gLinkSlideInOamSourceEntryByVariant[2] = {gLinkRoundBannerEntries, gLinkRoundBannerEntries};

void RoundBanner::AdvanceDropInAndOut() {
    if (mStep == ROUND_BANNER_DROP_STEP_DELAY) {
        mTimer = mTimer - 1;
        if (mTimer != 0) {
            return;
        }
        mStep = ROUND_BANNER_DROP_STEP_FALL;
        ResumeAndStartSeqAtNormalTempo(8);
        return;
    }
    if (mStep == ROUND_BANNER_DROP_STEP_FALL) {
        mMoveSpeed = mMoveSpeed + 0x900;
        if (mMoveSpeed > 0x10000) {
            mMoveSpeed = 0x10000;
        }
        mPos.y = mPos.y + mMoveSpeed;
        if (mPos.y < mTargetPosY) {
            return;
        }
        mPos.y = mTargetPosY;
        mTimer = 20;
        mStep = ROUND_BANNER_DROP_STEP_SQUASH;
        return;
    }
    if (mStep == ROUND_BANNER_DROP_STEP_SQUASH) {
        if (ApproachTargetValueByFraction(&mScale.y, 0x800, 0x400, 0x800, 0x40) != 0) {
            return;
        }
        mScaleSpring.Reset(0x400, 0x180, 0x8000, 0x7fffffff);
        mStep = ROUND_BANNER_DROP_STEP_SPRING;
        return;
    }
    if (mStep == ROUND_BANNER_DROP_STEP_SPRING) {
        mScale.y = mScaleSpring.AdvanceSpringToTarget(0x10000, 0) >> 4;
        if (mScaleSpring.mReached == 0) {
            return;
        }
        if (mInitialState == ROUND_BANNER_STATE_SCALE_IN_THEN_COMPARE) {
            mValuesVisible = 1;
            mStep = ROUND_BANNER_DROP_STEP_WAIT_END;
        } else {
            mStep = ROUND_BANNER_DROP_STEP_WAIT_FLAG;
        }
        return;
    }
    if (mStep == ROUND_BANNER_DROP_STEP_WAIT_FLAG) {
        if ((gCourseEndFlags & 0x4000) != 0) {
            mMoveSpeed = 0;
            mStep = ROUND_BANNER_DROP_STEP_FALL_OUT;
        }
        return;
    }
    if (mStep == ROUND_BANNER_DROP_STEP_FALL_OUT) {
        mMoveSpeed = mMoveSpeed + 0x900;
        if (mMoveSpeed > 0x10000) {
            mMoveSpeed = 0x10000;
        }
        mPos.y = mPos.y + mMoveSpeed;
        if (mPos.y >= 0x100000) {
            mStep = mStep + 1;
        }
        return;
    }
    if (mStep != ROUND_BANNER_DROP_STEP_WAIT_END) {
        return;
    }
    if (IsEndBitClear() != 0) {
        return;
    }
    this->RequestEnd();
}

void RoundBanner::InitScaleIn() {
    mScaleTableIndex = 0;
    s32 scale = gOvershootScales[mScaleTableIndex];
    mScale.x = scale;
    mScale.y = scale;
    mScale.z = scale;
    UploadSlotFileToMainObjVram(FILE_OBJ_A_TEXT_TIMEUP_NCG_BIN, 0);
}

ProcessKindRecord gRoundBannerRecord = {{CreateRoundBanner, 0x12, 0x19}, 0};

inline RoundBannerFn RoundBanner::InitSlideInOnCreate() {
    return &RoundBanner::InitSlideIn;
}

void RoundBanner::DrawAtScreenCenter() {
    AddMainOamEntriesWithScale(gTimeUpTextEntries, 0x80, 0x60, 0, 0, 0, (PlaneVector *) &mScale, 0, NULL, 0);
}

void RoundBanner::AdvanceScaleOrRequestEnd() {
    if (IsEndBitClear() != 0) {
        AdvanceScaleTable(gOvershootScales, NULL);
    } else {
        this->RequestEnd();
    }
}

u8 gRoundBannerDrawArgumentsByVariant1[12] = {14, 14, 14, 14, 15, 15, 15, 15, 3, 3, 0, 0};

void RoundBanner::InitRecordAndY() {
    mOamSourceEntry = gTimeUpTextEntries;
    mTargetPosY = 0x5c;
    mValuesVisible = 0;
    UploadSlotFileToMainObjVram(FILE_OBJ_A_TEXT_TIMEUP_NCG_BIN, 0);
}

s32 gOvershootScales[11] = {2048, 2432, 2816, 3200, 3584, 3968, 4352, 4736, 4352, 4096, 0};

void RoundBanner::DrawAtCenterX() {
    AddMainOamEntriesWithScale(mOamSourceEntry, 0x80, mTargetPosY, 0, 0, 0, (PlaneVector *) &mScale, 0, NULL, 0);
    DrawSlotValues();
}

u32 gSlideInFileIdByVariant[2] = {0x692, 0x68e};

void RoundBanner::AdvanceScaleInThenCompare() {
    if (mStep == ROUND_BANNER_COMPARE_STEP_SCALE_IN) {
        if (AdvanceScaleTable(gOvershootScales, NULL) != 0) {
            mStep = ROUND_BANNER_COMPARE_STEP_HOLD;
            mTimer = FRAMES_PER_SECOND;
        }
        return;
    }
    if (mStep == ROUND_BANNER_COMPARE_STEP_HOLD) {
        mTimer = mTimer - 1;
        if (mTimer != 0) {
            return;
        }
        mStep = ROUND_BANNER_COMPARE_STEP_WAIT_END;
        s32 slot = gCurrentSlot;
        s32 otherSlot = slot ^ 1;
        if (GetLifeRemovalCount(slot) == GetLifeRemovalCount(otherSlot)) {
            mScaleTableIndex = 0;
            s32 firstScale = gOvershootScales[mScaleTableIndex];
            mScale.x = firstScale;
            mScale.y = firstScale;
            mScale.z = firstScale;
            mTargetPosY = 0x44;
            StartSeqUnlessCurrent(BGM_VS_LOSE_FANFARE, 0);
        } else if ((s32) GetLifeRemovalCount(slot) < (s32) GetLifeRemovalCount(otherSlot)) {
            mState = ROUND_BANNER_STATE_SLIDE_IN;
            InitSlideIn();
            mPos.y = 0x44;
            StartSeqUnlessCurrent(BGM_COURSE_CLEAR, 0);
        } else {
            mState = ROUND_BANNER_STATE_DROP_IN;
            InitDropIn();
            mTargetPosY = 0x44000;
            StartSeqUnlessCurrent(BGM_VS_LOSE_FANFARE, 0);
        }
        SetSeqTempoRatio(0x100);
        return;
    }
    if (mStep != ROUND_BANNER_COMPARE_STEP_WAIT_END) {
        return;
    }
    if (IsEndBitClear() == 0) {
        this->RequestEnd();
        return;
    }
    if (mValuesVisible != 0) {
        return;
    }
    if (AdvanceScaleTable(gOvershootScales, NULL) != 0) {
        mValuesVisible = 1;
    }
}

u32 gLinkSlideInFileIdByVariant[2] = {0xc5080696, 0xc5050691};

void RoundBanner::InitSlideInWithHold() {
    mTimer = FRAMES_PER_SECOND;
    InitSlideIn();
    mPos.y = 0x44;
}

void RoundBanner::InitDropInWithHold() {
    InitDropIn();
    mTargetPosY = 0x44000;
    mTimer = FRAMES_PER_SECOND;
}

void RoundBanner::AdvanceHoldThenSlide() {
    if (mTimer != 0) {
        mTimer = mTimer - 1;
        return;
    }
    mState = ROUND_BANNER_STATE_SLIDE_IN;
    StartSeqUnlessCurrent(BGM_COURSE_CLEAR, 0);
    SetSeqTempoRatio(0x100);
    StartShowingAllWins();
}

void RoundBanner::AdvanceHoldThenDrop() {
    if (mTimer != 0) {
        mTimer = mTimer - 1;
        return;
    }
    mTimer = ROUND_BANNER_DROP_DELAY_FRAMES;
    mState = ROUND_BANNER_STATE_DROP_IN;
    StartSeqUnlessCurrent(BGM_VS_LOSE_FANFARE, 0);
    SetSeqTempoRatio(0x100);
    StartShowingAllWins();
}

BOOL RoundBanner::AdvanceScaleTable(s32 *table, u8 *drawArguments) {
    s32 value = table[mScaleTableIndex];
    if (value != 0) {
        mScale.x = value;
        mScale.y = value;
        mScale.z = value;
        if (drawArguments != NULL) {
            mDrawArgument = drawArguments[mScaleTableIndex];
        }
        mScaleTableIndex = mScaleTableIndex + 1;
        return FALSE;
    }
    return TRUE;
}

u8 *gRoundBannerDrawArgumentsByVariant[2] = {gRoundBannerDrawArgumentsByVariant0, gRoundBannerDrawArgumentsByVariant1};

void RoundBanner::DrawSlotValues() {
    if (mValuesVisible == 0) {
        return;
    }
    s32 firstSlot = 0;
    if (GetSlotCharacter(0) == 1) {
        firstSlot = 1;
    }
    s32 firstValue = GetLifeRemovalCount(firstSlot);
    s32 secondValue = GetLifeRemovalCount(firstSlot ^ 1);
    s32 firstX;
    s32 firstTens = (firstValue / 10) % 10;
    firstX = firstTens != 0 ? 50 : 56;
    AddMainOamEntriesWithScale(gSlotValueBeforeDigitEntries[0], firstX, 0x78, 0, 0, 0, NULL, 0, NULL, 0);
    AddMainOamEntriesWithScale(gSlotValueBeforeDigitEntries[2], firstX + 16, 0x78, 0, 0, 0, NULL, 0, NULL, 0);
    firstX += 29;
    if (firstTens != 0) {
        AddMainOamEntriesWithScale(gDigitOamEntries[firstTens], firstX, 0x78, 0, 0, 0, NULL, 0, NULL, 0);
        firstX += 14;
    }
    AddMainOamEntriesWithScale(gDigitOamEntries[firstValue % 10], firstX, 0x78, 0, 0, 0, NULL, 0, NULL, 0);
    AddMainOamEntriesWithScale(gSlotValueFixedPos0Entries, 0x2c, 0x64, 0, 0, 0, NULL, 0, NULL, 0);
    s32 secondX = firstTens != 0 ? 0x90 : 0x98;
    AddMainOamEntriesWithScale(gSlotValueBeforeDigitEntries[1], secondX, 0x78, 0, 0, 0, NULL, 0, NULL, 0);
    AddMainOamEntriesWithScale(gSlotValueBeforeDigitEntries[2], secondX + 16, 0x78, 0, 0, 0, NULL, 0, NULL, 0);
    secondX += 29;
    s32 secondTens = (secondValue / 10) % 10;
    if (secondTens != 0) {
        AddMainOamEntriesWithScale(gDigitOamEntries[secondTens], secondX, 0x78, 0, 0, 0, NULL, 0, NULL, 0);
        secondX += 14;
    }
    AddMainOamEntriesWithScale(gDigitOamEntries[secondValue % 10], secondX, 0x78, 0, 0, 0, NULL, 0, NULL, 0);
    AddMainOamEntriesWithScale(gSlotValueFixedPos1Entries, 0x90, 0x64, 0, 0, 0, NULL, 0, NULL, 0);
}

u32 gDropInFileIdByVariant[2] = {0xc5060693, 0xc504068f};

u32 ComputeCreateArgument(u32 state, u32 variantFlag, u32 highFlag) {
    return (state & 0xf) | ((variantFlag & 1) << 4) | ((highFlag & 1) << 15);
}
