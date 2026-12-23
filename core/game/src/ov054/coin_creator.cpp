#include "ov054/coin_creator.h"
#include "main/smoothed_value.h"
#include "main/sound_requests.h"
#include "ov054/common.h"
#include "ov000/reactive_object.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "ov054/view_top_object_creator.h"
#include "ov054/flag_tile_rect.h"
#include "ov054/entrance_collider.h"
#include "func_step.h"

ProcessKindRecord gCoinCreatorRecord = {{CreateCoinCreator, 0x5c, 0x77}, 0};

CoinCreatorFn gCoinCreatorFuncEntry = &CoinCreator::AdvanceCreateCoins;

Process *CreateCoinCreator(void) {
    return new CoinCreator;
}

BOOL CoinCreator::SetCurrentFunc(CoinCreatorFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void CoinCreator::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gCoinCreatorFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL CoinCreator::AdvanceCreateCoins() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mUsesGlobalCount != 0) {
            if (gSeqVariables[0] > 0) {
                mIsActive = 1;
            }
            if (mIsActive != 0) {
                Vector globalCountCoinPos(mPos.x, mPos.y, 0);
                CreateWithStartValues(PROCESS_KIND_COIN, 0xb, &globalCountCoinPos, NULL, NULL, NULL);
                if (mCountRemaining != 0) {
                    mCountRemaining = mCountRemaining - 1;
                }
                if (mCountRemaining == 0) {
                    mIsActive = 0;
                    mCountRemaining = mReloadCount;
                }
            }
        } else {
            if (mFlagHandles != 0) {
                if ((mFlagMask & gFlags) != 0) {
                    mIsActive = 1;
                }
            }
            if (mIsActive != 0) {
                Vector flagCoinPos(mPos.x, mPos.y, 0);
                CreateWithStartValues(PROCESS_KIND_COIN, (mObjectParam << 4) | 4, &flagCoinPos, NULL, NULL, NULL);
                if (mCountRemaining != 0) {
                    mCountRemaining = mCountRemaining - 1;
                }
                if (mCountRemaining == 0) {
                    RequestEndAndAdjustEntry(1);
                }
            }
        }
    }
    return TRUE;
}

s32 CoinCreator::TryInitOnCreate() {
    u32 packedParams = mCreationParam;
    mUsesGlobalCount = (packedParams >> 28) & 0xf;
    if (mUsesGlobalCount == 0 && gCreationFlagHandles.mFlagHandles != 0) {
        if ((gCreationFlagMask & gFlags) != 0) {
            return 0;
        }
    }
    mCountRemaining = packedParams & 0xff;
    if (mCountRemaining == 0) {
        mCountRemaining = 1;
    }
    mReloadCount = mCountRemaining;
    mObjectParam = (packedParams >> 8) & 0xf;
    mIsActive = 0;
    mPendingReactions = 1;
    mVisible = 0;
    SetCurrentFunc(&gCoinCreatorFuncEntry);
    return 1;
}

BOOL CoinCreator::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}
