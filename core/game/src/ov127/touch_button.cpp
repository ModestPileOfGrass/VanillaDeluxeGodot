#include "autoload_2/sine_table.h"
#include "ov127/touch_button.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov127/matrix_entry.h"
#include "main/file_loading.h"
#include "main/connection_callback_queue.h"
#include "registers.h"
#include "ov127/common.h"
#include "ov127/scene.h"
#include "ov127/touch_button_kind_chars.h"
#include "main/end_fade_process.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "autoload_2/vector.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/random_init_from_ticks.h"
#include "main/minigames_text_screen.h"
#include "main/display_and_geometry_init.h"
#include "main/common.h"
#include "uncompress_to_halfwords.h"
#include "fixed_vector_math_3.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "fixed12.h"
#include "ov130/window_fade.h"
#include "ov128/oam_source_entries.h"
#include "ov127/climb_decor_marker_entries.h"
#include "ov127/touch_button_kind_entries.h"
#include "ov127/touch_button_participant_kind_entry_lists.h"
#include "ov127/touch_button_particle_entry_lists.h"
#include "ov127/touch_button_title_button_entries.h"

enum {
    HANDLER_ADVANCE_BETWEEN_POINTS,
    HANDLER_DRAW_FIXED_ENTRY,
};

enum {
    HANDLER_ADVANCE_SLIDE_THEN_ENABLE,
    HANDLER_START_SLIDE_FROM_RIGHT,
    HANDLER_ADVANCE_SLIDE_HORIZONTAL,
};

enum {
    HANDLER_DRAW_ENTRIES_BIG_GROW_THEN_PULSE,
    HANDLER_START_GROW_THEN_PULSE_WITH_BURST3,
    HANDLER_START_GROW_THEN_PULSE_WITH_BURST2,
    HANDLER_START_SHRINK_IN_THEN_ROCK2,
    HANDLER_START_GROW_THEN_PULSE,
    HANDLER_START_GROW_THEN_PULSE_WITH_BURST,
    HANDLER_START_SHRINK_IN_THEN_ROCK,
    HANDLER_START_GROW_AND_SLIDE,
    HANDLER_DRAW_ENTRIES_SHRINK_IN_THEN_ROCK,
    HANDLER_ADVANCE_GROW_THEN_PULSE,
    HANDLER_DRAW_PRESSED_ENTRY,
    HANDLER_START_SLIDE_DOWN_AND_BOB,
    HANDLER_ADVANCE_SLIDE_DOWN_THEN_BOB2,
    HANDLER_ADVANCE_SLIDE_VERTICAL2,
    HANDLER_ADVANCE_SLIDE_VERTICAL,
    HANDLER_ADVANCE_SLIDE_THEN_ENABLE2,
    HANDLER_ADVANCE_SLIDE_DOWN_THEN_BOB,
    HANDLER_ADVANCE_GROW_THEN_PULSE3,
    HANDLER_ADVANCE_FRAMES_THEN_SLIDE_AND_ROCK,
    HANDLER_DRAW_ENTRIES_AND_PLAYER_ENTRIES,
    HANDLER_DRAW_ENTRIES_ROCKING,
    HANDLER_DRAW_UNPRESSED_ENTRY,
    HANDLER_ADVANCE_SHRINK_IN_THEN_ROCK2,
    HANDLER_START_SLIDE_FROM_ABOVE_SCREEN,
    HANDLER_START_SLIDE_FROM_LEFT,
    HANDLER_ADVANCE_SHRINK_IN_THEN_ROCK,
    HANDLER_ADVANCE_PRESSED_PROGRESS,
    HANDLER_DRAW_ENTRIES_GROW_THEN_PULSE22,
    HANDLER_ADVANCE_PROGRESS_CYCLE2,
    HANDLER_DRAW_ENTRIES_SHRINK_IN_THEN_ROCK2,
    HANDLER_DRAW_ENTRIES_GROW_THEN_PULSE2,
    HANDLER_DRAW_ENTRIES_GROW_THEN_PULSE,
    HANDLER_START_SLIDE_FROM_RIGHT_AND_PROGRESS,
    HANDLER_NOP_HANDLER,
    HANDLER_DRAW_ENTRIES_AND_NUMBER,
    HANDLER_DRAW_ENTRIES_BOBBING,
};

enum {
    HANDLER_ADVANCE_GROW_AND_SLIDE_THEN_BURST,
    HANDLER_ADVANCE_PROGRESS_CYCLE,
    HANDLER_START_SLIDE_FROM_BOTTOM,
    HANDLER_DRAW_ENTRIES_AND_PLAYER_MARKER,
    HANDLER_START_SLIDE_FROM_TOP,
    HANDLER_DRAW_ENTRIES_PULSE,
    HANDLER_DRAW_ENTRIES_GROW_AND_SPREAD,
    HANDLER_ADVANCE_GROW_THEN_PULSE2,
};

inline Particle::Particle() {}

u8 gTileSlotInUse[2][3];
s16 gSlideSpeedPerCall = 0x10;
s32 gShownPlayerMask;
TouchButton gButtons[6];
const u8 *gKindChars[47] = {gKindChars0,
                            NULL,
                            NULL,
                            gKind3Chars,
                            gKind4Chars,
                            gKind5Chars,
                            gKind6Chars,
                            gKind7Chars,
                            gKind8Chars,
                            gKind9Chars,
                            gKind10Chars,
                            gKind11Chars,
                            gKind12Chars,
                            gKind13Chars,
                            gKind14Chars,
                            gKind15Chars,
                            gKind16Chars,
                            gKind17Chars,
                            gKind18Chars,
                            gKind19Chars,
                            gKind20Chars,
                            gKind21Chars,
                            gKind22Chars,
                            gKind23Chars,
                            gKind24Chars,
                            gKind25Chars,
                            gKind26Chars,
                            gKind27Chars,
                            gParticipantKindChars,
                            gParticipantKindChars,
                            gParticipantKindChars,
                            gParticipantKindChars,
                            gKindsAfterParticipantChars,
                            gKindsAfterParticipantChars,
                            gKindsAfterParticipantChars,
                            gKindsAfterParticipantChars,
                            gKindsAfterParticipantChars,
                            gKindsAfterParticipantChars,
                            gKindsAfterParticipantChars,
                            gKind39Chars,
                            gKind40Chars,
                            gKind41Chars,
                            gKind42Chars,
                            gKind43Chars,
                            gKind44Chars,
                            gKind45Chars,
                            gPlayerEntriesChars};
