#include "ov009/orthographic_camera.h"
#include "ov009/title_menu.h"
#include "main/sound_requests.h"
#include "ov009/s_logo.h"
#include "ov009/s_hana.h"
#include "ov009/title_bird.h"
#include "ov009/title_character.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/save_blocks.h"
#include "main/text_reader_and_canvas.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/textured_strip.h"
#include "ov009/common.h"
#include "registers.h"
#include "autoload_3/bg_scroll_affine_state.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/touch_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "autoload_2/process_create_delete.h"
#include "main/display_and_geometry_init.h"
#include "ov000/tile_contact_find.h"
#include "geometry_engine_setup.h"
#include "model_draw_state.h"
#include "geometry_flush_and_node_opcodes.h"
#include "ov000/camera_process.h"

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

static inline void NormalizeVector(Vector &v) {
    v.Normalize();
}

static inline void NormalizeAndStoreLightVectorCopy(s32 index, const Vector &v) {
    Vector x(v.x, v.y, v.z);
    NormalizeAndStoreLightVector(index, &x);
}

ProcessKind gOrthographicCameraRecord = {CreateOrthographicCamera, PROCESS_KIND_ORTHOGRAPHIC_CAMERA, 3};

Process *CreateOrthographicCamera(void) {
    return new OrthographicCamera();
}

s32 OrthographicCamera::TryInitOnCreate() {
    gCameraZoom = 0x1000;
    MTX_Identity43_(&gCameraRotationMatrix);
    mCamUp.x = 0;
    mCamUp.y = 0x1000;
    mCamUp.z = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    Vector lightVector(0, -0x1000, -0x1000);
    NormalizeVector(lightVector);
    for (s32 i = 0; i < 4; i++) {
        NormalizeAndStoreLightVectorCopy(i, lightVector);
        gLightColors[i] = 0x7fff;
    }
    NNS_G3dGlbLightVector(0, lightVector.x, lightVector.y, lightVector.z);
    NNS_G3dGlbLightColor(0, 0x7fff);
    NNS_G3dGlbMaterialColorDiffAmb(0x2954, 0x18c6, 0);
    NNS_G3dGlbMaterialColorSpecEmi(0x20a, 0x38c6, 0);
    NNS_G3dGlbPolygonAttr(0, 0, 2, 0, 0x1c, 0x800);
    gSwapBuffersBit0 = 1;
    gSwapBuffersBit1 = 0;
    s32 alignedViewTop = gViewTop[0] & ~0xfff;
    mCamTarget = Vector(gViewLeft[0] & ~0xfff, -(alignedViewTop + gViewHeight[0]), 0);
    SetOrthoProjection(gViewHeight[0], 0, 0, gViewWidth[0]);
    AdvanceOnExecute();
    return TRUE;
}

s32 OrthographicCamera::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3i_LookAt_(GetVectorAsVec3(&mCamPos), GetVectorAsVec3(&mCamUp),
                GetVectorAsVec3(&mCamTarget), 1, &mViewMatrix);
    Vec3 *camTarget = GetVectorAsVec3(&mCamTarget);
    Vec3 *camUp = GetVectorAsVec3(&mCamUp);
    Vec3 *camPos = GetVectorAsVec3(&mCamPos);
    NNS_G3dGlb.mCamPos = *camPos;
    NNS_G3dGlb.mCamUp = *camUp;
    NNS_G3dGlb.mCamTarget = *camTarget;
    G3i_LookAt_(camPos, camUp, camTarget, 0, &NNS_G3dGlb.mCameraMtx);
    NNS_G3dGlb.mFlag = NNS_G3dGlb.mFlag & ~0xe8;
    return CameraProcess::DrawObject();
}

s32 OrthographicCamera::AdvanceOnExecute() {
    NNS_G3dGeFlushBuffer();
    Vector newCamPos;
    newCamPos.x = 0;
    newCamPos.y = 0;
    newCamPos.z = 0x400000;
    Vector &camTarget = mCamTarget;
    newCamPos.x = newCamPos.x + camTarget.x;
    newCamPos.y = newCamPos.y + camTarget.y;
    newCamPos.z = newCamPos.z + camTarget.z;
    mCamPos.SetComponents(newCamPos.x, newCamPos.y, newCamPos.z);
    return TRUE;
}

void OrthographicCamera::SetOrthoProjection(s32 top, s32 bottom, s32 left, s32 right) {
    G3i_OrthoW_(top, bottom, left, right, 0x1000, 0x800000, 0x80000, 1, NULL);
    G3i_OrthoW_(top, bottom, left, right, 0x1000, 0x800000, 0x80000, 0, &NNS_G3dGlb.mProjMtx);
    NNS_G3dGlb.mFlag = NNS_G3dGlb.mFlag & ~0x50;
}
