#include "main/end_fade_process.h"
#include "main/save_blocks.h"
#include "main/system_init_and_sleep.h"
#include "main/key_history_main_loop.h"
#include "main/random_init_from_ticks.h"
#include "main/kind_overlays.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/wireless_connection_stages.h"
#include "main/text_rendering.h"
#include "main/g3x_init.h"
#include "vram_bank_display_setup.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "registers.h"
#include "autoload_3/end_fade_hook.h"
#include "autoload_3/sound_engine_flags.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/brightness_fade.h"
#include "main/main_oam_entries.h"
#include "main/common.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"

u8 gRequestedObjectLatch = 1;
u16 gRequestedObjectId = 0x181;

#pragma thumb on
EndFadeProcess::EndFadeProcess() {
    mGateBlockFlags |= PROCESS_FLAG_BLOCK_CHILD_EXECUTE;
    mGateBlockFlags |= PROCESS_FLAG_BLOCK_CHILD_DRAW;
}

void ResetDisplayRegistersWrapper(void) {
    ResetDisplayRegisters();
}

void DisableEachVramBankWrapper(void) {
    DisableEachVramBank();
}

void ResetDisplayAndSetupG3xLight(void) {
    ResetDisplayRegistersWrapper();
    G3X_Init();
    GX_SetGraphicsMode(1, 0, 1);
    reg_G3_LIGHT_VECTOR = 0x296a5800;
    reg_G3_LIGHT_COLOR = 0x7fff;
    reg_G3_DIF_AMB = 0x7fff;
    reg_G3_SPE_EMI = 0;
    InitG3xAndG3d(0);
}

BOOL EndFadeProcess::TryPassGateSetFadeResetMusic() {
    gEndFadeProcess = this;
    if (Process::TryPassCreateGate() == 0) {
        return FALSE;
    }
    SetActiveObjectFade(&gObjectFade);
    gActiveEndFade = NULL;
    if (gIsSoundEngineReady != 0) {
        ResetMusicAndJingleState();
    }
    return TRUE;
}

BOOL EndFadeProcess::TryPassCreateGate() {
    if (TryPassGateSetFadeResetMusic() == 0) {
        return FALSE;
    }
    ResetDisplayAndSetupG3xLight();
    mLinkLevelTileIndex = 0x3ff;
    mObjPaletteIndex = 15;
    return TRUE;
}

void EndFadeProcess::ProcessCreateResult(s32 createResult) {
    UploadObjPltt(mLinkLevelTileIndex, mObjPaletteIndex, 0);
    EndOnFailedCreateProcess::ProcessCreateResult(createResult);
}

BOOL EndFadeProcess::TryPassDeleteGate() {
    if (Process::TryPassDeleteGate() == 0) {
        return FALSE;
    }
    if (gIsSoundEngineReady != 0) {
        RemoveAllSoundEntries(&gSoundEntryPool);
    }
    return TRUE;
}

void EndFadeProcess::ProcessDeleteResult(s32 deleteResult) {
    Process *process = this;
    if (deleteResult == 2) {
        gRequestedObjectLatch = 0;
    }
    if (process->mKindNumber == 0x146) {
        SetActiveObjectFade(&gObjectFade);
    }
    if (gIsEndFadeRequested != 0) {
        ResetMenuArchivesAndSound();
        ClearEndFadeRequestAndNotifyHook();
    }
    Process::ProcessDeleteResult(deleteResult);
}

BOOL EndFadeProcess::TryPassExecuteGate() {
    if (this->Process::TryPassExecuteGate() == 0) {
        return FALSE;
    }
    if (gIsEndFadeRequested != 0) {
        if (gActiveEndFade == NULL) {
            gEndFade.mFadeLevel = 0;
            gEndFade.StartFadeOut(16, 0);
            gActiveEndFade = &gEndFade;
        } else if (gEndFade.IsFaded() != 0) {
            u32 connectionState;
            u32 shutDownFlag;
            u32 isConnectionActive;
            RequestObjectIfChangedWithValue(0, 0, 0);
            gObjectFade.StartFadeOut(0, 0);
            this->RequestEnd();
            gEndHook = &gEndResetHook;
            shutDownFlag = 0;
            isConnectionActive = shutDownFlag;
            connectionState = gConnectionState;
            if (connectionState != 0 && connectionState != CONNECTION_STATE_SHUT_DOWN) {
                isConnectionActive = 1;
            }
            if (isConnectionActive != 0 && connectionState != 8) {
                shutDownFlag = 1;
            }
            if (shutDownFlag != 0) {
                ShutDownConnection();
            }
        }
        return FALSE;
    }
    if (gRequestedObjectId != 0x181) {
        if (gLastSetObjectFade->IsFadeClear() != 0) {
            gLastSetObjectFade->StartFadeOut(30, 0);
        } else if (gLastSetObjectFade->IsFaded() != 0) {
            this->RequestEnd();
        }
        return TRUE;
    }
    if ((mGateBlockFlags & PROCESS_FLAG_BLOCK_CHILD_EXECUTE) != 0) {
        if (this->IsAnyChildCreating() == 0) {
            mGateBlockFlags &= ~PROCESS_FLAG_BLOCK_CHILD_EXECUTE;
            mGateBlockFlags &= ~PROCESS_FLAG_BLOCK_CHILD_DRAW;
        } else {
            return FALSE;
        }
    }
    if (gLastSetObjectFade->IsFaded() != 0) {
        gLastSetObjectFade->StartFadeIn(30, 0);
    }
    return TRUE;
}