s32 gWasKindOneOrTwoPressed;
OamSourceEntry *gKindEntryLists[47] = {
    gButtonEntryLists[0],
    gButtonEntryLists[2],
    gKindEntryList2,
    gKindEntryList3,
    gKindEntryList4,
    gKindEntryList5,
    gKindEntryList6,
    gKindEntryList7,
    gKindEntryList8,
    gKindEntryList9,
    gKindEntryList10,
    gKindEntryList11,
    gKindEntryList12,
    gKindEntryList13,
    gKindEntryList14,
    gKindEntryList15,
    gKindEntryList16,
    gKindEntryList17,
    gKindEntryList18,
    gKindEntryList19,
    gKindEntryList20,
    gKindEntryList21,
    gKindEntryList22,
    gKindEntryList23,
    gKindEntryList24,
    gKindEntryList25,
    gKindEntryList26,
    gKindEntryList27,
    gOwnParticipantEntryLists[0],
    gOwnParticipantEntryLists[1],
    gOwnParticipantEntryLists[2],
    gOwnParticipantEntryLists[3],
    gKindsAfterParticipantEntryLists[0],
    gKindsAfterParticipantEntryLists[1],
    gKindsAfterParticipantEntryLists[2],
    gKindsAfterParticipantEntryLists[3],
    gKindsAfterParticipantEntryLists[4],
    gKindsAfterParticipantEntryLists[5],
    gKindsAfterParticipantEntryLists[6],
    gKindEntryList39,
    gKindEntryList40,
    gKindEntryList41,
    gKindEntryList42,
    gKindEntryList43,
    gKindEntryList44,
    gKindEntryList45,
    gPlayerEntryLists[0],
};
const FirstTileTable gSlotFirstTiles = {{0x380, 0x300, 0x340}};
Particle gParticles[64];
inline ParticleFn Particle::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_BETWEEN_POINTS ? &Particle::AdvanceBetweenPoints
           : &Particle::DrawFixedEntry;
}
inline TouchButtonFn TouchButton::HandlerForGroup1(s32 use) {
    return use == HANDLER_ADVANCE_SLIDE_HORIZONTAL ? &TouchButton::AdvanceSlideHorizontal
           : use == HANDLER_ADVANCE_SLIDE_THEN_ENABLE ? &TouchButton::AdvanceSlideThenEnable
           : &TouchButton::StartSlideFromRight;
}
s32 gIsPressEnabled = 1;
static inline BOOL IsPressedProgressAtEnd(TouchButton *touchButton) {
    if (touchButton->mHandlerFunc == &TouchButton::AdvancePressedProgress) {
        if (touchButton->mProgress == touchButton->mProgressEnd) {
            return TRUE;
        }
    }
    return FALSE;
}
ParticleFn gParticleAdvanceFuncs[2] = {
    &Particle::AdvanceWithDragAndGravity,
    Particle::HandlerFor(HANDLER_ADVANCE_BETWEEN_POINTS),
};
void AddToParticlePool(s32 kind, s16 frames, PlaneVector *position, PlaneVector *velocityOrStartPos,
                       PlaneVector *gravityOrEndPos, void (*arrivalFunc)()) {
    s32 i;
    if (position == NULL) {
        return;
    }
    for (i = 0; i < 64; i++) {
        if (gParticles[i].mTimer == 0) {
            gParticles[i].Start(kind, frames, position, velocityOrStartPos, gravityOrEndPos, arrivalFunc);
            return;
        }
    }
}

void Particle::Start(s32 kind, s16 frames, PlaneVector *position, PlaneVector *velocityOrStartPos,
                     PlaneVector *gravityOrEndPos, void (*arrivalFunc)()) {
    mKind = kind;
    mTimer = frames;
    mTotalFrameCounts = mTimer;
    mPos.mX = position->mX;
    mPos.mY = position->mY;
    if (velocityOrStartPos != NULL) {
        mVelocityOrStartPos.mX = velocityOrStartPos->mX;
        mVelocityOrStartPos.mY = velocityOrStartPos->mY;
    }
    if (gravityOrEndPos != NULL) {
        mGravityOrEndPos.mX = gravityOrEndPos->mX;
        mGravityOrEndPos.mY = gravityOrEndPos->mY;
    }
    mArrivalFunc = arrivalFunc;
}

void Particle::AdvanceByKind() {
    (this->*gParticleAdvanceFuncs[mKind])();
}

void Particle::AdvanceWithDragAndGravity() {
    ApproachTargetValueHalfword(&mTimer, 0, 1);
    mVelocityOrStartPos.MultiplyInPlace(0xff8);
    mVelocityOrStartPos.mX += mGravityOrEndPos.mX;
    mVelocityOrStartPos.mY += mGravityOrEndPos.mY;
    mPos.mX += mVelocityOrStartPos.mX;
    mPos.mY += mVelocityOrStartPos.mY;
}

void Particle::AdvanceBetweenPoints() {
    s32 remainingFraction;
    s32 elapsedFraction;
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) && mArrivalFunc != NULL) {
        mArrivalFunc();
    }
    remainingFraction = FX_Div(mTimer << 12, mTotalFrameCounts << 12);
    elapsedFraction = FX_Div((mTotalFrameCounts - mTimer) << 12, mTotalFrameCounts << 12);
    s32 remainingSquared = MUL_FIXED12_ROUNDED(remainingFraction, remainingFraction);
    s32 heightDifference = mVelocityOrStartPos.mY - mGravityOrEndPos.mY;
    mPos.mX = MUL_FIXED12_ROUNDED(mVelocityOrStartPos.mX, remainingFraction) +
              MUL_FIXED12_ROUNDED(mGravityOrEndPos.mX, elapsedFraction);
    mPos.mY = mGravityOrEndPos.mY + MUL_FIXED12_ROUNDED(remainingSquared, heightDifference);
}

void Particle::DrawByKind() {
    (this->*gParticleDrawFuncs[mKind])();
}

void Particle::DrawEntryByTimer() {
    static OamSourceEntry *entryLists[16] = {
        gParticleEntryLists[0], gParticleEntryLists[0], gParticleEntryLists[0], gParticleEntryLists[0],
        gParticleEntryLists[0], gParticleEntryLists[4], gParticleEntryLists[4], gParticleEntryLists[3],
        gParticleEntryLists[2], gParticleEntryLists[1], gParticleEntryLists[2], gParticleEntryLists[2],
        gParticleEntryLists[3], gParticleEntryLists[4], gParticleEntryLists[4], gParticleEntryLists[0],
    };
    DrawEntryOnScreenWithNullMatrix(entryLists[mTimer & 15], mPos.mX >> 12, mPos.mY >> 12, -1, -1);
}

