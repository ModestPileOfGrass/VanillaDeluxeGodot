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
#include "heap_block_free_and_resize.h"

static inline BOOL IsScaleStateValueEqual(s32 value, s32 expected) {
    return value == expected;
}

BOOL LoadNinePartQuadFilesWrapper(void) {
    LoadNinePartQuadFiles();
    return TRUE;
}

BOOL NinePartQuadObject::TryCreateModelsOrLocateTexture() {
    return mNinePartQuad.TryLocateAllTextures();
}

s32 NinePartQuadObject::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    mPendingReactions = 1;
    mPos.z = 0;
    return 1;
}

void NinePartQuadObject::SetupSizeFromUnits(s32 lengthUnits, s32 heightUnits) {
    mNinePartQuad.SetupSize(lengthUnits - 2, heightUnits - 1, 0);
}

// PORT: inline and always written, because other files define an inline copy too.
__attribute__((used)) inline NinePartQuadObject::~NinePartQuadObject() {}
