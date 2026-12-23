#include "ov010/content_object.h"
#include "ov010/content_block.h"
#include "ov010/content_object_value_tables.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "types.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/bumping_block.h"
#include "autoload_3/scratch_matrix.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "ov010/common.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "main/display_and_geometry_init.h"

static inline BOOL IsLinkSessionActive() {
    return gLinkSessionKind != 0;
}

static inline BOOL IsSlotPlayerGroupObject(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

static inline BOOL IsInReactiveObjectGroup(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
}

AnimatedModelObject::AnimatedModelObject() {}

AnimatedModelObject::~AnimatedModelObject() {}

void AnimatedModelObject::NotifyBeforeDraw() {}

void AnimatedModelObject::RefreshNodePositionsAfterDraw() {}

s32 AnimatedModelObject::DrawObject() {
    Vector drawPos(mPos);
    Rotation drawAngles = mRotation;
    if (mReflectTimer != 0) {
        drawAngles.mAngleY = mDrawAngleY;
    }
    NotifyBeforeDraw();
    if (mAlpha != 0xff) {
        NNS_G3dMdlSetMdlAlphaAll(mModel.mModelResource, mAlpha);
    }
    drawPos.x = drawPos.x + mDrawOffset.mX;
    drawPos.y = drawPos.y + mDrawOffset.mY;
    this->RefreshDrawScale();
    CallWrapPositionFunc(&drawPos, &drawAngles, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawAngles.mAngleY);
    if (mRotationOffset.mY == 0) {
        ConcatRotationMatrixX(&gScratchMatrix, drawAngles.mAngleX);
    } else {
        ConcatTranslationMatrix(&gScratchMatrix, 0, mRotationOffset.mY, 0);
        ConcatRotationMatrixX(&gScratchMatrix, drawAngles.mAngleX);
        ConcatTranslationMatrix(&gScratchMatrix, 0, -mRotationOffset.mY, 0);
    }
    ConcatRotationMatrixZ(&gScratchMatrix, drawAngles.mAngleZ);
    mModel.mDrawMatrix = gScratchMatrix;
    if (mIsFogEnabled != 0) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(mModel.mModelResource, 1);
        mModel.DrawWithScale(&mDrawScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(mModel.mModelResource, 0);
    } else {
        mModel.DrawWithScale(&mDrawScale);
    }
    RefreshNodePositionsAfterDraw();
    return 1;
}

void AnimatedModelObject::AdvanceVisualsAfterMove() {
    mModel.mFrameIndexCounter.AdvanceFrame();
}