inline TouchButtonFn TouchButton::HandlerForGroup2(s32 use) {
    return use == HANDLER_DRAW_ENTRIES_BOBBING ? &TouchButton::DrawEntriesBobbing
           : use == HANDLER_DRAW_ENTRIES_AND_NUMBER ? &TouchButton::DrawEntriesAndNumber
           : use == HANDLER_NOP_HANDLER ? &TouchButton::NopHandler
           : use == HANDLER_START_SLIDE_FROM_RIGHT_AND_PROGRESS ? &TouchButton::StartSlideFromRightAndProgress
           : use == HANDLER_DRAW_ENTRIES_GROW_THEN_PULSE ? &TouchButton::DrawEntriesGrowThenPulse
           : use == HANDLER_DRAW_ENTRIES_GROW_THEN_PULSE2 ? &TouchButton::DrawEntriesGrowThenPulse2
           : use == HANDLER_DRAW_ENTRIES_SHRINK_IN_THEN_ROCK2 ? &TouchButton::DrawEntriesShrinkInThenRock2
           : use == HANDLER_ADVANCE_PROGRESS_CYCLE2 ? &TouchButton::AdvanceProgressCycle2
           : use == HANDLER_DRAW_ENTRIES_GROW_THEN_PULSE22 ? &TouchButton::DrawEntriesGrowThenPulse2
           : use == HANDLER_ADVANCE_PRESSED_PROGRESS ? &TouchButton::AdvancePressedProgress
           : use == HANDLER_ADVANCE_SHRINK_IN_THEN_ROCK ? &TouchButton::AdvanceShrinkInThenRock
           : use == HANDLER_START_SLIDE_FROM_LEFT ? &TouchButton::StartSlideFromLeft
           : use == HANDLER_START_SLIDE_FROM_ABOVE_SCREEN ? &TouchButton::StartSlideFromAboveScreen
           : use == HANDLER_ADVANCE_SHRINK_IN_THEN_ROCK2 ? &TouchButton::AdvanceShrinkInThenRock
           : use == HANDLER_DRAW_UNPRESSED_ENTRY ? &TouchButton::DrawUnpressedEntry
           : use == HANDLER_DRAW_ENTRIES_ROCKING ? &TouchButton::DrawEntriesRocking
           : use == HANDLER_DRAW_ENTRIES_AND_PLAYER_ENTRIES ? &TouchButton::DrawEntriesAndPlayerEntries
           : use == HANDLER_ADVANCE_FRAMES_THEN_SLIDE_AND_ROCK ? &TouchButton::AdvanceFramesThenSlideAndRock
           : use == HANDLER_ADVANCE_GROW_THEN_PULSE3 ? &TouchButton::AdvanceGrowThenPulse
           : use == HANDLER_ADVANCE_SLIDE_DOWN_THEN_BOB ? &TouchButton::AdvanceSlideDownThenBob
           : use == HANDLER_ADVANCE_SLIDE_THEN_ENABLE2 ? &TouchButton::AdvanceSlideThenEnable2
           : use == HANDLER_ADVANCE_SLIDE_VERTICAL ? &TouchButton::AdvanceSlideVertical
           : use == HANDLER_ADVANCE_SLIDE_VERTICAL2 ? &TouchButton::AdvanceSlideVertical2
           : use == HANDLER_ADVANCE_SLIDE_DOWN_THEN_BOB2 ? &TouchButton::AdvanceSlideDownThenBob
           : use == HANDLER_START_SLIDE_DOWN_AND_BOB ? &TouchButton::StartSlideDownAndBob
           : use == HANDLER_DRAW_PRESSED_ENTRY ? &TouchButton::DrawPressedEntry
           : use == HANDLER_ADVANCE_GROW_THEN_PULSE ? &TouchButton::AdvanceGrowThenPulse
           : use == HANDLER_DRAW_ENTRIES_SHRINK_IN_THEN_ROCK ? &TouchButton::DrawEntriesShrinkInThenRock
           : use == HANDLER_START_GROW_AND_SLIDE ? &TouchButton::StartGrowAndSlide
           : use == HANDLER_START_SHRINK_IN_THEN_ROCK ? &TouchButton::StartShrinkInThenRock
           : use == HANDLER_START_GROW_THEN_PULSE_WITH_BURST ? &TouchButton::StartGrowThenPulseWithBurst
           : use == HANDLER_START_GROW_THEN_PULSE ? &TouchButton::StartGrowThenPulse
           : use == HANDLER_START_SHRINK_IN_THEN_ROCK2 ? &TouchButton::StartShrinkInThenRock
           : use == HANDLER_START_GROW_THEN_PULSE_WITH_BURST2 ? &TouchButton::StartGrowThenPulseWithBurst
           : use == HANDLER_DRAW_ENTRIES_BIG_GROW_THEN_PULSE ? &TouchButton::DrawEntriesBigGrowThenPulse
           : &TouchButton::StartGrowThenPulseWithBurst;
}
ParticleFn gParticleDrawFuncs[2] = {
    &Particle::DrawEntryByTimer,
    Particle::HandlerFor(HANDLER_DRAW_FIXED_ENTRY),
};
inline TouchButtonFn TouchButton::HandlerForGroup3(s32 use) {
    return use == HANDLER_ADVANCE_GROW_THEN_PULSE2 ? &TouchButton::AdvanceGrowThenPulse
           : use == HANDLER_DRAW_ENTRIES_GROW_AND_SPREAD ? &TouchButton::DrawEntriesGrowAndSpread
           : use == HANDLER_DRAW_ENTRIES_PULSE ? &TouchButton::DrawEntriesPulse
           : use == HANDLER_START_SLIDE_FROM_TOP ? &TouchButton::StartSlideFromTop
           : use == HANDLER_DRAW_ENTRIES_AND_PLAYER_MARKER ? &TouchButton::DrawEntriesAndPlayerMarker
           : use == HANDLER_START_SLIDE_FROM_BOTTOM ? &TouchButton::StartSlideFromBottom
           : use == HANDLER_ADVANCE_GROW_AND_SLIDE_THEN_BURST ? &TouchButton::AdvanceGrowAndSlideThenBurst
           : &TouchButton::AdvanceProgressCycle;
}
void Particle::DrawFixedEntry() {
    s32 column = mPos.mX >> 12;
    s32 row = mPos.mY >> 12;
    DrawEntryOnScreenWithNullMatrix(GetMenuLevel() == 2 ? gMultiEntryLists[2] : gOamSourceEntries[2], column, row, -1,
                                    -1);
}

void AdvanceParticlePool(void) {
    s32 i;
    Particle *particle = gParticles;
    for (i = 0; i < 64; i++) {
        if (particle->mTimer != 0) {
            particle->AdvanceByKind();
        }
        particle++;
    }
}

void DrawParticlePool(void) {
    s32 i;
    Particle *particle = gParticles;
    for (i = 0; i < 64; i++) {
        if (particle->mTimer != 0) {
            particle->DrawByKind();
        }
        particle++;
    }
}

TouchButton::TouchButton() {
    mKind = TOUCH_BUTTON_KIND_REMOVED;
}

void TouchButton::StartSlideFromTop() {
    mPos.mRow = -8;
}

void TouchButton::AdvanceSlideVertical2() {
    ApproachTargetValueHalfword(&mPos.mRow, mFinalPosY, 4);
}

void TouchButton::StartSlideFromBottom() {
    mPos.mRow = 200;
}

void TouchButton::AdvanceSlideVertical() {
    ApproachTargetValueHalfword(&mPos.mRow, mFinalPosY, 4);
}

void TouchButton::StartSlideFromLeft() {
    mPos.mColumn = -64;
}

void TouchButton::AdvanceSlideThenEnable2() {
    if (ApproachTargetValueHalfword(&mPos.mColumn, mFinalPosX, gSlideSpeedPerCall)) {
        mIsEnabled = 1;
    }
}

void TouchButton::StartSlideFromRight() {
    mPos.mColumn = 320;
}

void TouchButton::AdvanceSlideThenEnable() {
    if (ApproachTargetValueHalfword(&mPos.mColumn, mFinalPosX, gSlideSpeedPerCall)) {
        mIsEnabled = 1;
    }
}

void TouchButton::StartGrowThenPulseWithBurst() {
    s32 i;
    mProgress = 0;
    mProgressEnd = ((mEntryCount + 1) * 4 + 30) << 12;
    if (IsKindNumberInOv128Range(gEndFadeProcess->mKindNumber) == 0) {
        return;
    }
    PlaneVector rotatingVelocity;
    rotatingVelocity.mX = 0;
    rotatingVelocity.mY = -0x2000;
    PlaneVector baseVelocity;
    baseVelocity.mX = 0;
    baseVelocity.mY = -0x1800;
    PlaneVector rotatingOffset;
    rotatingOffset.mX = 0;
    rotatingOffset.mY = -0x4000;
    PlaneVector center(mPos.mColumn << 12, mPos.mRow << 12);
    static PlaneVector gravity(0, 0xc0);
    for (i = 0; i < 32; i++) {
        PlaneVector position = center.ComputeSum(&rotatingOffset.mX);
        rotatingVelocity.Rotate(0x800);
        rotatingOffset.Rotate(0x800);
        PlaneVector velocity = baseVelocity.ComputeSum(&rotatingVelocity.mX);
        u32 randomBits = AdvanceRandomState(&gTickSeededRandomState.mStateWord) & 0x7fffffff;
        AddToParticlePool(0, ((s32) ((randomBits >> 19) * 60) >> 12) + 90, &position, &velocity, &gravity, NULL);
    }
}

void TouchButton::AdvanceGrowThenPulse() {
    if (ApproachTargetValue(&mProgress, mProgressEnd, 0x1000)) {
        mProgress = 0x1e000;
    }
}

