#include "ov128/value_table_scene_state_machine.h"
#include "types.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "ov128/two_camera_scene.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/common.h"
#include "ov127/scene.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "ov128/common.h"
#include "ov130/common.h"
#include "ov130/window_fade.h"
#include "ov128/oam_source_entries.h"
#include "timing.h"

s32 gOverridableKindY = 96;
s32 gKind5ButtonColumn = 128;
s32 gKind5ButtonRow = 96;
s32 gValueTableKindX = 128;
s32 gValueTableKindY = -96;
s32 gButtonColumn = 128;
s32 gButtonRow = 64;
s32 gOverridableSoundKindX = 128;
s32 gOverridableSoundKindY = 96;
s32 gSoundKindX = 128;
s32 gSoundKindY = 96;
s32 gFinishKindX = 128;
s32 gFinishKindY = 88;
s32 gOffsetKindX = 128;
s32 gOffsetKindY = 96;
s32 gButtonsKindX = 128;
s32 gButtonsKindY = 40;
s32 gFirstButtonX = 128;
s32 gFirstButtonY = 108;
s32 gSecondButtonX = 128;
s32 gSecondButtonY = 156;
s32 gLatestValueCenteredX = 128;
s32 gLatestValueCenteredY = 96;
s32 gLatestDigitsX = 128;
s32 gLatestDigitsY = 128;
s32 gOverrideKind = 47;

void AmountSlot::AdvanceAfterTimerToTargetAddAmount() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
    ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
    PlaneVector distance = ComputePairDifference(&mTargetPos, &mPos.mX);
    if (distance.mX == 0 && distance.mY == 0) {
        if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
            StartSound2(NCS_SE_MGM_COIN_GET);
            AddToTargetAmountIfLive(1);
            ApproachTargetValue(&gAmountRemaining, 0, 1);
            ResetSlot();
        }
    }
}

void ResetCoordsAndOverrideKind(void) {
    gOverridableKindX = 128;
    gKind5ButtonColumn = 128;
    gValueTableKindX = 128;
    gOverridableKindY = 96;
    gKind5ButtonRow = 96;
    gButtonColumn = 128;
    gOverridableSoundKindX = 128;
    gOverridableSoundKindY = 96;
    gSoundKindX = 128;
    gSoundKindY = 96;
    gValueTableKindY = -96;
    gButtonRow = 64;
    gFinishKindY = 88;
    gButtonsKindY = 40;
    gFirstButtonY = 108;
    gSecondButtonY = 156;
    gOverrideKind = 47;
    gIsPressEnabled = 1;
    gFinishKindX = 128;
    gOffsetKindX = 128;
    gOffsetKindY = 96;
    gButtonsKindX = 128;
    gFirstButtonX = 128;
    gSecondButtonX = 128;
    gLatestValueCenteredX = 128;
    gLatestValueCenteredY = 96;
    gLatestDigitsX = 128;
    gLatestDigitsY = 128;
}

ValueTableSceneStateMachine::ValueTableSceneStateMachine() {
    mState = -1;
    mTimer = 0;
    mUnk_20 = 0;
    mStopped = 0;
}

