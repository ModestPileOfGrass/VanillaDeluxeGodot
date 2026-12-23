#include "main/screen_transition_process.h"
#include "main/second_startup_screen.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/input_repeat.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/connection_callback_queue.h"
#include "main/system_init_and_sleep.h"
#include "ov000/world_object.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/file_slot_loading.h"
#include "main/wireless_connection_stages.h"
#include "main/sound_requests.h"
#include "timing.h"
#include "ov052/two_player_course_intro_screen.h"

static inline BOOL IsConnectionActiveNotNopHandler();

static inline BOOL IsLinkSessionKindNonZero(s32 linkSessionKind);

s32 LoadShapeModelFile(void) {
    AcquireHeapFileInActiveSlots(0xc5300614, 1);
    return 1;
}

BOOL TryInitModelSlotsWrapper(ScreenTransition *transition) {
    return transition->TryInitModelRenderObjectSlots();
}

s32 DrawShapeModelWrapper(ScreenTransition *transition, u8 shapeIndex, s32 *scaleAndLevel, s32 diffuse, s32 alpha,
                          s32 placementKind) {
    transition->DrawShapeModel(shapeIndex, scaleAndLevel, diffuse, alpha, placementKind);
    return 1;
}

u8 GetShapeIndexForCharacter(s32 character) {
    return gCharacterShapeIndices[character];
}

ScreenTransitionProcess::ScreenTransitionProcess() {
    ScreenTransitionProcess *process;

    process = this;
    process->mGateBlockFlags |= PROCESS_FLAG_BLOCK_CHILD_EXECUTE;
    process->mGateBlockFlags |= PROCESS_FLAG_BLOCK_CHILD_DRAW;
    gExecuteBlockedMask = 0;
    gDrawBlockedMask = 0;
    gIsObjectRequestLocked = FALSE;
}

ScreenTransitionProcess::~ScreenTransitionProcess() {
    if (gIsObjectRequestLocked != 0) {
        if (IsConnectionActiveNotNopHandler()) {
            if (IsMultiBootParentInactive() != 0) {
                if (ConnectionMB_IsMultiBootChild() == 0) {
                    gButtonLayouts[0] = gSaveCache.mSlotIndexBlock.mButtonLayout;
                }
            }
            ShutDownConnection();
        }
        ReleaseAllSlotFilesInBothSets();
        if (IsLinkSessionKindNonZero(gLinkSessionKind) && gAreMainScreenOverlaysLoaded != 0) {
            ReleaseMainScreenOverlaysAndFiles();
            gAreMainScreenOverlaysLoaded = FALSE;
        }
        gScreenTransitionHolder.mScreenTransition.mScreenFlags[0] |= SCREEN_TRANSITION_FLAG_SUB_SCREEN;
        gScreenTransitionHolder.mScreenTransition.mScreenFlags[1] |= SCREEN_TRANSITION_FLAG_SUB_SCREEN;
        gScreenTransitionHolder.mScreenTransition.mLevel[0] = SCREEN_TRANSITION_LEVEL_FADE_OUT_END;
        gScreenTransitionHolder.mScreenTransition.mLevel[1] = SCREEN_TRANSITION_LEVEL_FADE_OUT_END;
    }
}

BOOL ScreenTransitionProcess::TryPassCreateGate() {
    if (Process::TryPassCreateGate() == 0) {
        return FALSE;
    }
    if (mKindNumber != PROCESS_KIND_STARTUP_SCREEN) {
        gScreenTransitionHolder.mScreenTransition.SetupTransition(SCREEN_TRANSITION_MODE_BRIGHTNESS_BLEND, 0, 1);
    }
    mLinkLevelTileIndex = 0x1fc;
    mObjPaletteIndex = 15;
    return TRUE;
}

void ScreenTransitionProcess::ProcessCreateResult(s32 createResult) {
    UploadObjPltt(mLinkLevelTileIndex, mObjPaletteIndex, 1);
    if (createResult == 2) {
        gScreenTransition = &gScreenTransitionHolder.mScreenTransition;
    }
    EndOnFailedCreateProcess::ProcessCreateResult(createResult);
}

BOOL ScreenTransitionProcess::TryPassDeleteGate() {
    if (this->Process::TryPassDeleteGate() == 0) {
        return FALSE;
    }
    gScreenTransitionHolder.mScreenTransition.mMode = SCREEN_TRANSITION_MODE_BRIGHTNESS_BLEND;
    return TRUE;
}

void ScreenTransitionProcess::ProcessDeleteResult(s32 deleteResult) {
    if (deleteResult == 2) {
        gIsRequestedObjectCreated = FALSE;
    }
    Process::ProcessDeleteResult(deleteResult);
}

static inline BOOL IsLinkSessionKindNonZero(s32 linkSessionKind) {
    return linkSessionKind != 0;
}

static inline BOOL IsConnectionActive() {
    return gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN;
}

static inline BOOL IsConnectionActiveNotNopHandler() {
    return IsConnectionActive() && gConnectionState != CONNECTION_STATE_NOP_HANDLER;
}

