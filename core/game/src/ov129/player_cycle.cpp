#include "ov129/player_cycle.h"
#include "main/connection_callback_queue.h"
#include "autoload_2/approach_target_values.h"
#include "types.h"
#include "main/minigames_text_screen.h"
#include "ov127/scene.h"
#include "ov129/live_scene.h"
#include "timing.h"

#define PLAYER_CYCLE_FAST_DELAY_FRAMES 5
#define PLAYER_CYCLE_MEDIUM_DELAY_FRAMES 12
#define PLAYER_CYCLE_SLOW_DELAY_FRAMES 20
#define PLAYER_CYCLE_FAST_TIMER_ABOVE 150
#define PLAYER_CYCLE_HOLD_TIMER 90

PlayerCycle::PlayerCycle() {
    mTimer = PLAYER_CYCLE_TIMER_IDLE;
}

void PlayerCycle::StartCycleToTargetPlayer(u8 targetPlayer) {
    mPosX = 128;
    mPosY = 96;
    mTargetPlayer = targetPlayer;
    mCurrentPlayer = 0;
    mNextPlayerTimer = PLAYER_CYCLE_FAST_DELAY_FRAMES;
    mDrawMode = 1;
    mTimer = 3 * FRAMES_PER_SECOND;
    OpenButton(25, mPosX, mPosY - 8, mDrawMode, -1, 0);
}

void PlayerCycle::AdvanceCycleToTargetPlayer() {
    if (mTimer <= 0) {
        return;
    }
    if (ApproachTargetValue(&mTimer, 0, 1) != 0) {
        RemoveButtonsOfKind(25);
        mTimer = PLAYER_CYCLE_TIMER_IDLE;
        return;
    }
    if (mNextPlayerTimer <= 0) {
        return;
    }
    if (ApproachTargetValue(&mNextPlayerTimer, 0, 1) == 0) {
        return;
    }
    mCurrentPlayer++;
    if (mCurrentPlayer == gPresentParticipantCount) {
        mCurrentPlayer = 0;
    }
    if (mTimer > PLAYER_CYCLE_FAST_TIMER_ABOVE) {
        mNextPlayerTimer = PLAYER_CYCLE_FAST_DELAY_FRAMES;
    } else if (mTimer > PLAYER_CYCLE_HOLD_TIMER) {
        mNextPlayerTimer = PLAYER_CYCLE_MEDIUM_DELAY_FRAMES;
    } else if (mCurrentPlayer != mTargetPlayer) {
        mNextPlayerTimer = PLAYER_CYCLE_SLOW_DELAY_FRAMES;
    }
    if (mTimer <= PLAYER_CYCLE_HOLD_TIMER && mCurrentPlayer == mTargetPlayer) {
        StartSound(NCS_SE_VS_MENU_GAMEDECISION);
        mTimer = PLAYER_CYCLE_HOLD_TIMER;
        return;
    }
    StartSound(NCS_SE_VS_MENU_GAMESELECT);
}

void PlayerCycle::DrawCurrentPlayer() {
    if (mTimer < 0) {
        return;
    }
    DrawEntryByIndex(mCurrentPlayer, mPosX, mPosY + 8, mDrawMode, -1);
}