void ValueTableSceneStateMachine::StartState(s32 state) {
    static ValueTableSceneStateMachineFn enterFuncs[20] = {
        &ValueTableSceneStateMachine::EnterOverridableKindThenFadeOut,
        &ValueTableSceneStateMachine::EnterTimerThenFadeOut,
        &ValueTableSceneStateMachine::EnterKindThenFadeOut,
        &ValueTableSceneStateMachine::EnterOverridableKindThenShowButtons,
        &ValueTableSceneStateMachine::EnterOverridableKindWithSound,
        &ValueTableSceneStateMachine::EnterKindWithSoundByAmount,
        &ValueTableSceneStateMachine::EnterKindWithSoundThenStop,
        &ValueTableSceneStateMachine::EnterKindThenFinishAfterTimer,
        &ValueTableSceneStateMachine::EnterFinish,
        &ValueTableSceneStateMachine::EnterOverridableKindAtOffsetY,
        &ValueTableSceneStateMachine::EnterKindThenShowButtons,
        &ValueTableSceneStateMachine::EnterLatestValueCentered,
        &ValueTableSceneStateMachine::EnterButtonsWrapper,
        &ValueTableSceneStateMachine::EnterButtons,
        &ValueTableSceneStateMachine::EnterKindThenLatestValueDigits,
        &ValueTableSceneStateMachine::EnterKindOneSecondThenFadeOut,
        &ValueTableSceneStateMachine::EnterValueTableByTopValueBeaten,
        &ValueTableSceneStateMachine::EnterValueTable,
        &ValueTableSceneStateMachine::EnterKindThenTouch,
        &ValueTableSceneStateMachine::EnterOverridableKindThenTouch,
    };
    mState = state;
    mEnterFunc = enterFuncs[mState];
    mDrawFunc = 0;
    if (mEnterFunc == 0) {
        return;
    }
    (this->*mEnterFunc)();
}

void ValueTableSceneStateMachine::AdvanceTimerAndHandlerFunc() {
    if (mState == -1) {
        return;
    }
    ApproachTargetValue(&mTimer, 0, 1);
    if (mHandlerFunc == 0) {
        return;
    }
    (this->*mHandlerFunc)();
}

void ValueTableSceneStateMachine::DrawByDrawFunc() {
    if (mState == -1) {
        return;
    }
    if (mDrawFunc == 0) {
        return;
    }
    (this->*mDrawFunc)();
}

void ValueTableSceneStateMachine::EnterOverridableKindThenFadeOut() {
    s32 kind = 3;
    s32 overrideKind;
    mTimer = 3 * FRAMES_PER_SECOND;
    overrideKind = gOverrideKind;
    if (overrideKind != 47) {
        gOverrideKind = 47;
        kind = overrideKind;
    }
    OpenButton(kind, gOverridableKindX, gOverridableKindY, -1, -1, 16);
    StartJingle(3);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFadeOutThenFinish;
}