BOOL ScreenTransitionProcess::TryPassExecuteGate() {
    s32 i;

    if (this->Process::TryPassExecuteGate() == 0) {
        return FALSE;
    }
    if (gRequestedKind != 0x181) {
        if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingOut() == 0) {
            gScreenTransitionHolder.mScreenTransition.StartFadeOutBothSlots(32);
        } else if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingOut() != 0) {
            this->RequestEnd();
        }
        return FALSE;
    }
    if (mGateBlockFlags & PROCESS_FLAG_BLOCK_CHILD_EXECUTE) {
        if (this->IsAnyChildCreating() == 0) {
            mGateBlockFlags &= ~PROCESS_FLAG_BLOCK_CHILD_EXECUTE;
            mGateBlockFlags &= ~PROCESS_FLAG_BLOCK_CHILD_DRAW;
        }
        return FALSE;
    }
    for (i = 0; i < 2; i++) {
        if (gScreenTransitionHolder.mScreenTransition.mLevelFlags[i] & SCREEN_TRANSITION_FLAG_FADE_IN_REQUEST) {
            gScreenTransitionHolder.mScreenTransition.StartFadeIn(32, i);
        }
        if (gScreenTransitionHolder.mScreenTransition.mLevelFlags[i] &
            SCREEN_TRANSITION_FLAG_FADE_OUT_REQUEST) {
            gScreenTransitionHolder.mScreenTransition.StartFadeOut(32, i);
        }
    }
    if (gIsEndFadeBitsHeld != 0) {
        if (gIsEndFadeBitsReleased != 0 && gIsEndFadeBitsActionEnabled != 0) {
            if (ConnectionMB_IsMultiBootChild() != 0) {
                gStatusBits |= 0x8000;
            } else {
                gIsEndFadeBitsReleased = 0;
                StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
                gScreenTransitionHolder.mScreenTransition.EnableMainScreenBothSlots();
                gScreenTransitionHolder.mScreenTransition.EnableSubScreenBothSlots();
                RequestObjectAndFadeOut(4, 0);
                gIsObjectRequestLocked = TRUE;
            }
            return FALSE;
        }
    } else {
        gIsEndFadeBitsReleased = 1;
    }
    return TRUE;
}

void ScreenTransitionProcess::ProcessExecuteResult(s32 executeResult) {
    Process::ProcessExecuteResult(executeResult);
}

s32 ScreenTransitionProcess::TryPassDrawGate() {
    if (this->Process::TryPassDrawGate() == 0) {
        return 0;
    }
    DrawLinkLevelTiles(mLinkLevelTileIndex, mObjPaletteIndex, 1);
    return 1;
}

void ScreenTransitionProcess::ProcessDrawResult(s32 drawResult) {
    Process::ProcessDrawResult(drawResult);
}

void SetupScreenTransitionAndFirstKind(void) {
    s32 readResult;

    new (&gScreenTransitionHolder) ScreenTransitionHolder;
    if (ConnectionMB_IsMultiBootChild() != 0) {
        gRequestedKind = 1;
    } else if (GetStartupScreenValue() == 0) {
        gRequestedKind = 0;
    } else {
        InitSoundLoadOverlayFilesAndHooks(0);
        InitTextRendering();
        gScreenTransitionHolder.mScreenTransition.mLevel[0] = SCREEN_TRANSITION_LEVEL_FADE_OUT_END;
        gScreenTransitionHolder.mScreenTransition.mLevel[1] = SCREEN_TRANSITION_LEVEL_FADE_OUT_END;
        readResult = ReadSlotIndexBlock(&gSaveCache.mSlotIndexBlock);
        if (readResult == 0) {
            gRequestedKind = 4;
            gButtonLayouts[0] = gSaveCache.mSlotIndexBlock.mButtonLayout;
            SetCaptureOutputLevel(gSaveCache.mSlotIndexBlock.mCaptureOutputLevel);
        } else {
            if ((u32) (readResult - 2) <= 1) {
                gRequestedKindParam = 7;
            } else {
                gRequestedKindParam = 6;
            }
            gRequestedKind = 11;
            gIsEndFadeBitsActionEnabled = 0;
        }
    }
    gIsEndFadeBitsReleased = 0;
    gIsRequestedObjectCreated = FALSE;
}

BOOL start_may_create_scene(void);  // PORT
Process *CreateMainLoopRequestedObject(void) {
    u16 requestedKind;
    Process *requestedObject;

    if (gIsRequestedObjectCreated != 0 || gRequestedKind == 0x181) {
        return NULL;
    }
    if (!start_may_create_scene()) {  // PORT: start on the map, core/platform/sys_start.cpp
        return NULL;
    }
    requestedKind = gRequestedKind;
    gPreviousKind = gCurrentKind;
    gCurrentKind = requestedKind;
    gSleepFlags &= ~0x40;
    if (requestedKind == 4) {
        gLinkSessionKind = 0;
        gIsEndFadeBitsActionEnabled = 1;
    }
    if (requestedKind == 0x146) {
        UpdateSleepWhileStateThenForward(0x10101);
    }
    requestedObject = CreateObjectOrNullIfEndRequested(gRequestedKind, gRequestedKindParam, 1);
    if (requestedObject == NULL) {
        return NULL;
    }
    gRequestedKind = 0x181;
    gIsRequestedObjectCreated = TRUE;
    return requestedObject;
}

u8 gIsRequestedObjectCreated = TRUE;
u16 gPreviousKind = 0x181;
u16 gCurrentKind = 0x181;
u16 gRequestedKind = 0x181;
u8 gIsObjectRequestLocked;
u8 gIsEndFadeBitsReleased;
u8 gIsEndFadeBitsActionEnabled;
u32 gRequestedKindParam;
ScreenTransitionHolder gScreenTransitionHolder;