void TouchButton::DrawEntriesGrowThenPulse2() {
    if (mProgress == 0) {
        return;
    }
    OamSourceEntry *entry = mEntries;
    s32 scale;
    s32 spreadRemaining;
    if (mProgress < 0x1e000) {
        if (mProgress < 0x14000) {
            scale = MUL_FIXED12_ROUNDED(mProgress, 0x100);
            spreadRemaining = MUL_FIXED12_ROUNDED(FX_Div(scale, 0x1400), 0x1400);
        } else {
            scale = 0x1400 - MUL_FIXED12_ROUNDED(mProgress - 0x14000, 0x66);
            s32 growFraction = FX_Div(scale - 0x1000, 0x400);
            spreadRemaining = 0x1000 - growFraction + MUL_FIXED12_ROUNDED(growFraction, 0x1400);
        }
        s32 inverseScale = FX_Inv(scale);
        s32 matrix[4] = {0};
        matrix[0] = inverseScale;
        matrix[3] = inverseScale;
        spreadRemaining = 0x1000 - spreadRemaining;
        do {
            s32 entryOffset = entry->mX;
            if (entryOffset > 256) {
                entryOffset = (s16) (entryOffset - 512);
            }
            entryOffset = entryOffset * spreadRemaining;
            entryOffset = entryOffset * 16;
            s32 spreadShift = entryOffset >> 16;
            DrawMatrixEntryOnScreen(entry, mPos.mColumn - spreadShift, mPos.mRow, mScreen, mPriority, matrix);
        } while ((entry++)->mUnk_06 != 0xffff);
    } else {
        s32 wavePosition = (mProgress - 0x1e000) >> 2;
        s32 entryPosition = 0x1000;
        do {
            s32 distance = wavePosition - entryPosition;
            s32 inversePulse = 0x1000;
            if (distance < 0) {
                distance = -distance;
            }
            if (distance < 0x1000) {
                inversePulse += MUL_FIXED12_ROUNDED(0x1000 - distance, 0x400);
            }
            inversePulse = FX_Inv(inversePulse);
            s32 pulseMatrix[4] = {0};
            pulseMatrix[0] = inversePulse;
            pulseMatrix[3] = inversePulse;
            DrawMatrixEntryOnScreen(entry, mPos.mColumn, mPos.mRow, mScreen, mPriority, pulseMatrix);
            entryPosition += 0x1000;
        } while ((entry++)->mUnk_06 != 0xffff);
    }
}

void TouchButton::DrawEntriesBigGrowThenPulse() {
    if (mProgress == 0) {
        return;
    }
    OamSourceEntry *entry = mEntries;
    s32 scale;
    s32 spreadRemaining;
    if (mProgress < 0x1e000) {
        if (mProgress < 0x14000) {
            scale = MUL_FIXED12_ROUNDED(mProgress, 0x133);
            spreadRemaining = MUL_FIXED12_ROUNDED(FX_Div(scale, 0x1800), 0x1400);
        } else {
            scale = 0x1800 - MUL_FIXED12_ROUNDED(mProgress - 0x14000, 0xcc);
            s32 growFraction = FX_Div(scale - 0x1000, 0x800);
            spreadRemaining = 0x1000 - growFraction + MUL_FIXED12_ROUNDED(growFraction, 0x1400);
        }
        s32 inverseScale = FX_Inv(scale);
        s32 matrix[4] = {0};
        matrix[0] = inverseScale;
        matrix[3] = inverseScale;
        spreadRemaining = 0x1000 - spreadRemaining;
        do {
            s32 entryOffset = entry->mX;
            if (entryOffset > 256) {
                entryOffset = (s16) (entryOffset - 512);
            }
            entryOffset = entryOffset * spreadRemaining;
            entryOffset = entryOffset * 16;
            s32 spreadShift = entryOffset >> 16;
            DrawMatrixEntryOnScreen(entry, mPos.mColumn - spreadShift, mPos.mRow, mScreen, mPriority, matrix);
        } while ((entry++)->mUnk_06 != 0xffff);
    } else {
        s32 wavePosition = (mProgress - 0x1e000) >> 2;
        s32 entryPosition = 0x1000;
        do {
            s32 distance = wavePosition - entryPosition;
            s32 inversePulse = 0x1000;
            if (distance < 0) {
                distance = -distance;
            }
            if (distance < 0x1000) {
                inversePulse += MUL_FIXED12_ROUNDED(0x1000 - distance, 0x800);
            }
            inversePulse = FX_Inv(inversePulse);
            s32 pulseMatrix[4] = {0};
            pulseMatrix[0] = inversePulse;
            pulseMatrix[3] = inversePulse;
            DrawMatrixEntryOnScreen(entry, mPos.mColumn, mPos.mRow, mScreen, mPriority, pulseMatrix);
            entryPosition += 0x1000;
        } while ((entry++)->mUnk_06 != 0xffff);
    }
}

void TouchButton::DrawEntriesGrowThenPulse() {
    if (mProgress == 0) {
        return;
    }
    OamSourceEntry *entry = mEntries;
    s32 scale;
    s32 spreadRemaining;
    if (mProgress < 0x1e000) {
        if (mProgress < 0x14000) {
            scale = MUL_FIXED12_ROUNDED(mProgress, 0x100);
            spreadRemaining = MUL_FIXED12_ROUNDED(FX_Div(scale, 0x1400), 0x1400);
        } else {
            scale = 0x1400 - MUL_FIXED12_ROUNDED(mProgress - 0x14000, 0x66);
            s32 growFraction = FX_Div(scale - 0x1000, 0x400);
            spreadRemaining = 0x1000 - growFraction + MUL_FIXED12_ROUNDED(growFraction, 0x1400);
        }
        s32 inverseScale = FX_Inv(scale);
        s32 matrix[4] = {0};
        matrix[0] = inverseScale;
        matrix[3] = inverseScale;
        spreadRemaining = 0x1000 - spreadRemaining;
        do {
            s32 entryOffset = entry->mX;
            if (entryOffset > 256) {
                entryOffset = (s16) (entryOffset - 512);
            }
            entryOffset = entryOffset * spreadRemaining;
            s32 spreadShift = entryOffset * 16 >> 16;
            DrawMatrixEntryOnScreen(entry, mPos.mColumn - spreadShift, mPos.mRow, mScreen, mPriority, matrix);
        } while ((entry++)->mUnk_06 != 0xffff);
    } else {
        s32 wavePosition = (mProgress - 0x1e000) >> 2;
        s32 entryPosition = 0x1000;
        do {
            s32 distance = wavePosition - entryPosition;
            s32 inversePulse = 0x1000;
            if (distance < 0) {
                distance = -distance;
            }
            if (distance < 0x1000) {
                inversePulse += MUL_FIXED12_ROUNDED(0x1000 - distance, 0x400);
            }
            inversePulse = FX_Inv(inversePulse);
            s32 pulseMatrix[4] = {0};
            pulseMatrix[0] = inversePulse;
            pulseMatrix[3] = inversePulse;
            DrawMatrixEntryOnScreen(entry, mPos.mColumn, mPos.mRow, mScreen, mPriority, pulseMatrix);
            entryPosition += 0x1000;
        } while ((entry++)->mUnk_06 != 0xffff);
    }
}

void TouchButton::StartGrowThenPulse() {
    mProgress = 0;
    mProgressEnd = ((mEntryCount + 1) * 4 + 30) << 12;
}

void TouchButton::DrawEntries() {
    DrawEntriesOnScreen(mEntries, mPos.mColumn, mPos.mRow, mScreen, mPriority);
}

void TouchButton::StartPressed() {
    gIsPressEnabled = 0;
    switch (mKind) {
        case TOUCH_BUTTON_KIND_TITLE_BUTTON:
            StartSound(NCS_SE_SYS_TITLE_BUTTON);
            break;
        case 1:
        case 2:
            StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
            break;
    }
    mProgress = 0;
    mProgressEnd = 0x10000;
    mHandlerFunc = HandlerForGroup2(HANDLER_ADVANCE_PRESSED_PROGRESS);
    mDrawFunc = HandlerForGroup2(HANDLER_DRAW_PRESSED_ENTRY);
}

