#include "main/save_blocks.h"
#include "main/second_startup_screen.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/screen_transition.h"
#include "main/archive_slots.h"
#include "main/sound_requests.h"
#include "main/slot_players.h"
#include "parent_start_and_heap_forwarding.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/screen_transition_process.h"
#include "main/connection_callback_queue.h"

s8 gRegionCode = REGION_CODE_U;

void DisableEachBank(void) {
    GX_DisableBankForLCDC();
    GX_DisableBankForBG();
    GX_DisableBankForOBJ();
    GX_DisableBankForARM7();
    GX_DisableBankForTex();
    GX_DisableBankForTexPltt();
    GX_DisableBankForClearImage();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_DisableBankForSubBG();
    GX_DisableBankForSubOBJ();
    GX_DisableBankForSubBGExtPltt();
    GX_DisableBankForSubOBJExtPltt();
}

void RequestObjectAndFadeOut(u32 objectId, u32 objectArgument) {
    if (gIsObjectRequestLocked != 0) {
        return;
    }
    gRequestedKind = objectId;
    gSleepFlags |= 0x40;
    gRequestedKindParam = objectArgument;
    gScreenTransitionHolder.mScreenTransition.RequestFadeOutBothSlots();
}

void RequestSaveResetSceneAndClearFlag(u32 objectArgument) {
    gIsEndFadeBitsActionEnabled = 0;
    RequestObjectAndFadeOut(PROCESS_KIND_SAVE_RESET_SCENE, objectArgument);
}

void EndOnFailedCreateProcess::ProcessCreateResult(s32 createResult) {
    if (createResult == 1) {
        this->RequestEnd();
    }
    this->Process::ProcessCreateResult(createResult);
}

Process *CreateChildOrNullIfEndRequested(u16 objectId, Process *parentProcess, u32 creationParam, u32 category) {
    Process *childProcess = CreateChildProcessOfKind(objectId, parentProcess, creationParam, category);
    if (childProcess->mEndRequested != 0) {
        return NULL;
    }
    return childProcess;
}

Process *CreateObjectOrNullIfEndRequested(u32 objectId, u32 objectArgument, u32 category) {
    Process *rootProcess =
        ((Process * (*) (u32, u32, u32)) CreateRootProcessOfKind)(objectId, objectArgument, category);
    if (rootProcess->mEndRequested != 0) {
        return NULL;
    }
    return rootProcess;
}

void NopAfterLoadFonts(void) {}
