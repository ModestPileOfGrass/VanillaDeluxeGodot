#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "ov010/common.h"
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
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov000/camera_process.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/hanging_strip.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/rect_records.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "matrix_4x3_basic_2.h"
#include "geometry_engine_setup.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_vector_math_3.h"
#include "ov000/course_scene.h"

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

ProcessKind gCourseCameraRecord = {CreateCourseCamera, 0x13c, 0x0};
s32 gUnreadCameraInitFirst;
s32 gUnreadCameraInitSecond;
CameraLevelParams gCameraLevelParams[4] = {{0x25555, 0x15000, -0xf00, 0x38},
                                           {0x25555, 0x15000, -0xf00, 0x38},
                                           {0x2e555, 0x1c000, -0xf00, 0x2e},
                                           {0x2e555, 0x1c000, -0xf00, 0x2e}};
void (CourseCamera::*gCameraStateEnterFuncs[2])() = {&CourseCamera::NopHandler, &CourseCamera::EnterFollowState};
void (CourseCamera::*gCameraStateAdvanceFuncs[2])() = {&CourseCamera::AdvanceViewState,
                                                       &CourseCamera::AdvanceFollowState};

Process *CreateCourseCamera(void) {
    return new CourseCamera();
}

void ApplyRectLightingIfCurrentSlot(u32 slotIndex) {
    if (slotIndex != gCurrentSlot) {
        return;
    }
    ApplyRectLighting(GetObjectBySlot(slotIndex)->mContainingRectId);
}

void ApplyRectLighting(u32 rectId) {
    SetLightAndMaterialFromTable(GetRectLightTableIndex(rectId));
}

s32 CourseCamera::TryInitOnCreate() {
    gCameraZoom = 0x1000;
    MTX_Identity43_(&gCameraRotationMatrix);
    mCamUp.x = 0;
    mCamUp.y = 0x1000;
    mCamUp.z = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    gUnreadCameraInitFirst = 0;
    gUnreadCameraInitSecond = 0;
    NNS_G3dGlbPolygonAttr(0, 0, 2, 0, 0x1c, 0x800);
    SetState(0);
    gSwapBuffersBit0 = 1;
    gSwapBuffersBit1 = 0;
    AdvanceOnExecute();
    return 1;
}

s32 CourseCamera::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3i_LookAt_(GetVectorAsVec3(&mCamPos), GetVectorAsVec3(&mCamUp),
                GetVectorAsVec3(&mCamTarget), 1, &mViewMatrix);
    Vec3 *cameraTarget = GetVectorAsVec3(&mCamTarget);
    Vec3 *cameraUp = GetVectorAsVec3(&mCamUp);
    Vec3 *cameraPos = GetVectorAsVec3(&mCamPos);
    NNS_G3dGlb.mCamPos = *cameraPos;
    NNS_G3dGlb.mCamUp = *cameraUp;
    NNS_G3dGlb.mCamTarget = *cameraTarget;
    G3i_LookAt_(cameraPos, cameraUp, cameraTarget, 0, &NNS_G3dGlb.mCameraMtx);
    NNS_G3dGlb.mFlag = NNS_G3dGlb.mFlag & ~0xe8;
    return CameraProcess::DrawObject();
}

s32 CourseCamera::AdvanceOnExecute() {
    NNS_G3dGeFlushBuffer();
    gCurrentViewLeft = gViewLeft[gCurrentSlot];
    AdvanceState();
    return 1;
}

void CourseCamera::NopHandler() {}

void CourseCamera::AdvanceViewState() {
    s32 slot = gCurrentSlot;
    s32 viewWidth = gViewWidth[slot];
    s32 viewHeight = gViewHeight[slot];
    s32 focusVertical = gViewTop[slot];
    focusVertical = (focusVertical + 0xfff) & -0x1000;
    s32 viewLeft = gViewLeft[slot];
    s32 alignedLeft = (viewLeft + 0xfff) & -0x1000;
    focusVertical = -(viewHeight + focusVertical);
    Vector focus = ComputeWrappedPosition(alignedLeft, focusVertical, 0);
    mCamTarget.SetComponents(focus.x, focus.y, focus.z);
    Vector offset;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0x400000;
    offset.x = offset.x + focus.x;
    offset.y = offset.y + focus.y;
    offset.z = offset.z + focus.z;
    mCamPos.SetComponents(offset.x, offset.y, offset.z);
    SetOrthoProjection(viewHeight, 0, 0, viewWidth, gZoom[slot]);
}

