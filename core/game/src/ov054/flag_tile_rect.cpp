#include "ov054/flag_tile_rect.h"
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
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "ov054/view_top_object_creator.h"
#include "ov054/coin_creator.h"
#include "ov054/entrance_collider.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gFlagTileRectRecord = {{CreateFlagTileRect, 0xce, 0x78}, 0};

const u16 gFlagTileRectTileValues[6] = {0x84, 2, 0x10, 0x81, 0x14, 0};

FlagTileRectFn gFlagTileRectTrackFlagFuncEntry = &FlagTileRect::AdvanceTrackFlag;

Process *CreateFlagTileRect(void) {
    return new FlagTileRect;
}

BOOL FlagTileRect::SetCurrentFunc(FlagTileRectFn *newFuncEntry) {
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

void FlagTileRect::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gFlagTileRectTrackFlagFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void FlagTileRect::RefreshTiles(s32 useTableValue, s32 skipEffects) {
    Vector emitterPosition;
    u16 tileValue;
    u16 i;
    u16 tileY;
    u16 startTileX;
    u16 tileX;
    u16 cellEnabled;
    u16 rowStartEnabled;
    tileX = (mPos.x >> 12) & 0xfff0;
    tileY = (-(mPos.y >> 12)) & 0xfff0;
    startTileX = tileX;
    cellEnabled = 1;
    rowStartEnabled = cellEnabled;
    if (mPattern == 2) {
        cellEnabled = 0;
        rowStartEnabled = cellEnabled;
    }
    if (useTableValue != 0) {
        tileValue = gFlagTileRectTileValues[mTileIndex];
    } else {
        tileValue = 0;
    }
    for (i = 0; i < mRowCount; i++) {
        u16 j;
        for (j = 0; j < mColumnCount; j++) {
            if (cellEnabled != 0) {
                gTileMapView->WriteTileValueFromTable(tileX, tileY, tileValue, 0);
                if (skipEffects == 0) {
                    if (useTableValue == 0) {
                        if (mTileIndex != 2) {
                            u16 breakVariant = 0;
                            if (mTileIndex == 4) {
                                breakVariant = 2;
                            }
                            if (mTileIndex == 3) {
                                breakVariant = 1;
                            }
                            AddBreakTransientAndScore(tileX << 12, (-tileY) << 12, 2, 1, 0, 3, breakVariant);
                        }
                    } else {
                        emitterPosition.y = (-(tileY + 8)) << 12;
                        emitterPosition.x = (tileX + 8) << 12;
                        emitterPosition.z = mPos.z;
                        if (mTileIndex != 2) {
                            IsInFlaggedTileOrBelowLimit(emitterPosition.x, emitterPosition.y, NULL, -1);
                            CreateEmitterAt(0x76, &emitterPosition);
                            CreateEmitterAt(0x77, &emitterPosition);
                            CreateEmitterAt(0x78, &emitterPosition);
                        }
                        StartSoundId(SE_EMY_KAME_KERU, &emitterPosition);
                    }
                }
            }
            if (mPattern != 0) {
                cellEnabled = cellEnabled ^ 1;
            }
            tileX = tileX + 0x10;
        }
        if (mPattern != 0) {
            cellEnabled = rowStartEnabled ^ 1;
            rowStartEnabled = cellEnabled;
        }
        tileY = tileY + 0x10;
        tileX = startTileX;
    }
}

BOOL FlagTileRect::AdvanceTrackFlag() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        u64 maskedFlagBits = mFlagMask & gFlags;
        if (mIsInverted == 0) {
            if (maskedFlagBits != mPrevFlagBits) {
                if (maskedFlagBits != 0) {
                    RefreshTiles(0, 0);
                    mIsFilled = 1;
                } else {
                    RefreshTiles(1, 0);
                    mIsFilled = 0;
                }
                mPrevFlagBits = maskedFlagBits;
                if (mEndsAfterChange != 0) {
                    this->RequestEnd();
                }
            }
        } else {
            if (maskedFlagBits != mPrevFlagBits) {
                if (maskedFlagBits != 0) {
                    RefreshTiles(1, 0);
                    mIsFilled = 1;
                } else {
                    RefreshTiles(0, 0);
                    mIsFilled = 0;
                }
                mPrevFlagBits = maskedFlagBits;
                if (mEndsAfterChange != 0) {
                    this->RequestEnd();
                }
            }
        }
    }
    return TRUE;
}

s32 FlagTileRect::TryInitOnCreate() {
    u32 packedFields = mCreationParam;
    mRowCount = packedFields & 0xf;
    mColumnCount = (packedFields >> 4) & 0xf;
    mTileIndex = (packedFields >> 12) & 0xf;
    mPattern = (packedFields >> 16) & 0xf;
    mEndsAfterChange = (packedFields >> 28) & 0xf;
    mIsFilled = 0;
    mPendingReactions = 1;
    if (mColumnCount == 0) {
        mColumnCount = mColumnCount + 1;
    }
    if (mRowCount == 0) {
        mRowCount = mRowCount + 1;
    }
    mIsInverted = (packedFields >> 8) & 0xf;
    mPrevFlagBits = gCreationFlagMask & gFlags;
    if (mPrevFlagBits != 0) {
        if (mIsInverted == 0) {
            RefreshTiles(0, 1);
        } else {
            RefreshTiles(1, 1);
            mIsFilled = 1;
        }
        if (mEndsAfterChange != 0) {
            return 0;
        }
    }
    SetCurrentFunc(&gFlagTileRectTrackFlagFuncEntry);
    return 1;
}

BOOL FlagTileRect::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    if (mIsFilled == 0) {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}
