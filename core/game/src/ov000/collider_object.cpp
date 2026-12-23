#include "types.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "ov011/common.h"
#include "main/screen_transition.h"
#include "ov000/tile_contact_find.h"
#include "ov000/world_object.h"

class ColliderObjectStaticInitStub {
public:
    ColliderObjectStaticInitStub();
};

inline ColliderObjectStaticInitStub::ColliderObjectStaticInitStub() {}

static ColliderObjectStaticInitStub sUnk_020c2fd8;

ColliderObject::ColliderObject() {
    mMainTileContact.mLineAttachment = &mMainLineAttachment;
    mMainLineAttachment.InitOwner(this, 0);
    mMainLineAttachment.mTileContact = &mMainTileContact;
    mCarryKind = 0;
    mPushedSideBits = 0;
}

ColliderObject::~ColliderObject() {
    mCollider.RemoveFromColliderList();
}

BOOL ColliderObject::TryPassExecuteGate() {
    mUnk_2c0 = 0;
    if (WorldObject::TryPassExecuteGate() == 0) {
        return FALSE;
    }
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() == 0) {
        return FALSE;
    }
    ClearAttachCandidates(&mMainTileContact);
    mMainLineAttachment.ClearFoundLine();
    mUnk_2c0 = 1;
    return TRUE;
}

void ColliderObject::ProcessExecuteResult(s32 result) {
    if ((u8) (gExecuteBlockedMask & mGroupMask) == 0) {
        mCollider.ResetContactsKeepPrevBits();
        if (mEndRequested == 0) {
            TryAddToParentLists(&mMainTileContact);
            mMainLineAttachment.TryAttachToFoundLine();
        }
    }
    WorldObject::ProcessExecuteResult(result);
}