void CourseCamera::EnterFollowState() {
    SlotPlayer *player = GetCurrentSlotObject();
    s32 scaleLevel = player->ComputeScaleLevel();
    mHalfWidth = gViewWidth[gCurrentSlot] >> 1;
    mGoalHalfWidth = gCameraLevelParams[scaleLevel].mHalfWidth;
    mFocusPos.x = gViewLeft[gCurrentSlot];
    mFocusPos.y = gViewTop[gCurrentSlot];
    mFocusPos.x = mFocusPos.x + mHalfWidth;
    mFocusPos.y = mFocusPos.y + (mHalfWidth * 3) / 4;
    mFocusPos.y = -mFocusPos.y;
    mFocusPos.z = player->mPos.z;
    mTiltAngle = 0;
}

void CourseCamera::AdvanceFollowState() {
    SlotPlayer *player = GetCurrentSlotObject();
    s32 scaleLevel = player->ComputeScaleLevel();
    if ((gCourseEndFlags & 0x2000) == 0) {
        Vector followPos;
        Vector *playerPosPtr = &player->mPos;
        followPos.x = playerPosPtr->x;
        followPos.y = playerPosPtr->y;
        followPos.z = playerPosPtr->z;
        s16 tiltTarget = gCameraLevelParams[scaleLevel].mTiltAngle;
        followPos.y = followPos.y + (gCameraLevelParams[scaleLevel].mHeightOffset - 0x1000);
        mFocusPos.ApproachTarget(&followPos, 0x110, 0x1000000, 0x100);
        ApproachTargetValueByFraction(&mHalfWidth, mGoalHalfWidth, 0x110, 0x1000000, 0x100);
        if ((gCourseEndFlags & 0x200) != 0) {
            ApproachTargetAngle((s16 *) &mTiltAngle, tiltTarget, 0x100);
        }
    }
    Vector focus = ComputeWrappedPosition(mFocusPos.x, mFocusPos.y, mFocusPos.z);
    mCamTarget.SetComponents(focus.x, focus.y, focus.z);
    Vector offset;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0x400000;
    mRotation.mAngleX = mTiltAngle;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    WriteRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    MTX_MultVec43(&offset, &gScratchMatrix, &offset);
    gCameraRotationMatrix = gScratchMatrix;
    offset.x = offset.x + focus.x;
    offset.y = offset.y + focus.y;
    offset.z = offset.z + focus.z;
    mCamPos.SetComponents(offset.x, offset.y, offset.z);
    s32 halfHeight = (mHalfWidth * 3) / 4;
    s32 halfWidth = mHalfWidth;
    SetOrthoProjection(halfHeight, -halfHeight, -halfWidth, halfWidth, FX_Div(halfWidth, 0x80000));
}

void CourseCamera::SetState(s32 state) {
    mState = state;
    mStateFunc = gCameraStateAdvanceFuncs[state];
    mEnterPending = 1;
}

void CourseCamera::AdvanceState() {
    if (mEnterPending != 0) {
        (this->*gCameraStateEnterFuncs[mState])();
        mEnterPending = 0;
    }
    (this->*mStateFunc)();
}

Vector CourseCamera::ComputeWrappedPosition(s32 horizontal, s32 vertical, s32 depth) {
    Vector wrapped;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) != 0) {
        wrapped.x = horizontal & gWrapMask;
        if (gWrapLevel == 2) {
            s32 wrapSize = gSlotRectLeftRightFixed[gCurrentSlot][1];
            if (wrapped.x < wrapSize / 2) {
                wrapped.x = wrapped.x + wrapSize;
            }
        }
        wrapped.y = vertical;
        wrapped.z = 0;
        gWrapLimit = wrapped.x - gSlotRectLeftRightFixed[gCurrentSlot][1] / 2;
    } else {
        wrapped.x = horizontal;
        wrapped.y = vertical;
        wrapped.z = depth;
    }
    return wrapped;
}

void CourseCamera::SetOrthoProjection(s32 top, s32 bottom, s32 left, s32 right, s32 zoom) {
    G3i_OrthoW_(top, bottom, left, right, 0x1000, 0x800000, 0x80000, 1, NULL);
    G3i_OrthoW_(top, bottom, left, right, 0x1000, 0x800000, 0x80000, 0, &NNS_G3dGlb.mProjMtx);
    NNS_G3dGlb.mFlag = NNS_G3dGlb.mFlag & ~0x50;
    gCameraZoom = zoom;
}