void ValueTableSceneStateMachine::AdvanceFadeOutThenFinish() {
    ValueTableScene *liveObject = gLiveObject;
    if (gLastSetObjectFade->IsFaded() != 0) {
        gLastSetObjectFade->StartFadeIn(30, 0);
        RemoveButtonsOfKind(47);
        EndJingleAndStartSceneMusic();
        StopMusicOrStartSceneMusic();
        liveObject->ResetWithStartCode(mState);
        mTimer = 0;
        mState = -1;
        mUnk_20 = 0;
        mStopped = 0;
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (gLastSetObjectFade->IsFading() != 0) {
        return;
    }
    if (liveObject == NULL) {
        return;
    }
    if (liveObject->TryAllowSceneFinish(mState) == 0) {
        return;
    }
    gLastSetObjectFade->StartFadeOut(30, 0);
}

void ValueTableSceneStateMachine::EnterTimerThenFadeOut() {
    mTimer = 15;
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFadeOutThenFinishNoMusic;
}

void ValueTableSceneStateMachine::AdvanceFadeOutThenFinishNoMusic() {
    ValueTableScene *liveObject;
    if (gLastSetObjectFade->IsFaded() != 0) {
        liveObject = gLiveObject;
        if (liveObject == NULL) {
            return;
        }
        if (liveObject->TryAllowSceneFinish(mState) == 0) {
            return;
        }
        gLastSetObjectFade->StartFadeIn(30, 0);
        RemoveButtonsOfKind(47);
        liveObject->ResetWithStartCode(mState);
        mTimer = 0;
        mState = -1;
        mUnk_20 = 0;
        mStopped = 0;
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (gLastSetObjectFade->IsFading() != 0) {
        return;
    }
    gLastSetObjectFade->StartFadeOut(30, 0);
}

void ValueTableSceneStateMachine::EnterKindThenFadeOut() {
    mTimer = 3 * FRAMES_PER_SECOND;
    OpenButton(5, gKind5ButtonColumn, gKind5ButtonRow, -1, -1, 16);
    StartJingle(1);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFadeOutThenFinishIfAllowed;
}

void ValueTableSceneStateMachine::AdvanceFadeOutThenFinishIfAllowed() {
    ValueTableScene *liveObject;
    if (gLastSetObjectFade->IsFaded() != 0) {
        liveObject = gLiveObject;
        if (liveObject == NULL) {
            return;
        }
        if (liveObject->TryAllowSceneFinish(mState) == 0) {
            return;
        }
        gLastSetObjectFade->StartFadeIn(30, 0);
        RemoveButtonsOfKind(47);
        EndJingleAndStartSceneMusic();
        StopMusicOrStartSceneMusic();
        liveObject->ResetWithStartCode(mState);
        mTimer = 0;
        mState = -1;
        mUnk_20 = 0;
        mStopped = 0;
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (gLastSetObjectFade->IsFading() != 0) {
        return;
    }
    gLastSetObjectFade->StartFadeOut(30, 0);
}

void ValueTableSceneStateMachine::EnterOverridableKindThenShowButtons() {
    s32 kind = 8;
    s32 overrideKind;
    mTimer = FRAMES_PER_SECOND;
    overrideKind = gOverrideKind;
    if (overrideKind != 47) {
        gOverrideKind = 47;
        kind = overrideKind;
    }
    OpenButton(kind, gButtonColumn, gButtonRow, -1, -1, 16);
    StartJingle(2);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceShowButtons;
}

void ValueTableSceneStateMachine::AdvanceButtonChoice() {
    if (TryActivateButtonOfKind(0) != 0) {
        gLastSetObjectFade->StartFadeOut(30, 0);
        mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFinishWhenFadedOut;
        return;
    }
    if (TryActivateButtonOfKind(2) == 0 && TryActivateButtonOfKind(1) == 0) {
        return;
    }
    if (gLastSetObjectFade->IsFading() != 0) {
        return;
    }
    SetActiveObjectFade(&gWindowFade);
    gWindowFade.RequestFadeKind(2);
    RequestNextScene();
    StopSeqsOfFivePlayers(FRAMES_PER_SECOND);
}

void ValueTableSceneStateMachine::AdvanceShowButtons() {
    if (mTimer != 0) {
        return;
    }
    OpenButton(TOUCH_BUTTON_KIND_TITLE_BUTTON, gFirstButtonX, gFirstButtonY, -1, -1, 16);
    OpenButton(2, gSecondButtonX, gSecondButtonY, -1, -1, 16);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceButtonChoice;
}

void ValueTableSceneStateMachine::AdvanceFinishWhenFadedOut() {
    ValueTableScene *liveObject;
    if (gLastSetObjectFade->IsFaded() == 0) {
        return;
    }
    liveObject = gLiveObject;
    if (liveObject == NULL) {
        return;
    }
    gLastSetObjectFade->StartFadeIn(30, 0);
    RemoveButtonsOfKind(47);
    EndJingleAndStartSceneMusic();
    StopMusicOrStartSceneMusic();
    liveObject->ResetWithStartCode(mState);
    mTimer = 0;
    mState = -1;
    mUnk_20 = 0;
    mStopped = 0;
}

void ValueTableSceneStateMachine::EnterOverridableKindWithSound() {
    s32 kind = 9;
    s32 overrideKind;
    mTimer = 2 * FRAMES_PER_SECOND;
    overrideKind = gOverrideKind;
    if (overrideKind != 47) {
        gOverrideKind = 47;
        kind = overrideKind;
    }
    OpenButton(kind, gOverridableSoundKindX, gOverridableSoundKindY, -1, -1, 16);
    StartSound2(NCS_SE_MGM_CASINO_WIN);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFinishMusicAfterGuardedTimer;
}

void ValueTableSceneStateMachine::AdvanceFinishMusicAfterGuardedTimer() {
    if (mTimer > 100) {
        return;
    }
    if (mTimer != 0) {
        return;
    }
    ValueTableScene *liveObject = gLiveObject;
    if (liveObject == NULL) {
        return;
    }
    if (liveObject->TryAllowSceneFinish(mState) == 0) {
        return;
    }
    RemoveButtonsOfKind(47);
    EndJingleAndStartSceneMusic();
    StopMusicOrStartSceneMusic();
    liveObject->ResetWithStartCode(mState);
    mTimer = 0;
    mState = -1;
    mUnk_20 = 0;
    mStopped = 0;
}

void ValueTableSceneStateMachine::EnterKindWithSoundByAmount() {
    mTimer = 2 * FRAMES_PER_SECOND;
    OpenButton(11, gSoundKindX, gSoundKindY, -1, -1, 16);
    StartSound2(NCS_SE_MGM_CASINO_BAD);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceByTargetAmount;
}

void ValueTableSceneStateMachine::AdvanceByTargetAmount() {
    ValueTableScene *liveObjectAtZero;
    ValueTableScene *liveObjectAtNonZero;
    if (mTimer > 100) {
        return;
    }
    if ((gLiveObject != NULL ? gLiveObject->mTargetAmount : 0) == 0) {
        if (mTimer != 0) {
            return;
        }
        liveObjectAtZero = gLiveObject;
        if (liveObjectAtZero == NULL) {
            return;
        }
        if (liveObjectAtZero->TryAllowSceneFinish(mState) == 0) {
            return;
        }
        gSignedNumberEnabled = 0;
        gSignedNumberVisible = 0;
        EndJingleAndStartSceneMusic();
        RemoveButtonsOfKind(47);
        mTimer = 3 * FRAMES_PER_SECOND;
        mHandlerFunc = &ValueTableSceneStateMachine::AdvanceShowKindThenSwitchFade;
    } else {
        if (mTimer != 0) {
            return;
        }
        liveObjectAtNonZero = gLiveObject;
        if (liveObjectAtNonZero == NULL) {
            return;
        }
        if (liveObjectAtNonZero->TryAllowSceneFinish(mState) == 0) {
            return;
        }
        RemoveButtonsOfKind(47);
        EndJingleAndStartSceneMusic();
        StopMusicOrStartSceneMusic();
        liveObjectAtNonZero->ResetWithStartCode(mState);
        mTimer = 0;
        mState = -1;
        mUnk_20 = 0;
        mStopped = 0;
    }
}

void ValueTableSceneStateMachine::AdvanceShowKindThenSwitchFade() {
    if (mTimer == 179) {
        OpenButton(8, gButtonColumn, gButtonRow, -1, -1, 16);
        StartJingle(2);
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (gLastSetObjectFade->IsFading() != 0) {
        return;
    }
    SetActiveObjectFade(&gWindowFade);
    gWindowFade.RequestFadeKind(2);
    RequestNextScene();
    StopSeqsOfFivePlayers(FRAMES_PER_SECOND);
}

void ValueTableSceneStateMachine::EnterKindWithSoundThenStop() {
    mTimer = 2 * FRAMES_PER_SECOND;
    OpenButton(11, gSoundKindX, gSoundKindY, -1, -1, 16);
    StartSound2(NCS_SE_MGM_CASINO_BAD);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceStopAfterTimer;
}

void ValueTableSceneStateMachine::AdvanceStopAfterTimer() {
    if (mTimer > 100) {
        return;
    }
    if (mTimer != 0) {
        return;
    }
    RemoveButtonsOfKind(47);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceByTargetAmountWithoutTimer;
    mStopped = 1;
    gSignedNumberEnabled = 0;
    gSignedNumberVisible = 0;
}

void ValueTableSceneStateMachine::AdvanceByTargetAmountWithoutTimer() {
    ValueTableScene *liveObjectAtZero;
    ValueTableScene *liveObjectAtNonZero;
    if ((gLiveObject != NULL ? gLiveObject->mTargetAmount : 0) == 0) {
        liveObjectAtZero = gLiveObject;
        if (liveObjectAtZero == NULL) {
            return;
        }
        if (liveObjectAtZero->TryAllowSceneFinish(mState) == 0) {
            return;
        }
        EndJingleAndStartSceneMusic();
        mTimer = 3 * FRAMES_PER_SECOND;
        mHandlerFunc = &ValueTableSceneStateMachine::AdvanceShowKindThenSwitchFade;
    } else {
        liveObjectAtNonZero = gLiveObject;
        if (liveObjectAtNonZero == NULL) {
            return;
        }
        if (liveObjectAtNonZero->TryAllowSceneFinish(mState) == 0) {
            return;
        }
        EndJingleAndStartSceneMusic();
        StopMusicOrStartSceneMusic();
        liveObjectAtNonZero->ResetWithStartCode(mState);
        mTimer = 0;
        mState = -1;
        mUnk_20 = 0;
        mStopped = 0;
    }
}

void ValueTableSceneStateMachine::EnterKindThenFinishAfterTimer() {
    mTimer = 2 * FRAMES_PER_SECOND;
    OpenButton(12, gFinishKindX, gFinishKindY, -1, -1, 16);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFinishAfterTimer;
}

void ValueTableSceneStateMachine::EnterFinish() {
    mTimer = 0;
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFinishAfterTimer;
}

void ValueTableSceneStateMachine::AdvanceFinishAfterTimer() {
    if (mTimer != 0) {
        return;
    }
    ValueTableScene *liveObject = gLiveObject;
    if (liveObject == NULL) {
        return;
    }
    if (liveObject->TryAllowSceneFinish(mState) == 0) {
        return;
    }
    RemoveButtonsOfKind(47);
    liveObject->ResetWithStartCode(mState);
    mTimer = 0;
    mState = -1;
    mUnk_20 = 0;
    mStopped = 0;
}

void ValueTableSceneStateMachine::EnterOverridableKindAtOffsetY() {
    s32 kind;
    s32 overrideKind;
    mTimer = 3 * FRAMES_PER_SECOND;
    StartJingle(3);
    kind = 3;
    overrideKind = gOverrideKind;
    if (overrideKind != 47) {
        gOverrideKind = 47;
        kind = overrideKind;
    }
    OpenButton(kind, gOffsetKindX, gOffsetKindY - (gScreenGap + 192), -1, -1, 11);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFinishWithMusicAfterTimer;
}

void ValueTableSceneStateMachine::AdvanceFinishWithMusicAfterTimer() {
    if (mTimer != 0) {
        return;
    }
    ValueTableScene *liveObject = gLiveObject;
    if (liveObject == NULL) {
        return;
    }
    if (liveObject->TryAllowSceneFinish(mState) == 0) {
        return;
    }
    RemoveButtonsOfKind(47);
    EndJingleAndStartSceneMusic();
    StopMusicOrStartSceneMusic();
    liveObject->ResetWithStartCode(mState);
    mTimer = 0;
    mState = -1;
    mUnk_20 = 0;
    mStopped = 0;
}

void ValueTableSceneStateMachine::EnterKindThenShowButtons() {
    mTimer = 3 * FRAMES_PER_SECOND;
    StartJingle(2);
    OpenButton(8, gButtonsKindX, gButtonsKindY, -1, -1, 12);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceShowButtonsKindZeroOne;
}

void ValueTableSceneStateMachine::AdvanceShowButtonsKindZeroOne() {
    if (mTimer != 0) {
        return;
    }
    OpenButton(TOUCH_BUTTON_KIND_TITLE_BUTTON, gFirstButtonX, gFirstButtonY, -1, -1, 16);
    OpenButton(1, gSecondButtonX, gSecondButtonY, -1, -1, 16);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceButtonsFadeOutOrNextScene;
}

void ValueTableSceneStateMachine::AdvanceButtonsFadeOutOrNextScene() {
    if (TryActivateButtonOfKind(0) != 0) {
        gLastSetObjectFade->StartFadeOut(30, 0);
        mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFinishWhenFadedOut;
        return;
    }
    if (TryActivateButtonOfKind(2) == 0 && TryActivateButtonOfKind(1) == 0) {
        return;
    }
    if (gLastSetObjectFade->IsFading() != 0) {
        return;
    }
    SetActiveObjectFade(&gWindowFade);
    gWindowFade.RequestFadeKind(2);
    RequestNextScene();
    StopSeqsOfFivePlayers(FRAMES_PER_SECOND);
}

void ValueTableSceneStateMachine::EnterLatestValueCentered() {
    mTimer = 3 * FRAMES_PER_SECOND;
    StartJingle(1);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceCenteredThenFinishIfAllowed;
    mDrawFunc = &ValueTableSceneStateMachine::DrawLatestValueCentered;
}

void ValueTableSceneStateMachine::AdvanceCenteredThenFinishIfAllowed() {
    ValueTableScene *liveObject;
    if (gLastSetObjectFade->IsFaded() != 0) {
        liveObject = gLiveObject;
        if (liveObject == NULL) {
            return;
        }
        if (liveObject->TryAllowSceneFinish(mState) == 0) {
            return;
        }
        gLastSetObjectFade->StartFadeIn(30, 0);
        RemoveButtonsOfKind(47);
        EndJingleAndStartSceneMusic();
        StopMusicOrStartSceneMusic();
        liveObject->ResetWithStartCode(mState);
        mTimer = 0;
        mState = -1;
        mUnk_20 = 0;
        mStopped = 0;
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (gLastSetObjectFade->IsFading() != 0) {
        return;
    }
    gLastSetObjectFade->StartFadeOut(30, 0);
}

void ValueTableSceneStateMachine::EnterButtonsWrapper() {
    EnterButtons();
}

void ValueTableSceneStateMachine::EnterButtons() {
    mTimer = 10;
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceShowButtonsThenChoice;
}

void ValueTableSceneStateMachine::AdvanceShowButtonsThenChoice() {
    if (mTimer == 0) {
        if (TryActivateButtonOfKind(0) != 0) {
            gLastSetObjectFade->StartFadeOut(30, 0);
            mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFinishWhenFadedOut;
            return;
        }
        if (TryActivateButtonOfKind(2) == 0 && TryActivateButtonOfKind(1) == 0) {
            return;
        }
        if (gLastSetObjectFade->IsFading() != 0) {
            return;
        }
        SetActiveObjectFade(&gWindowFade);
        gWindowFade.RequestFadeKind(2);
        RequestNextScene();
        StopSeqsOfFivePlayers(FRAMES_PER_SECOND);
    } else {
        OpenButton(TOUCH_BUTTON_KIND_TITLE_BUTTON, gFirstButtonX, gFirstButtonY, -1, -1, 16);
        OpenButton(2, gSecondButtonX, gSecondButtonY, -1, -1, 16);
        mTimer = 0;
    }
}

void ValueTableSceneStateMachine::EnterKindThenLatestValueDigits() {
    mTimer = 3 * FRAMES_PER_SECOND;
    OpenButton(5, gKind5ButtonColumn, gKind5ButtonRow, -1, -1, 16);
    StartJingle(1);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFadeOutThenResetIfAllowed;
    mDrawFunc = &ValueTableSceneStateMachine::DrawLatestValueDigitsAndEntries;
}

void ValueTableSceneStateMachine::AdvanceFadeOutThenResetIfAllowed() {
    ValueTableScene *liveObject;
    if (gLastSetObjectFade->IsFaded() != 0) {
        liveObject = gLiveObject;
        if (liveObject == NULL) {
            return;
        }
        if (liveObject->TryAllowSceneFinish(mState) == 0) {
            return;
        }
        gLastSetObjectFade->StartFadeIn(30, 0);
        EndJingleAndStartSceneMusic();
        StopMusicOrStartSceneMusic();
        liveObject->ResetWithStartCode(mState);
        RemoveButtonsOfKind(47);
        mTimer = 0;
        mState = -1;
        mUnk_20 = 0;
        mStopped = 0;
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (gLastSetObjectFade->IsFading() != 0) {
        return;
    }
    gLastSetObjectFade->StartFadeOut(30, 0);
}

void ValueTableSceneStateMachine::EnterKindOneSecondThenFadeOut() {
    mTimer = FRAMES_PER_SECOND;
    OpenButton(15, gButtonColumn, gButtonRow, -1, -1, 16);
    StartJingle(2);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceFadeOutThenResetIfAllowed;
}

void ValueTableSceneStateMachine::EnterValueTableByTopValueBeaten() {
    if (IsTopValueBeatenIfLive() != 0) {
        EnterValueTable();
        return;
    }
    OpenButton(7, 128, 20, -1, -1, 16);
    mTimer = 2 * FRAMES_PER_SECOND;
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceValueTableUntilTouch;
    mDrawFunc = &ValueTableSceneStateMachine::DrawValueTableAndEntry;
    AddToTableIfLive();
}

void ValueTableSceneStateMachine::AdvanceValueTableUntilTouch() {
    if (mTimer != 0) {
        return;
    }
    if (TryGetChangedDownTouchIndex(NULL) == 0) {
        return;
    }
    StartSound(NCS_SE_SYS_TITLE_BUTTON);
    RemoveButtonsOfKind(7);
    mDrawFunc = 0;
    EnterButtonsWrapper();
}

void ValueTableSceneStateMachine::EnterValueTable() {
    OpenButton(7, 128, 20, -1, -1, 16);
    mTimer = 5 * FRAMES_PER_SECOND;
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceValueTableShowKindThenTouch;
    mDrawFunc = &ValueTableSceneStateMachine::DrawValueTableAndEntry;
    AddToTableIfLive();
}

void ValueTableSceneStateMachine::AdvanceValueTableShowKindThenTouch() {
    s32 kind;
    s32 overrideKind;
    if (mTimer == 0) {
        if (TryGetChangedDownTouchIndex(NULL) != 0) {
            RemoveButtonsOfKind(7);
            StartSound(NCS_SE_SYS_TITLE_BUTTON);
            mDrawFunc = 0;
            EnterButtonsWrapper();
        }
    }
    if (mTimer != 3 * FRAMES_PER_SECOND) {
        return;
    }
    if (gLiveObject != NULL) {
        gLiveObject->NotifyKindButtonOpening();
    }
    kind = 5;
    overrideKind = gOverrideKind;
    if (overrideKind != 47) {
        gOverrideKind = 47;
        kind = overrideKind;
    }
    overrideKind = gValueTableKindY;
    if (overrideKind < 0) {
        overrideKind -= GetScreenGap();
    }
    OpenButton(kind, gValueTableKindX, overrideKind, -1, -1, 16);
    StartJingle(1);
}

void ValueTableSceneStateMachine::EnterKindThenTouch() {
    mTimer = 3 * FRAMES_PER_SECOND;
    OpenButton(8, gButtonColumn, gButtonRow, -1, -1, 16);
    StartJingle(2);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceTouchThenValueTable2;
}

void ValueTableSceneStateMachine::AdvanceTouchThenValueTable2() {
    ValueTableScene *liveObject = gLiveObject;
    if (mTimer >= 2 * FRAMES_PER_SECOND) {
        return;
    }
    if (mTimer != 0) {
        if (TryGetChangedDownTouchIndex(NULL) == 0) {
            return;
        }
    }
    if (liveObject->TryAllowSceneFinish(mState) == 0) {
        return;
    }
    mDrawFunc = 0;
    RemoveButtonsOfKind(47);
    if (IsTopValueBeatenIfLive() != 0) {
        EnterValueTable();
        return;
    }
    EnterValueTableByTopValueBeaten();
}

void ValueTableSceneStateMachine::EnterOverridableKindThenTouch() {
    s32 kind = 3;
    s32 overrideKind;
    mTimer = 3 * FRAMES_PER_SECOND;
    overrideKind = gOverrideKind;
    if (overrideKind != 47) {
        gOverrideKind = 47;
        kind = overrideKind;
    }
    OpenButton(kind, gOverridableKindX, gOverridableKindY, -1, -1, 16);
    StartJingle(3);
    mHandlerFunc = &ValueTableSceneStateMachine::AdvanceTouchThenValueTable;
}

void ValueTableSceneStateMachine::AdvanceTouchThenValueTable() {
    ValueTableScene *liveObject = gLiveObject;
    if (mTimer >= 2 * FRAMES_PER_SECOND) {
        return;
    }
    if (mTimer != 0) {
        if (TryGetChangedDownTouchIndex(NULL) == 0) {
            return;
        }
    }
    if (liveObject->TryAllowSceneFinish(mState) == 0) {
        return;
    }
    mDrawFunc = 0;
    RemoveButtonsOfKind(47);
    if (IsTopValueBeatenIfLive() != 0) {
        EnterValueTable();
        return;
    }
    EnterValueTableByTopValueBeaten();
}

void ValueTableSceneStateMachine::DrawLatestValueCentered() {
    if (gLiveObject == NULL) {
        return;
    }
    DrawNumberUncapped(gLatestValueCenteredX, gLatestValueCenteredY, GetLatestValueIfLive(), -1, -1, 0, 0);
}

void ValueTableSceneStateMachine::DrawLatestValueDigitsAndEntries() {
    if (gLiveObject == NULL) {
        return;
    }
    DrawNumberUncapped(gLatestDigitsX + 4, gLatestDigitsY, (u32) GetLatestValueIfLive() / 100, -1, -1, 1, 0);
    s32 latestValueForTens = GetLatestValueIfLive();
    DrawNumberUncapped(gLatestDigitsX + 28, gLatestDigitsY, (u32) latestValueForTens % 100 / 10, -1, -1, 1, 0);
    s32 latestValueForOnes = GetLatestValueIfLive();
    DrawNumberUncapped(gLatestDigitsX + 44, gLatestDigitsY, (u32) latestValueForOnes % 10, -1, -1, 1, 0);
    DrawMatrixEntryOnLowerAsIs(gOamSourceEntries[3], gLatestDigitsX - 36, gLatestDigitsY, NULL);
    DrawMatrixEntryOnLowerAsIs(gOamSourceEntries[7], gLatestDigitsX + 16, gLatestDigitsY, NULL);
}

void ValueTableSceneStateMachine::DrawValueTableAndEntry() {
    ValueTableScene *liveObject = gLiveObject;
    if (liveObject == NULL) {
        return;
    }
    liveObject->DrawValueTable();
    if (mTimer > 0) {
        return;
    }
    liveObject->DrawAlternatingEntry(224, 160);
}

void SetKindPositions(void) {
    s32 yWithGap = -28 - GetScreenGap();
    gOverridableSoundKindX = 128;
    gOverridableSoundKindY = yWithGap;
    yWithGap = -28 - GetScreenGap();
    gSoundKindX = 128;
    gSoundKindY = yWithGap;
    yWithGap = -28 - GetScreenGap();
    gFinishKindX = 128;
    gFinishKindY = yWithGap;
    gValueTableKindX = 128;
    gValueTableKindY = -28;
    gButtonColumn = 128;
    gButtonRow = 96;
}

void SetOverrideKindSix(void) {
    SetOverrideKind(6);
}

void SetOverrideKind(s32 kind) {
    gOverrideKind = kind;
}

s32 gOverridableKindX = 128;
