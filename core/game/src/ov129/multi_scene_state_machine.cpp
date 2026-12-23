#include "types.h"
#include "main/connection_callback_queue.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "ov129/multi_scene_state_machine.h"
#include "ov129/common.h"
#include "ov129/live_scene.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/archive_slots.h"
#include "main/minigames_text_screen.h"
#include "main/common.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "vram_load_2d_graphics.h"
#include "vram_bank_display_setup_4.h"
#include "timing.h"

s32 gFirstKindX = 0x80;
s32 gFirstKindY = 0x60;
s32 gSecondKindX = 0x80;
s32 gSecondKindY = 0x60;
s32 gTimerKindX = 0x80;
s32 gTimerKindY = 0x58;
s32 gThirdKindX = 0x80;
s32 gThirdKindY = 0x60;
s32 gUnreadSetWithKindCoordsReset = 0x2f;
s32 gKindLayer = -1;
s32 gSeqStartedLatch;

void ResetKindCoordsAndLayer(void) {
    gFirstKindX = 128;
    gFirstKindY = 96;
    gSecondKindX = 128;
    gSecondKindY = 96;
    gTimerKindX = gSecondKindX;
    gTimerKindY = 88;
    gThirdKindX = 128;
    gThirdKindY = 96;
    gUnreadSetWithKindCoordsReset = 47;
    gKindLayer = -1;
    gIsPressEnabled = 1;
}

MultiSceneStateMachine::MultiSceneStateMachine() {
    mState = -1;
    mTimer = 0;
    mStopped = 0;
    mIsSyncBitSet = 0;
}

void MultiSceneStateMachine::StartState(s32 state) {
    static MultiSceneStateMachineFn enterFuncs[25] = {&MultiSceneStateMachine::EnterFadeInThenFinish,
                                                      &MultiSceneStateMachine::EnterSetFlagByteThenMaskKind,
                                                      &MultiSceneStateMachine::EnterSetAllBitsByteThenMaskKind,
                                                      &MultiSceneStateMachine::EnterKindThenFinishAfterTimer,
                                                      &MultiSceneStateMachine::EnterTimerThenFadeOut,
                                                      &MultiSceneStateMachine::EnterSetFlagByteWithSoundAndKind,
                                                      &MultiSceneStateMachine::EnterSetStateByteWithSoundAndKind,
                                                      &MultiSceneStateMachine::EnterSetStateByteWithSoundAndKind,
                                                      &MultiSceneStateMachine::EnterSetStateByteWithSoundAndKind,
                                                      &MultiSceneStateMachine::EnterSetFlagByteThenMaskKinds,
                                                      &MultiSceneStateMachine::EnterSetAllBitsByteThenMaskKinds,
                                                      &MultiSceneStateMachine::EnterSetAllBitsByteThenMaskKinds2,
                                                      &MultiSceneStateMachine::EnterKindWithSoundThenStoreBytes,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskKinds,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskKinds,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskKinds,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskKinds,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskKinds2,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskKinds2,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskKinds2,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskKinds2,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskSoundKind,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskSoundKind,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskSoundKind,
                                                      &MultiSceneStateMachine::EnterSetStateByteThenMaskSoundKind};
    mState = state;
    mEnterFunc = enterFuncs[mState];
    mIsSyncBitSet = 0;
    mSceneAllowsFinishLatch = 0;
    mDrawFunc = 0;
    if (mEnterFunc == 0) {
        return;
    }
    (this->*mEnterFunc)();
}

void MultiSceneStateMachine::AdvanceTimerAndHandlerFunc() {
    if (mState == -1) {
        return;
    }
    ApproachTargetValue(&mTimer, 0, 1);
    if (mHandlerFunc == 0) {
        return;
    }
    (this->*mHandlerFunc)();
}

void MultiSceneStateMachine::DrawByDrawFunc() {
    if (mState == -1) {
        return;
    }
    if (mDrawFunc == 0) {
        return;
    }
    (this->*mDrawFunc)();
}

s32 MultiSceneStateMachine::DoAllPlayersHaveSyncBit() {
    return DoesAllHaveSyncBitWrapper(0);
}

s32 MultiSceneStateMachine::SetSyncBitAndDoAllPlayersHaveIt() {
    mIsSyncBitSet = 1;
    SetOwnSyncBitWrapper(0);
    return DoAllPlayersHaveSyncBit();
}

void MultiSceneStateMachine::ClearSyncBit() {
    mIsSyncBitSet = 0;
    ClearOwnSyncBitWrapper(0);
}