void TouchButton::AdvancePressedProgress() {
    ApproachTargetValue(&mProgress, mProgressEnd, 0x1000);
}

void TouchButton::DrawUnpressedEntry() {
    DrawEntriesOnScreen(gButtonEntryLists[mKind == TOUCH_BUTTON_KIND_TITLE_BUTTON ? 0 : 2], mPos.mColumn, mPos.mRow,
                        mScreen, mPriority);
}

void TouchButton::DrawPressedEntry() {
    DrawEntriesOnScreen(gButtonEntryLists[mKind == TOUCH_BUTTON_KIND_TITLE_BUTTON ? 1 : 3], mPos.mColumn, mPos.mRow,
                        mScreen, mPriority);
}

BOOL TouchButton::IsPressFinished() {
    return IsPressedProgressAtEnd(this);
}

void TouchButton::StartShrinkInThenRock() {
    mProgress = 0;
    mProgressEnd = 0x27000;
}

void TouchButton::AdvanceShrinkInThenRock() {
    if (ApproachTargetValue(&mProgress, mProgressEnd, 0x1000)) {
        mProgress = 0x18000;
    }
}

void TouchButton::DrawEntriesShrinkInThenRock2() {
    if (mProgress == 0) {
        return;
    }
    OamSourceEntry *entry = mEntries;
    if (mProgress < 0x18000) {
        s32 scale = 0x2000;
        s32 inverseScale;
        if (mProgress >= 0x14000) {
            inverseScale = 0x1000;
        } else {
            scale -= MUL_FIXED12_ROUNDED(mProgress, FX_Div(0x1000, 0x18000));
            inverseScale = FX_Inv(scale);
        }
        s32 scaleMatrix[4] = {0};
        scaleMatrix[0] = inverseScale;
        scaleMatrix[3] = inverseScale;
        do {
            DrawMatrixEntryOnScreen(entry, mPos.mColumn, mPos.mRow, mScreen, mPriority, scaleMatrix);
        } while ((entry++)->mUnk_06 != 0xffff);
    } else {
        u16 angle = mProgress - 0x18000;
        do {
            s32 rockMatrix[4];
            s32 tableValue = MUL_FIXED12_ROUNDED(FX_SinIdx(angle), 0x800);
            s32 tableIndex = ((u16) tableValue >> 4) * 2;
            s32 rockCosine = MUL_FIXED12_ROUNDED(FX_SinCosTable_[tableIndex + 1], 0x1000);
            tableValue = MUL_FIXED12_ROUNDED(FX_SinCosTable_[tableIndex], 0x1000);
            rockMatrix[0] = rockCosine;
            rockMatrix[3] = rockCosine;
            rockMatrix[1] = tableValue;
            rockMatrix[2] = -tableValue;
            DrawMatrixEntryOnScreen(entry, mPos.mColumn, mPos.mRow, mScreen, mPriority, rockMatrix);
            angle += 0x4000;
        } while ((entry++)->mUnk_06 != 0xffff);
    }
}

void TouchButton::DrawEntriesShrinkInThenRock() {
    if (mProgress == 0) {
        return;
    }
    OamSourceEntry *entry = mEntries;
    if (mProgress < 0x18000) {
        s32 scale = 0x2000;
        s32 inverseScale;
        if (mProgress >= 0x14000) {
            inverseScale = 0x1000;
        } else {
            scale -= MUL_FIXED12_ROUNDED(mProgress, FX_Div(0x1000, 0x18000));
            inverseScale = FX_Inv(scale);
        }
        s32 scaleMatrix[4] = {0};
        scaleMatrix[0] = inverseScale;
        scaleMatrix[3] = inverseScale;
        do {
            DrawMatrixEntryOnScreen(entry, mPos.mColumn, mPos.mRow, mScreen, mPriority, scaleMatrix);
        } while ((entry++)->mUnk_06 != 0xffff);
    } else {
        u16 angle = mProgress - 0x18000;
        do {
            s32 rockMatrix[4];
            s32 tableValue = MUL_FIXED12_ROUNDED(FX_SinIdx(angle), 0x800);
            s32 tableIndex = ((u16) tableValue >> 4) * 2;
            s32 rockCosine = MUL_FIXED12_ROUNDED(FX_SinCosTable_[tableIndex + 1], 0x1000);
            tableValue = MUL_FIXED12_ROUNDED(FX_SinCosTable_[tableIndex], 0x1000);
            rockMatrix[0] = rockCosine;
            rockMatrix[3] = rockCosine;
            rockMatrix[1] = tableValue;
            rockMatrix[2] = -tableValue;
            DrawMatrixEntryOnScreen(entry, mPos.mColumn, mPos.mRow, mScreen, mPriority, rockMatrix);
            angle += 0x4000;
        } while ((entry++)->mUnk_06 != 0xffff);
    }
}

void TouchButton::StartGrowAndSlide() {
    mProgress = 0;
    mProgressEnd = 0x14000;
    mPos.mRow = 0x60;
}

void TouchButton::AdvanceGrowAndSlideThenBurst() {
    ApproachTargetValue(&mProgress, mProgressEnd, 0x1000);
    if (ApproachTargetValueHalfword(&mPos.mRow, mFinalPosY, 16)) {
        StartPulseWithBurst();
    }
}

void TouchButton::DrawEntriesGrowAndSpread() {
    s32 scale;
    OamSourceEntry *entry;
    s32 spreadRemaining;
    s32 inverseScale;
    u32 spreadFraction;
    s32 spreadShift;
    s32 scaledOffset;
    if (mProgress == 0) {
        return;
    }
    scale = ((s64) mProgress * 0xcc + 0x800 >> 12);
    entry = mEntries;
    spreadFraction = ((s64) FX_Div(scale, 0x1000) * 0x1000 + 0x800 >> 12);
    spreadRemaining = spreadFraction;
    inverseScale = FX_Inv(scale);
    s32 matrix[4] = {0};
    matrix[0] = inverseScale;
    matrix[3] = inverseScale;
    spreadRemaining = 0x1000 - spreadRemaining;
    do {
        s32 entryOffset;
        entryOffset = entry->mX;
        if (entryOffset > 256) {
            entryOffset = (s16) (entryOffset - 512);
        }
        scaledOffset = entryOffset * spreadRemaining;
        scaledOffset = (s32) scaledOffset;
        spreadShift = scaledOffset * 16;
        spreadShift = spreadShift >> 16;
        DrawMatrixEntryOnScreen(entry, mPos.mColumn - spreadShift, mPos.mRow, mScreen, mPriority, matrix);
    } while ((entry++)->mUnk_06 != 0xffff);
}

void TouchButton::StartPulseWithBurst() {
    s32 i;
    mProgress = 0;
    mProgressEnd = (mEntryCount + 1) << 14;
    mHandlerFunc = HandlerForGroup2(HANDLER_ADVANCE_PROGRESS_CYCLE2);
    mDrawFunc = HandlerForGroup3(HANDLER_DRAW_ENTRIES_PULSE);
    PlaneVector rotatingVelocity;
    rotatingVelocity.mX = 0;
    rotatingVelocity.mY = -0x2000;
    PlaneVector baseVelocity;
    baseVelocity.mX = 0;
    baseVelocity.mY = -0x1800;
    PlaneVector rotatingOffset;
    rotatingOffset.mX = 0;
    rotatingOffset.mY = -0x4000;
    PlaneVector center(mPos.mColumn << 12, mPos.mRow << 12);
    static PlaneVector gravity(0, 0xc0);
    for (i = 0; i < 32; i++) {
        PlaneVector position = center.ComputeSum(&rotatingOffset.mX);
        rotatingVelocity.Rotate(0x800);
        rotatingOffset.Rotate(0x800);
        PlaneVector velocity = baseVelocity.ComputeSum(&rotatingVelocity.mX);
        u32 randomBits = AdvanceRandomState(&gTickSeededRandomState.mStateWord) & 0x7fffffff;
        AddToParticlePool(0, ((s32) ((randomBits >> 19) * 60) >> 12) + 90, &position, &velocity, &gravity, NULL);
    }
}

