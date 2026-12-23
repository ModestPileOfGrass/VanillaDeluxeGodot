#include "ov010/horizontal_quad_mover.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/slot_shakes.h"
#include "ov010/common.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_player_value_tables.h"
#include "ov000/tile_contact_find.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "ov010/horizontal_mover.h"
#include "ov010/vertical_mover.h"
#include "ov010/koopa_troopa.h"
#include "ov000/tile_contact.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov000/common.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "background_pointer_getters.h"
#include "geometry_flush_and_node_opcodes.h"

static inline BOOL IsValueEqual(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL IsScaleStateValueEqual(s32 value, s32 expected) {
    return value == expected;
}

void BoundedNinePartQuadObject::NopDraw() {}

void BoundedNinePartQuadObject::FlushAndDraw() {
    Vector drawPos(mPos);
    drawPos.x = drawPos.x + mHalfLength;
    drawPos.x = drawPos.x & -0x1000;
    drawPos.y = drawPos.y & -0x1000;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    DrawNinePartQuad(&mNinePartQuad, &drawPos);
}

s32 BoundedNinePartQuadObject::TryInitOnCreate() {
    if (NinePartQuadObject::TryInitOnCreate() == 0) {
        return 0;
    }
    mDrawFunc = &BoundedNinePartQuadObject::FlushAndDraw;
    u32 params = mCreationParam;
    u32 lengthUnits = (params & 7) + 1;
    if (lengthUnits < 2) {
        lengthUnits = 2;
    }
    s32 heightUnits = 1 << ((params & 0x3000) >> 12);
    SetupSizeFromUnits(lengthUnits, heightUnits);
    s32 length = lengthUnits << 16;
    s32 halfLength = length >> 1;
    mHalfLength = halfLength;
    mPos.y = mPos.y - (heightUnits << 15);
    mCenterOffset.x = halfLength;
    mCenterOffset.y = 0;
    mCenterOffset.z = 0;
    mBounds.InitWithBounds(this, 0x1000, heightUnits << 15, length - 0x2000, 0x1000 - (heightUnits << 15),
                           VerticalMover::ResolveTopContact, (BoundsContactFn) VerticalMover::ResolveUndersideContact,
                           (BoundsContactFn) VerticalMover::ResolveSideContact, 0, 0xff, 0);
    mBounds.AddToList();
    return 1;
}

inline NinePartQuadObject::~NinePartQuadObject() {}

BOOL BoundedNinePartQuadObject::AdvanceNormalState() {
    mBounds.RefreshBounds();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 BoundedNinePartQuadObject::DrawObject() {
    (this->*mDrawFunc)();
    return 1;
}

s32 BoundedNinePartQuadObject::Release() {
    mBounds.RemoveFromList();
    return 1;
}

// PORT: inline and always written, because other files define an inline copy too.
__attribute__((used)) inline BoundedNinePartQuadObject::~BoundedNinePartQuadObject() {}