BOOL MultiSceneStateMachine::DoAllPlayersHaveFlag() {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            if ((GetParticipantByte(i, mReservedByte.mReservedByteIndex) & 64) == 0) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

void MultiSceneStateMachine::SetReservedByte(s8 value) {
    SetByte(mReservedByte.mReservedByteIndex, (u8) value);
}

void MultiSceneStateMachine::ClearReservedByte() {
    SetByte(mReservedByte.mReservedByteIndex, 0);
}

void MultiSceneStateMachine::EnterFadeInThenFinish() {
    mTimer = 15;
    mHandlerFunc = &MultiSceneStateMachine::AdvanceFadeInThenFinish;
}

void MultiSceneStateMachine::AdvanceFadeInThenFinish() {
    LiveScene *liveScene = gLiveScene;
    if (DoAllPlayersHaveSyncBit() != 0) {
        gLastSetObjectFade->StartFadeIn(30, 0);
        RemoveButtonsOfKind(47);
        liveScene->ResetWithStartCode(mState);
        mTimer = 0;
        mState = -1;
        mStopped = 0;
        ClearSyncBit();
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (TryLatchSceneAllowsFinish() == 0) {
        return;
    }
    if (SetSyncBitAndDoAllPlayersHaveIt() == 0) {
        return;
    }
    gLastSetObjectFade->StartFadeIn(30, 0);
    RemoveButtonsOfKind(47);
    liveScene->ResetWithStartCode(mState);
    mTimer = 0;
    mState = -1;
    mStopped = 0;
    ClearSyncBit();
}

void MultiSceneStateMachine::EnterSetFlagByteThenMaskKind() {
    SetReservedByte(64);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceMaskKindThenSoundByOwnByte;
}

void MultiSceneStateMachine::EnterSetAllBitsByteThenMaskKind() {
    SetReservedByte(67);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceMaskKindThenSoundByOwnByte;
}

void MultiSceneStateMachine::EnterKindThenFinishAfterTimer() {
    mTimer = 2 * FRAMES_PER_SECOND;
    OpenButton(12, gTimerKindX, gTimerKindY, gKindLayer, -1, 0);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceFinishAfterTimer;
}

void MultiSceneStateMachine::AdvanceFinishAfterTimer() {
    LiveScene *liveScene = gLiveScene;
    if (DoAllPlayersHaveSyncBit() != 0) {
        RemoveButtonsOfKind(47);
        liveScene->ResetWithStartCode(mState);
        mTimer = 0;
        mState = -1;
        mStopped = 0;
        ClearSyncBit();
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (TryLatchSceneAllowsFinish() == 0) {
        return;
    }
    if (SetSyncBitAndDoAllPlayersHaveIt() == 0) {
        return;
    }
    RemoveButtonsOfKind(47);
    liveScene->ResetWithStartCode(mState);
    mTimer = 0;
    mState = -1;
    mStopped = 0;
    ClearSyncBit();
}

void MultiSceneStateMachine::EnterTimerThenFadeOut() {
    mTimer = 15;
    mHandlerFunc = &MultiSceneStateMachine::AdvanceFadeOutThenFinish;
}

void MultiSceneStateMachine::AdvanceFadeOutThenFinish() {
    LiveScene *liveScene = gLiveScene;
    if (gLastSetObjectFade->IsFaded() != 0) {
        if (TryLatchSceneAllowsFinish() == 0) {
            return;
        }
        gLastSetObjectFade->StartFadeIn(30, 0);
        RemoveButtonsOfKind(47);
        liveScene->ResetWithStartCode(mState);
        mTimer = 0;
        mState = -1;
        mStopped = 0;
        ClearSyncBit();
        return;
    }
    if (DoAllPlayersHaveSyncBit() != 0) {
        if (gLastSetObjectFade->IsFading() != 0) {
            return;
        }
        gLastSetObjectFade->StartFadeOut(30, 0);
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (TryLatchSceneAllowsFinish() == 0) {
        return;
    }
    if (SetSyncBitAndDoAllPlayersHaveIt() == 0) {
        return;
    }
    if (gLastSetObjectFade->IsFading() != 0) {
        return;
    }
    gLastSetObjectFade->StartFadeOut(30, 0);
}

void MultiSceneStateMachine::EnterSetFlagByteWithSoundAndKind() {
    SetReservedByte(64);
    gSeqStartedLatch = 1;
    StartJingle(23);
    OpenButton(9, gFirstKindX, gFirstKindY, gKindLayer, -1, 15);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceStartTimerOnAllFlags;
}

void MultiSceneStateMachine::EnterSetStateByteWithSoundAndKind() {
    SetReservedByte(mState + 59);
    gSeqStartedLatch = 1;
    StartJingle(25);
    OpenButton(10, gSecondKindX, gSecondKindY, gKindLayer, -1, 15);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceStartTimerOnAllFlags;
}

void MultiSceneStateMachine::AdvanceStartTimerOnAllFlags() {
    if (DoAllPlayersHaveFlag() == 0) {
        return;
    }
    mTimer = 6;
    mHandlerFunc = &MultiSceneStateMachine::AdvanceTimerToStoreBytes;
}

void MultiSceneStateMachine::EnterSetFlagByteThenMaskKinds() {
    SetReservedByte(64);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceMaskSoundAndKindsByOwnByte;
}

void MultiSceneStateMachine::EnterSetAllBitsByteThenMaskKinds() {
    SetReservedByte(67);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceMaskSoundAndKindsByOwnByte;
}

void MultiSceneStateMachine::EnterKindWithSoundThenStoreBytes() {
    mTimer = 2 * FRAMES_PER_SECOND;
    OpenButton(12, gTimerKindX, gTimerKindY, gKindLayer, -1, 0);
    gSeqStartedLatch = 1;
    StartJingle(24);
    SetByte(mReservedByte.mReservedByteIndex, 67);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceStoreBytesThenFinish;
}

void MultiSceneStateMachine::EnterSetStateByteThenMaskKinds() {
    SetReservedByte(mState + 51);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceMaskSoundAndKindsByOwnByte;
}

void MultiSceneStateMachine::EnterSetStateByteThenMaskKinds2() {
    SetReservedByte(mState + 47);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceMaskSoundAndKindsByOwnByte2;
}

void MultiSceneStateMachine::EnterSetStateByteThenMaskSoundKind() {
    SetReservedByte(mState + 43);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceMaskSoundByOwnByteThenKind;
}

void MultiSceneStateMachine::EnterSetAllBitsByteThenMaskKinds2() {
    SetReservedByte(67);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceMaskSoundAndKindsByOwnByte2;
}

void MultiSceneStateMachine::AdvanceMaskSoundAndKindsByOwnByte2() {
    s32 playerMask;
    s32 playerIndex;
    if (DoAllPlayersHaveFlag() == 0) {
        return;
    }
    playerMask = 0;
    for (playerIndex = 0; playerIndex < 4; playerIndex++) {
        if (gParticipantFlags[playerIndex] & 2) {
            if (GetParticipantByte(playerIndex, mReservedByte.mReservedByteIndex) == 64) {
                playerMask |= 1 << playerIndex;
            }
        }
    }
    mTimer = 6;
    gShownPlayerMask = playerMask;
    if (GetParticipantByte(gOwnParticipantIndex, mReservedByte.mReservedByteIndex) == 64) {
        gSeqStartedLatch = 1;
        StartJingle(23);
        OpenButton(9, gFirstKindX, gFirstKindY, 0, -1, 15);
    } else {
        gSeqStartedLatch = 1;
        StartJingle(25);
        OpenButton(TOUCH_BUTTON_KIND_PLAYER_ENTRIES, gThirdKindX, gThirdKindY, 1, -1, 0);
        OpenButton(10, gSecondKindX, gSecondKindY, 0, -1, 15);
    }
    mHandlerFunc = &MultiSceneStateMachine::AdvanceTimerToStoreBytes;
}

void MultiSceneStateMachine::AdvanceMaskSoundAndKindsByOwnByte() {
    s32 playerMask;
    s32 playerIndex;
    if (DoAllPlayersHaveFlag() == 0) {
        return;
    }
    playerMask = 0;
    for (playerIndex = 0; playerIndex < 4; playerIndex++) {
        if (gParticipantFlags[playerIndex] & 2) {
            if (GetParticipantByte(playerIndex, mReservedByte.mReservedByteIndex) == 64) {
                playerMask |= 1 << playerIndex;
            }
        }
    }
    mTimer = 6;
    gShownPlayerMask = playerMask;
    if (GetParticipantByte(gOwnParticipantIndex, mReservedByte.mReservedByteIndex) == 64) {
        gSeqStartedLatch = 1;
        StartJingle(23);
        OpenButton(9, gFirstKindX, gFirstKindY, 0, -1, 15);
    } else {
        gSeqStartedLatch = 1;
        StartJingle(25);
        OpenButton(TOUCH_BUTTON_KIND_PLAYER_ENTRIES, gThirdKindX, gThirdKindY, 1, -1, 0);
        OpenButton(10, gSecondKindX, gSecondKindY, 0, -1, 15);
    }
    mHandlerFunc = &MultiSceneStateMachine::AdvanceTimerToStoreBytes;
}

void MultiSceneStateMachine::AdvanceMaskSoundByOwnByteThenKind() {
    s32 playerMask;
    s32 playerIndex;
    if (DoAllPlayersHaveFlag() == 0) {
        return;
    }
    playerMask = 0;
    for (playerIndex = 0; playerIndex < 4; playerIndex++) {
        if (gParticipantFlags[playerIndex] & 2) {
            if (GetParticipantByte(playerIndex, mReservedByte.mReservedByteIndex) == 64) {
                playerMask |= 1 << playerIndex;
            }
        }
    }
    mTimer = 6;
    gShownPlayerMask = playerMask;
    if (GetParticipantByte(gOwnParticipantIndex, mReservedByte.mReservedByteIndex) == 64) {
        gSeqStartedLatch = 1;
        StartJingle(23);
    } else {
        gSeqStartedLatch = 1;
        StartJingle(25);
    }
    OpenButton(TOUCH_BUTTON_KIND_PLAYER_ENTRIES, gFirstKindX, gFirstKindY, 1, -1, 0);
    mHandlerFunc = &MultiSceneStateMachine::AdvanceTimerToStoreBytes;
}

void MultiSceneStateMachine::AdvanceTimerToStoreBytes() {
    if (mTimer != 0) {
        return;
    }
    mTimer = 2 * FRAMES_PER_SECOND;
    mHandlerFunc = &MultiSceneStateMachine::AdvanceStoreBytesThenFinish;
}

void MultiSceneStateMachine::AdvanceMaskKindThenSoundByOwnByte() {
    s32 playerMask;
    s32 playerIndex;
    if (DoAllPlayersHaveFlag() == 0) {
        return;
    }
    playerMask = 0;
    for (playerIndex = 0; playerIndex < 4; playerIndex++) {
        if (gParticipantFlags[playerIndex] & 2) {
            if (GetParticipantByte(playerIndex, mReservedByte.mReservedByteIndex) == 64) {
                playerMask |= 1 << playerIndex;
            }
        }
    }
    mTimer = 6;
    gShownPlayerMask = playerMask;
    OpenButton(TOUCH_BUTTON_KIND_PLAYER_ENTRIES, gThirdKindX, gThirdKindY, gKindLayer, -1, 0);
    if (GetParticipantByte(gOwnParticipantIndex, mReservedByte.mReservedByteIndex) == 64) {
        StartSound2(NCS_SE_MGM_CASINO_WIN);
    } else {
        StartSound2(NCS_SE_MGM_CASINO_BAD);
    }
    mHandlerFunc = &MultiSceneStateMachine::AdvanceTimerToFinishAndClearByte;
}

void MultiSceneStateMachine::AdvanceTimerToFinishAndClearByte() {
    if (mTimer != 0) {
        return;
    }
    mTimer = 2 * FRAMES_PER_SECOND;
    mHandlerFunc = &MultiSceneStateMachine::AdvanceFinishAfterTimerClearByte;
}

void MultiSceneStateMachine::AdvanceStoreBytesThenFinish() {
    LiveScene *liveScene = gLiveScene;
    s32 i;
    if (DoAllPlayersHaveSyncBit() != 0) {
        for (i = 0; i < 4; i++) {
            if (gParticipantFlags[i] & 2) {
                StorePlayerRankOrLast(i, GetParticipantByte(i, mReservedByte.mReservedByteIndex) & ~64);
            }
        }
        liveScene->func_v29();
        StopSeqsOfFivePlayers(FRAMES_PER_SECOND);
        mTimer = 0;
        mState = -1;
        mStopped = 0;
        ClearReservedByte();
        ClearSyncBit();
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (liveScene == NULL) {
        return;
    }
    if (TryLatchSceneAllowsFinish() == 0) {
        return;
    }
    if (mDrawFunc == 0) {
        mDrawFunc = &MultiSceneStateMachine::DrawAlternatingEntryIfSyncBitNotSet;
    }
    if (TryGetChangedDownTouchIndex(NULL) == 0) {
        return;
    }
    if (TryLatchSceneAllowsFinish() == 0) {
        return;
    }
    if (mIsSyncBitSet == 0) {
        StartSound(NCS_SE_SYS_TITLE_BUTTON);
    }
    if (SetSyncBitAndDoAllPlayersHaveIt() == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            StorePlayerRankOrLast(i, GetParticipantByte(i, mReservedByte.mReservedByteIndex) & ~64);
        }
    }
    liveScene->func_v29();
    StopSeqsOfFivePlayers(FRAMES_PER_SECOND);
    mTimer = 0;
    mState = -1;
    mStopped = 0;
    ClearReservedByte();
    ClearSyncBit();
}

void MultiSceneStateMachine::AdvanceFinishAfterTimerClearByte() {
    LiveScene *liveScene = gLiveScene;
    if (DoAllPlayersHaveSyncBit() != 0) {
        RemoveButtonsOfKind(47);
        liveScene->ResetWithStartCode(mState);
        mTimer = 0;
        mState = -1;
        mStopped = 0;
        ClearReservedByte();
        ClearSyncBit();
        return;
    }
    if (mTimer != 0) {
        return;
    }
    if (TryLatchSceneAllowsFinish() == 0) {
        return;
    }
    if (SetSyncBitAndDoAllPlayersHaveIt() == 0) {
        return;
    }
    RemoveButtonsOfKind(47);
    liveScene->ResetWithStartCode(mState);
    mTimer = 0;
    mState = -1;
    mStopped = 0;
    ClearReservedByte();
    ClearSyncBit();
}

BOOL MultiSceneStateMachine::TryLatchSceneAllowsFinish() {
    if (mSceneAllowsFinishLatch == 0) {
        if (gLiveScene != NULL) {
            if (gLiveScene->TryAllowSceneFinish(mState) != 0) {
                mSceneAllowsFinishLatch = 1;
                return TRUE;
            }
        }
        return FALSE;
    }
    return TRUE;
}

void MultiSceneStateMachine::DrawAlternatingEntryIfSyncBitNotSet() {
    if (gLiveScene == NULL) {
        return;
    }
    if (mIsSyncBitSet != 0) {
        return;
    }
    gLiveScene->DrawAlternatingEntry(224, 160);
}

void SetKindLayer(s32 kindLayer) {
    gKindLayer = kindLayer;
}

void SetupCaptureForSubBgBanks(void) {
    reg_GX_POWCNT |= 0x8000;
    GX_ResetBankForSubOBJ();
    GX_SetBankForSubBG(4);
    GX_SetBankForLCDC(8);
    reg_GX_DISPCAPCNT = 0x80330010;
    gSubDispcntFlags &= ~16;
    gSubDispcntFlags |= 4;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | (gSubDispcntFlags << 8);
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x4284;
    reg_G2S_DB_BG2CNT &= ~3;
    reg_G2S_DB_BG2CNT &= ~0x40;
}

void SetupCaptureForSubObjBanks(void) {
    reg_GX_POWCNT &= ~0x8000;
    GX_ResetBankForSubBG();
    GX_SetBankForSubOBJ(8);
    GX_SetBankForLCDC(4);
    reg_GX_DISPCAPCNT = 0x80360010;
    GXS_SetGraphicsMode(5);
    gSubDispcntFlags |= 16;
    gSubDispcntFlags &= ~4;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | (gSubDispcntFlags << 8);
}

void InitSubOamGrid(void) {
    s32 colLeft;
    s32 clearIndex;
    s32 rowTop;
    s32 entryIndex = 0;
    s32 tileRow;
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0x60 | 0x20;
    for (clearIndex = 0; clearIndex < 128; clearIndex++) {
        gSubOamCopy[clearIndex].mPositionAndFlags = 0;
        gSubOamCopy[clearIndex].mTileAndMatrixBits = 0;
    }

    rowTop = 0;
    tileRow = 0;
    do {
        s32 tileColumn;
        colLeft = 0;
        tileColumn = 0;
        do {
            gSubOamCopy[entryIndex].mPositionAndFlags = rowTop & 255 | 0xc0000c00 | (colLeft & 0x1ff) << 16;
            gSubOamCopy[entryIndex].mTileBits = tileColumn + ((u32) tileRow << 5) | TILE_BITS_PALETTE_MASK;
            colLeft += 64;
            tileColumn = tileColumn + 8;
            entryIndex++;
        } while (colLeft < 256);
        rowTop += 64;
        tileRow += 8;
    } while (rowTop < 192);
    FlushCacheRangeOrAll(gSubOamCopy, 1024);
    GXS_LoadOAM(gSubOamCopy, 0, 1024);
}