TouchButtonFn gStyleStartFuncs[16] = {
    0,
    TouchButton::HandlerForGroup3(HANDLER_START_SLIDE_FROM_TOP),
    TouchButton::HandlerForGroup3(HANDLER_START_SLIDE_FROM_BOTTOM),
    TouchButton::HandlerForGroup2(HANDLER_START_SLIDE_FROM_LEFT),
    TouchButton::HandlerForGroup1(HANDLER_START_SLIDE_FROM_RIGHT),
    TouchButton::HandlerForGroup2(HANDLER_START_GROW_THEN_PULSE_WITH_BURST3),
    TouchButton::HandlerForGroup2(HANDLER_START_GROW_THEN_PULSE_WITH_BURST2),
    TouchButton::HandlerForGroup2(HANDLER_START_SHRINK_IN_THEN_ROCK2),
    TouchButton::HandlerForGroup2(HANDLER_START_GROW_THEN_PULSE),
    TouchButton::HandlerForGroup2(HANDLER_START_GROW_THEN_PULSE_WITH_BURST),
    TouchButton::HandlerForGroup2(HANDLER_START_SHRINK_IN_THEN_ROCK),
    TouchButton::HandlerForGroup2(HANDLER_START_GROW_AND_SLIDE),
    TouchButton::HandlerForGroup2(HANDLER_START_SLIDE_FROM_ABOVE_SCREEN),
    TouchButton::HandlerForGroup2(HANDLER_NOP_HANDLER),
    TouchButton::HandlerForGroup2(HANDLER_START_SLIDE_FROM_RIGHT_AND_PROGRESS),
    TouchButton::HandlerForGroup2(HANDLER_START_SLIDE_DOWN_AND_BOB),
};
TouchButtonFn gStyleAdvanceFuncs[16] = {
    0,
    TouchButton::HandlerForGroup2(HANDLER_ADVANCE_SLIDE_VERTICAL2),
    TouchButton::HandlerForGroup2(HANDLER_ADVANCE_SLIDE_VERTICAL),
    TouchButton::HandlerForGroup2(HANDLER_ADVANCE_SLIDE_THEN_ENABLE2),
    TouchButton::HandlerForGroup1(HANDLER_ADVANCE_SLIDE_THEN_ENABLE),
    TouchButton::HandlerForGroup2(HANDLER_ADVANCE_GROW_THEN_PULSE3),
    TouchButton::HandlerForGroup3(HANDLER_ADVANCE_GROW_THEN_PULSE2),
    TouchButton::HandlerForGroup2(HANDLER_ADVANCE_SHRINK_IN_THEN_ROCK2),
    TouchButton::HandlerForGroup2(HANDLER_ADVANCE_GROW_THEN_PULSE),
    &TouchButton::AdvanceGrowThenPulse,
    TouchButton::HandlerForGroup2(HANDLER_ADVANCE_SHRINK_IN_THEN_ROCK),
    TouchButton::HandlerForGroup3(HANDLER_ADVANCE_GROW_AND_SLIDE_THEN_BURST),
    TouchButton::HandlerForGroup2(HANDLER_ADVANCE_FRAMES_THEN_SLIDE_AND_ROCK),
    0,
    TouchButton::HandlerForGroup1(HANDLER_ADVANCE_SLIDE_HORIZONTAL),
    TouchButton::HandlerForGroup2(HANDLER_ADVANCE_SLIDE_DOWN_THEN_BOB2),
};
TouchButtonFn gStyleDrawFuncs[16] = {
    0,
    0,
    0,
    0,
    0,
    TouchButton::HandlerForGroup2(HANDLER_DRAW_ENTRIES_GROW_THEN_PULSE22),
    TouchButton::HandlerForGroup2(HANDLER_DRAW_ENTRIES_BIG_GROW_THEN_PULSE),
    TouchButton::HandlerForGroup2(HANDLER_DRAW_ENTRIES_SHRINK_IN_THEN_ROCK2),
    TouchButton::HandlerForGroup2(HANDLER_DRAW_ENTRIES_GROW_THEN_PULSE2),
    TouchButton::HandlerForGroup2(HANDLER_DRAW_ENTRIES_GROW_THEN_PULSE),
    TouchButton::HandlerForGroup2(HANDLER_DRAW_ENTRIES_SHRINK_IN_THEN_ROCK),
    TouchButton::HandlerForGroup3(HANDLER_DRAW_ENTRIES_GROW_AND_SPREAD),
    0,
    TouchButton::HandlerForGroup2(HANDLER_DRAW_ENTRIES_AND_NUMBER),
    0,
    TouchButton::HandlerForGroup2(HANDLER_DRAW_ENTRIES_BOBBING),
};
void TouchButton::AdvanceProgressCycle2() {
    if (ApproachTargetValue(&mProgress, mProgressEnd, 0x1000)) {
        mProgress = 0;
    }
}

void TouchButton::DrawEntriesPulse() {
    OamSourceEntry *entry = mEntries;
    s32 wavePosition = mProgress >> 2;
    s32 entryPosition = 0x1000;
    s32 distance;
    s32 inverseScale;
    do {
        distance = wavePosition - entryPosition;
        inverseScale = 0x1000;
        if (distance < 0) {
            distance = -distance;
        }
        if (distance < 0x1000) {
            inverseScale += MUL_FIXED12_ROUNDED(0x1000 - distance, 0x400);
        }
        inverseScale = FX_Inv(inverseScale);
        s32 matrix[4] = {0};
        matrix[0] = inverseScale;
        matrix[3] = inverseScale;
        DrawMatrixEntryOnScreen(entry, mPos.mColumn, mPos.mRow, mScreen, mPriority, matrix);
        entryPosition += 0x1000;
    } while ((entry++)->mUnk_06 != 0xffff);
}

void TouchButton::StartSlideFromAboveScreen() {
    mProgress = 0;
    mPos.mRow = -(gScreenGap + 0x60);
}

void TouchButton::AdvanceFramesThenSlideAndRock() {
    if (mProgress < 48) {
        mProgress++;
        return;
    }
    if (ApproachTargetValueHalfword(&mPos.mRow, mFinalPosY, 16)) {
        EnterRockingState();
    }
}

void TouchButton::EnterRockingState() {
    mProgress = 0;
    mProgressEnd = 0x27000;
    mHandlerFunc = HandlerForGroup3(HANDLER_ADVANCE_PROGRESS_CYCLE);
    mDrawFunc = HandlerForGroup2(HANDLER_DRAW_ENTRIES_ROCKING);
}

void TouchButton::AdvanceProgressCycle() {
    if (ApproachTargetValue(&mProgress, mProgressEnd, 0x1000)) {
        mProgress = 0;
    }
}

void TouchButton::DrawEntriesRocking() {
    OamSourceEntry *entry = mEntries;
    s32 angle = (u16) mProgress;
    s32 matrix[4];
    s32 rockAngle;
    s32 rockSine;
    do {
        s32 tableValue = FX_SinIdx(angle);
        rockAngle = ((s64) tableValue * 0x800 + 0x800) >> 12;
        tableValue = FX_CosIdx((u16) rockAngle);
        rockSine = FX_SinIdx((u16) rockAngle);
        matrix[0] = ((s64) tableValue * 0x1000 + 0x800) >> 12;
        matrix[3] = matrix[0];
        matrix[1] = ((s64) rockSine * 0x1000 + 0x800) >> 12;
        matrix[2] = -matrix[1];
        DrawMatrixEntryOnScreen(entry, mPos.mColumn, mPos.mRow, mScreen, mPriority, matrix);
        angle = (u16) (angle + 0x4000);
    } while ((entry++)->mUnk_06 != 0xffff);
}