void EndFadeProcess::ProcessExecuteResult(s32 result) {
    Process::ProcessExecuteResult(result);
}

s32 EndFadeProcess::TryPassDrawGate() {
    if (this->Process::TryPassDrawGate() == 0) {
        return 0;
    }
    DrawLinkLevelTiles(mLinkLevelTileIndex, mObjPaletteIndex, 0);
    return 1;
}

void EndFadeProcess::ProcessDrawResult(s32 result) {
    Process::ProcessDrawResult(result);
}

BOOL RequestObjectIfChanged(u32 objectId, u32 objectArgument) {
    if (objectId != gRequestedObjectId) {
        gRequestedObjectId = objectId;
        gRequestedObjectArgument = objectArgument;
        return TRUE;
    }
    return FALSE;
}

void RequestObjectIfChangedWithValue(u32 objectId, u32 objectArgument, u32 value) {
    if (RequestObjectIfChanged(objectId, objectArgument) != 0) {
        gObjectFade.mIsPositiveBrightness = value;
    }
}

void StartDisplayAndRequestObject(void) {
    if (ConnectionMB_IsMultiBootChild() != 0) {
        gRequestedObjectId = 0x147;
    } else {
        LoadOverlayAndSetHandlers(0);
        InitTextRendering();
        reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
        GX_DispOn();
        reg_GXS_DB_DISPCNT |= 0x10000;
        gRequestedObjectId = 0x148;
    }
    gRequestedObjectLatch = 0;
}

Process *CreateRequestedObjectIfPending(void) {
    u16 requestedObjectId;
    if (gRequestedObjectLatch != 0 || (requestedObjectId = gRequestedObjectId) == 0x181) {
        return NULL;
    }
    if (requestedObjectId == 0) {
        UpdateSleepWhileStateThenForward(0x20100);
    }
    Process *createdObject = CreateObjectOrNullIfEndRequested(gRequestedObjectId, gRequestedObjectArgument, 1);
    if (createdObject != NULL) {
        gRequestedObjectId = 0x181;
        gRequestedObjectLatch = 1;
        return createdObject;
    }
    return NULL;
}

void SetActiveObjectFade(VirtualRoot *fade) {
    BrightnessFade *brightnessFade = (BrightnessFade *) fade;
    if (gLastSetObjectFade != NULL) {
        if (gLastSetObjectFade->IsFadeClear() != 0) {
            brightnessFade->SetFadeClear();
        } else if (gLastSetObjectFade->IsFaded() != 0) {
            brightnessFade->SetFaded();
        }
    }
    gLastSetObjectFade = brightnessFade;
    gActiveObjectFade = brightnessFade;
}

void SetObjectFadeActiveAndStopped(void) {
    SetActiveObjectFade(&gObjectFade);
    gObjectFade.mFadeLevelPerFrame = 0;
}

EndResetHook::EndResetHook() {}

EndResetHook::~EndResetHook() {}

void EndResetHook::NotifyEndFadeRequestCleared() {
    gIsValueTableWriteRequested = 0;
    StopAndResetWindowFade();
    if (gIsSoundEngineReady != 0) {
        SetPlayableSeqCounts();
    }
    SetCaptureOutputFromLevel((u8) gSaveCache.mSlotIndexBlock.mCaptureOutputLevel);
}
#pragma thumb off

inline BrightnessFade::BrightnessFade() {
    mFadeLevel = 0x1000;
    mFadeLevelPerFrame = 0;
}

inline BlendBrightnessFade::BlendBrightnessFade() {
    mIsPositiveBrightness = 0;
}

BlendBrightnessFade gObjectFade;
BrightnessFade gEndFade;
BrightnessFade *gLastSetObjectFade;
Process *gEndFadeProcess;
u32 gRequestedObjectArgument;
EndResetHook gEndResetHook;
