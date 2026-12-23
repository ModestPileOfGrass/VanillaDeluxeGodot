#pragma once

#include "ov010/slot_player.h"
#include "types.h"
#include "main/course_table.h"
#include "main/save_blocks.h"
#include "fixed12.h"
#include "main/common.h"
#include "ov010/course_camera.h"

static inline BOOL IsActionFuncEqual(SlotPlayer *slotPlayer, const SlotPlayerFn &a) {
    return slotPlayer->mActionFunc == a;
}

static inline BOOL IsDefaultActionCurrent(SlotPlayer *slotPlayer) {
    return IsActionFuncEqual(slotPlayer, &SlotPlayer::AdvanceDefaultAction);
}