void TouchButton::NopHandler() {}

void TouchButton::DrawEntriesAndNumber() {
    s32 number;
    s32 currentColumn;
    s32 numberColumn = mEntries->mX;
    s32 numberWidth;
    s32 power;
    s32 labelColumn;
    currentColumn = mPos.mColumn;
    currentColumn = (s16) currentColumn;
    currentColumn = (u32) currentColumn;
    number = GetActiveSceneRoundIndex() + 1;
    number = (s32) number;
    if (numberColumn > 256) {
        numberColumn -= 512;
    }
    if (numberColumn < 0) {
        numberColumn = -numberColumn;
    }
    numberColumn = mPos.mColumn + numberColumn + 16;
    numberWidth = 16;
    power = 1;
    while (power < number) {
        power = power * 10;
        numberWidth += 16;
    }
    numberColumn -= numberWidth >> 1;
    labelColumn = currentColumn - (numberWidth >> 1);
    labelColumn = (s32) labelColumn;
    DrawEntriesOnScreen(mEntries, labelColumn, mPos.mRow, mScreen, mPriority);
    DrawNumberUncapped(numberColumn, mPos.mRow, number, mScreen, mPriority, 2, 0);
}

void TouchButton::StartSlideFromRightAndProgress() {
    mPos.mColumn = 320;
    mProgress = 0;
    mProgressEnd = 30;
}

void TouchButton::AdvanceSlideHorizontal() {
    ApproachTargetValueHalfword(&mPos.mColumn, mFinalPosX, gSlideSpeedPerCall);
}

void TouchButton::DrawEntriesAndPlayerMarker() {
    s32 player = mKind - TOUCH_BUTTON_KIND_PARTICIPANT_FIRST;
    s32 entryOffset = mEntries->mX;
    s32 markerColumn;
    s32 shiftedColumn;
    if (entryOffset > 256) {
        entryOffset -= 512;
    }
    shiftedColumn = mPos.mColumn + entryOffset;
    entryOffset = shiftedColumn;
    if (gRegionCode == REGION_CODE_J) {
        markerColumn = entryOffset - 16;
    } else {
        markerColumn = entryOffset - 12;
    }
    DrawEntriesOnScreen(mEntries, mPos.mColumn, mPos.mRow, mScreen, mPriority);
    DrawEntriesOnScreen(gMarkerEntryTables[player], markerColumn, mPos.mRow, mScreen, mPriority);
}

void TouchButton::DrawEntriesAndPlayerEntries() {
    ColumnRowPos drawPositions[2];
    s16 entryOffset;
    s32 playerCount;
    s32 placedCount;
    s32 entryColumn;
    s32 playerMask;
    s32 i;
    ((ColumnRowPos *) drawPositions)->mColumn = mPos.mColumn;
    drawPositions[0].mRow = mPos.mRow;
    drawPositions[1].mColumn = mPos.mColumn;
    drawPositions[1].mRow = mPos.mRow;
    DrawEntriesOnScreen(mEntries, drawPositions[0].mColumn, drawPositions[0].mRow + 16, mScreen, mPriority);
    playerCount = 0;
    entryOffset = mEntryCount;
    playerMask = gShownPlayerMask;
    placedCount = 0;
    entryColumn = 32;
    for (i = 0; i < 4; i++) {
        if (playerMask & (1 << i)) {
            playerCount++;
            entryColumn -= 32;
        }
    }
    if (gRegionCode != REGION_CODE_J) {
        entryColumn -= 8;
    }
    for (i = 0; i < 4; i++) {
        if (playerMask & (1 << i)) {
            DrawEntriesOnScreen(&mEntries[entryOffset], drawPositions[1].mColumn + entryColumn,
                                drawPositions[1].mRow - 16, mScreen, mPriority);
            placedCount++;
            entryOffset = entryOffset + mPlayerEntryCounts[i];
            if (gRegionCode != REGION_CODE_J) {
                if (playerCount - 1 == placedCount) {
                    DrawEntriesOnScreen(&mEntries[entryOffset], drawPositions[1].mColumn + entryColumn + 41,
                                        drawPositions[1].mRow - 16, mScreen, mPriority);
                    entryColumn += 16;
                    entryOffset = entryOffset + mAfterPlayerEntryCount;
                } else if (playerCount > 2 && playerCount != placedCount) {
                    DrawEntriesOnScreen(&mEntries[mTrailingEntryIndex], drawPositions[1].mColumn + entryColumn + 32,
                                        drawPositions[1].mRow - 10, mScreen, mPriority);
                }
            }
            entryColumn += 64;
        }
    }
}

void TouchButton::StartSlideDownAndBob() {
    mProgress = 0;
    mProgressEnd = 0x8000;
    mPos.mRow = -32;
    if (mScreen == -1) {
        mScreen = 0;
    }
    mHandlerFunc = HandlerForGroup2(HANDLER_ADVANCE_SLIDE_DOWN_THEN_BOB);
}

void TouchButton::AdvanceSlideDownThenBob() {
    if (ApproachTargetValueHalfword(&mPos.mRow, mFinalPosY, 8)) {
        ApproachTargetValue(&mProgress, mProgressEnd, 0x800);
    }
}

void TouchButton::DrawEntriesBobbing() {
    ColumnRowPos positions[2];
    ((ColumnRowPos *) positions)->mColumn = mPos.mColumn;
    positions[0].mRow = mPos.mRow;
    positions[1].mColumn = mPos.mColumn;
    positions[1].mRow = mPos.mRow;
    if (mProgress != mProgressEnd && mProgress != 0) {
        positions[0].mRow -= FX_SinIdx((u16) mProgress) >> 11;
        positions[1].mRow -= FX_SinIdx((u16) (mProgress - 0x4000)) >> 11;
    } else if (mProgress == 0) {
        positions[1].mRow -= FX_SinCosTable_[0x1800] >> 11;
    }
    DrawEntriesOnScreen(mEntries, positions[0].mColumn, positions[0].mRow, mScreen, mPriority);
}

void TouchButton::Open(s32 kind, s32 column, s32 row, s32 screen, s32 priority, s16 entranceStyle) {
    u8 *primaryVram;
    u8 *secondaryVram;
    OamSourceEntry *entryList;
    FirstTileTable slotFirstTiles;
    s32 i;

    secondaryVram = NULL;
    if (gActiveScene->GetScreenMode() == 2) {
        primaryVram = OBJ_VRAM_U8;
    } else if (screen == 0) {
        if (((reg_GX_POWCNT & 0x8000) >> 15) == 1) {
            primaryVram = SUB_OBJ_VRAM_U8;
        } else {
            primaryVram = OBJ_VRAM_U8;
        }
    } else if (screen == 1) {
        if (((reg_GX_POWCNT & 0x8000) >> 15) == 1) {
            primaryVram = OBJ_VRAM_U8;
        } else {
            primaryVram = SUB_OBJ_VRAM_U8;
        }
    } else {
        primaryVram = SUB_OBJ_VRAM_U8;
        secondaryVram = OBJ_VRAM_U8;
    }

    switch (kind) {
        case TOUCH_BUTTON_KIND_TITLE_BUTTON:
            mUsesTwoTileSlots = 1;
            if (primaryVram != NULL) {
                UncompressToHalfwords(gKindChars[kind], primaryVram + 0x6000);
            }
            if (secondaryVram != NULL) {
                UncompressToHalfwords(gKindChars[kind], secondaryVram + 0x6000);
            }
            mFirstTileSlot = 1;
            SetTileSlotInUse(screen, 1);
            SetTileSlotInUse(screen, 2);
            break;
        case 1:
        case 2:
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 23:
        case 26:
        case TOUCH_BUTTON_KIND_PLAYER_ENTRIES:
            mUsesTwoTileSlots = 1;
            if (IsTileSlotInUse(screen, 0) == 0) {
                if (primaryVram != NULL) {
                    UncompressToHalfwords(gKindChars[kind], primaryVram + 0x7000);
                }
                if (secondaryVram != NULL) {
                    UncompressToHalfwords(gKindChars[kind], secondaryVram + 0x7000);
                }
                mFirstTileSlot = 0;
                SetTileSlotInUse(screen, 0);
                break;
            }
            if (IsTileSlotInUse(screen, 1) != 0) {
                return;
            }
            if (IsTileSlotInUse(screen, 2) != 0) {
                return;
            }
            if (primaryVram != NULL) {
                UncompressToHalfwords(gKindChars[kind], primaryVram + 0x6000);
            }
            if (secondaryVram != NULL) {
                UncompressToHalfwords(gKindChars[kind], secondaryVram + 0x6000);
            }
            mFirstTileSlot = 1;
            SetTileSlotInUse(screen, 1);
            SetTileSlotInUse(screen, 2);
            break;
        default:
            mUsesTwoTileSlots = 0;
            if (IsTileSlotInUse(screen, 1) == 0) {
                if (primaryVram != NULL) {
                    UncompressToHalfwords(gKindChars[kind], primaryVram + 0x6000);
                }
                if (secondaryVram != NULL) {
                    UncompressToHalfwords(gKindChars[kind], secondaryVram + 0x6000);
                }
                mFirstTileSlot = 1;
                SetTileSlotInUse(screen, 1);
                break;
            }
            if (IsTileSlotInUse(screen, 2) == 0) {
                if (primaryVram != NULL) {
                    UncompressToHalfwords(gKindChars[kind], primaryVram + 0x6800);
                }
                if (secondaryVram != NULL) {
                    UncompressToHalfwords(gKindChars[kind], secondaryVram + 0x6800);
                }
                mFirstTileSlot = 2;
                SetTileSlotInUse(screen, 2);
                break;
            }
            if (IsTileSlotInUse(screen, 0) != 0) {
                return;
            }
            if (primaryVram != NULL) {
                UncompressToHalfwords(gKindChars[kind], primaryVram + 0x7000);
            }
            if (secondaryVram != NULL) {
                UncompressToHalfwords(gKindChars[kind], secondaryVram + 0x7000);
            }
            mFirstTileSlot = 0;
            SetTileSlotInUse(screen, 0);
            break;
    }

    mIsShown = 1;
    mKind = kind;
    mPos.mColumn = column;
    mPos.mRow = row;
    mFinalPosX = mPos.mColumn;
    mFinalPosY = mPos.mRow;
    mScreen = screen;
    mPriority = priority;
    mIsEnabled = 0;
    if (entranceStyle != 16) {
        mEntranceStyle = entranceStyle;
    } else {
        switch (kind) {
            case 12:
                mEntranceStyle = 8;
                break;
            case 3:
            case 4:
            case 5:
            case 6:
                mEntranceStyle = 9;
                break;
            case 8:
            case 15:
                mEntranceStyle = 10;
                break;
            case 0:
                mEntranceStyle = 3;
                break;
            case 1:
            case 2:
                mEntranceStyle = 4;
                break;
            case 14:
                mEntranceStyle = 13;
                break;
            default:
                mEntranceStyle = 0;
                break;
        }
    }

    entryList = gKindEntryLists[mKind];
    if (mKind >= TOUCH_BUTTON_KIND_PARTICIPANT_FIRST && mKind <= TOUCH_BUTTON_KIND_PARTICIPANT_LAST) {
        i = mKind - TOUCH_BUTTON_KIND_PARTICIPANT_FIRST;
        if (i == gOwnParticipantIndex) {
            StartSound2(NCS_SE_VS_PLAYER_YOU);
            entryList = gOwnParticipantEntryLists[i];
        } else {
            StartSound2(NCS_SE_VS_PLAYER_OTHERS);
            entryList = gOtherParticipantEntryLists[i];
        }
    } else if (mKind == TOUCH_BUTTON_KIND_PLAYER_PASS) {
        StartSound2(NCS_SE_VS_PLAYER_PASS);
    }

    slotFirstTiles = gSlotFirstTiles;
    mEntryCount = CopyEntriesWithTileOffset(entryList, mEntries, slotFirstTiles.mFirstTileBySlot[mFirstTileSlot]);

    if (gStyleStartFuncs[mEntranceStyle] != 0) {
        (this->*gStyleStartFuncs[mEntranceStyle])();
    }
    mHandlerFunc = gStyleAdvanceFuncs[mEntranceStyle];
    mDrawFunc = gStyleDrawFuncs[mEntranceStyle];

    if (mKind >= TOUCH_BUTTON_KIND_PARTICIPANT_FIRST && mKind <= TOUCH_BUTTON_KIND_PARTICIPANT_LAST) {
        if (mKind - TOUCH_BUTTON_KIND_PARTICIPANT_FIRST == gOwnParticipantIndex) {
            return;
        }
        mDrawFunc = HandlerForGroup3(HANDLER_DRAW_ENTRIES_AND_PLAYER_MARKER);
        return;
    }
    if ((u32) mKind <= 2) {
        mDrawFunc = HandlerForGroup2(HANDLER_DRAW_UNPRESSED_ENTRY);
        return;
    }
    if (mKind != TOUCH_BUTTON_KIND_PLAYER_ENTRIES) {
        return;
    }

    {
        s32 firstTile = slotFirstTiles.mFirstTileBySlot[mFirstTileSlot];
        s32 playerMask = gShownPlayerMask;
        s32 playerCount = 0;
        s32 placedCount = 0;
        s16 entryOffset;
        OamSourceEntry **playerLists = gPlayerEntryLists;

        mDrawFunc = HandlerForGroup2(HANDLER_DRAW_ENTRIES_AND_PLAYER_ENTRIES);
        for (i = 0; i < 4; i++) {
            if ((playerMask & (1 << i)) != 0) {
                playerCount++;
            }
        }
        if (playerCount > 1) {
            mEntryCount = CopyEntriesWithTileOffset(playerLists[0], mEntries, firstTile);
        } else {
            mEntryCount = CopyEntriesWithTileOffset(playerLists[1], mEntries, firstTile);
        }
        entryOffset = mEntryCount;
        for (i = 0; i < 4; i++) {
            if ((playerMask & (1 << i)) != 0) {
                mPlayerEntryCounts[i] =
                    CopyEntriesWithTileOffset(playerLists[i + 2], &mEntries[entryOffset], firstTile);
                placedCount++;
                entryOffset = entryOffset + mPlayerEntryCounts[i];
                if (gRegionCode != REGION_CODE_J && playerCount - 1 == placedCount) {
                    mAfterPlayerEntryCount =
                        CopyEntriesWithTileOffset(playerLists[6], &mEntries[entryOffset], firstTile);
                    entryOffset = entryOffset + mAfterPlayerEntryCount;
                }
            }
        }
        if (gRegionCode == REGION_CODE_J) {
            return;
        }
        if (playerCount <= 2) {
            return;
        }
        mTrailingEntryIndex = entryOffset;
        CopyEntriesWithTileOffset(playerLists[7], &mEntries[entryOffset], firstTile);
    }
}
