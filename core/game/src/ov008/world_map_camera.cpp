#include "ov008/world_map_camera.h"
#include "main/save_blocks.h"
#include "ov008/world_map.h"
#include "ov008/common.h"
#include "ov008/world_map_scene.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/sound_requests.h"
#include "main/text_reader_and_canvas.h"
#include "ov008/save_slot_scene.h"
#include "ov008/world_select_camera.h"
#include "ov008/world_select_ring.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "fixed12.h"
#include "matrix_4x3_basic_2.h"
#include "geometry_engine_setup.h"
#include "linked_list_ops.h"
#include "model_draw_state.h"
#include "vram_load_2d_graphics.h"
#include "geometry_flush_and_node_opcodes.h"
#include "ov000/camera_process.h"
#include "main/sound_ids.h"

ProcessKind gWorldMapCameraRecord = {CreateWorldMapCamera, 0x142, 2};
s32 gSineByDegree[450] = {
    0,     71,    143,   214,   286,   357,   428,   499,   570,   641,   711,   782,   852,   921,   991,   1060,
    1129,  1198,  1266,  1334,  1401,  1468,  1534,  1600,  1666,  1731,  1796,  1860,  1923,  1986,  2048,  2110,
    2171,  2231,  2290,  2349,  2408,  2465,  2522,  2578,  2633,  2687,  2741,  2793,  2845,  2896,  2946,  2996,
    3044,  3091,  3138,  3183,  3228,  3271,  3314,  3355,  3396,  3435,  3474,  3511,  3547,  3582,  3617,  3650,
    3681,  3712,  3742,  3770,  3798,  3824,  3849,  3873,  3896,  3917,  3937,  3956,  3974,  3991,  4006,  4021,
    4034,  4046,  4056,  4065,  4074,  4080,  4086,  4090,  4094,  4095,  4096,  4095,  4094,  4090,  4086,  4080,
    4074,  4065,  4056,  4046,  4034,  4021,  4006,  3991,  3974,  3956,  3937,  3917,  3896,  3873,  3849,  3824,
    3798,  3770,  3742,  3712,  3681,  3650,  3617,  3582,  3547,  3511,  3474,  3435,  3396,  3355,  3314,  3271,
    3228,  3183,  3138,  3091,  3044,  2996,  2946,  2896,  2845,  2793,  2741,  2687,  2633,  2578,  2522,  2465,
    2408,  2349,  2290,  2231,  2171,  2110,  2048,  1986,  1923,  1860,  1796,  1731,  1666,  1600,  1534,  1468,
    1401,  1334,  1266,  1198,  1129,  1060,  991,   921,   852,   782,   711,   641,   570,   499,   428,   357,
    286,   214,   143,   71,    0,     -71,   -143,  -214,  -286,  -357,  -428,  -499,  -570,  -641,  -711,  -782,
    -852,  -921,  -991,  -1060, -1129, -1198, -1266, -1334, -1401, -1468, -1534, -1600, -1666, -1731, -1796, -1860,
    -1923, -1986, -2048, -2110, -2171, -2231, -2290, -2349, -2408, -2465, -2522, -2578, -2633, -2687, -2741, -2793,
    -2845, -2896, -2946, -2996, -3044, -3091, -3138, -3183, -3228, -3271, -3314, -3355, -3396, -3435, -3474, -3511,
    -3547, -3582, -3617, -3650, -3681, -3712, -3742, -3770, -3798, -3824, -3849, -3873, -3896, -3917, -3937, -3956,
    -3974, -3991, -4006, -4021, -4034, -4046, -4056, -4065, -4074, -4080, -4086, -4090, -4094, -4095, -4096, -4095,
    -4094, -4090, -4086, -4080, -4074, -4065, -4056, -4046, -4034, -4021, -4006, -3991, -3974, -3956, -3937, -3917,
    -3896, -3873, -3849, -3824, -3798, -3770, -3742, -3712, -3681, -3650, -3617, -3582, -3547, -3511, -3474, -3435,
    -3396, -3355, -3314, -3271, -3228, -3183, -3138, -3091, -3044, -2996, -2946, -2896, -2845, -2793, -2741, -2687,
    -2633, -2578, -2522, -2465, -2408, -2349, -2290, -2231, -2171, -2110, -2048, -1986, -1923, -1860, -1796, -1731,
    -1666, -1600, -1534, -1468, -1401, -1334, -1266, -1198, -1129, -1060, -991,  -921,  -852,  -782,  -711,  -641,
    -570,  -499,  -428,  -357,  -286,  -214,  -143,  -71,   0,     71,    143,   214,   286,   357,   428,   499,
    570,   641,   711,   782,   852,   921,   991,   1060,  1129,  1198,  1266,  1334,  1401,  1468,  1534,  1600,
    1666,  1731,  1796,  1860,  1923,  1986,  2048,  2110,  2171,  2231,  2290,  2349,  2408,  2465,  2522,  2578,
    2633,  2687,  2741,  2793,  2845,  2896,  2946,  2996,  3044,  3091,  3138,  3183,  3228,  3271,  3314,  3355,
    3396,  3435,  3474,  3511,  3547,  3582,  3617,  3650,  3681,  3712,  3742,  3770,  3798,  3824,  3849,  3873,
    3896,  3917,  3937,  3956,  3974,  3991,  4006,  4021,  4034,  4046,  4056,  4065,  4074,  4080,  4086,  4090,
    4094,  4095};
s32 gWorldMapCameraShakeDirections[8][2] = {{0, 1}, {1, 1}, {1, 0}, {1, -1}, {0, -1}, {-1, -1}, {-1, 0}, {-1, 1}};

void SetNodeKindFromNode(WorldMap *unusedArgument, s32 nodeIndex) {
    u8 kind = gCurrentNodes[nodeIndex].mKind;
    u32 worldIndex = gSaveCache.mWorldIndex;
    if (nodeIndex == 0) {
        u16 kinokoSetFlag = gSaveCache.mWorldFlags.mWords[worldIndex] & WORLD_FLAG_KINOKO_SET;
        if (kinokoSetFlag != 0) {
            u8 entryFlags = gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][0];
            kind = 0x11;
            switch (entryFlags) {
                case 0:
                    break;
                case 1:
                    kind = 0x12;
                    break;
                case 2:
                    kind = 0x13;
                    break;
            }
        }
    }
    gNodeKind = kind;
}

BOOL LoadWorldMapFiles(void) {
    s32 worldIndex = gSaveCache.mWorldIndex;
    s32 i = 0;
    s32 j = 0;
    for (; i < 16; i++) {
        if (GetWorldFileId(worldIndex, i) != 0) {
            AcquireHeapFileInActiveSlots(GetWorldFileId(worldIndex, i), j);
        }
    }
    AcquireHeapFileInActiveSlots(FILE_MAP_PLAYER_CURSOR_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_MAP_POINT_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_MAP_POINT_NSBTP, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_MAP_DRAGON_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_MAP_DRAGON_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_MAP_DRAGON_NSBTP, 0);
    AcquireHeapFileInActiveSlots(FILE_MAP_WINDOW_NSBMD, 0);
    if (worldIndex == 0) {
        AcquireHeapFileInActiveSlots(FILE_MAP_W1_KINOKO_A_NSBMD, 0);
    } else if (worldIndex == 7) {
        AcquireHeapFileInActiveSlots(FILE_MAP_W8_BRIDGE_NSBMD, 0);
        AcquireHeapFileInActiveSlots(FILE_MAP_W8_BRIDGE_NSBCA, 0);
        AcquireHeapFileInActiveSlots(FILE_MAP_W8_KOPPAC_NSBMD, 0);
        AcquireHeapFileInActiveSlots(FILE_MAP_W8_KOPPAC_NSBCA, 0);
    }
    return TRUE;
}

void CreateBuildingEmitter(WorldMap *worldMap, s32 buildingIndex) {
    Vector emitterPos;
    emitterPos.x = worldMap->mBuildingPos[buildingIndex].x;
    emitterPos.y = worldMap->mBuildingPos[buildingIndex].y;
    emitterPos.z = worldMap->mBuildingPos[buildingIndex].z;
    if (buildingIndex == 3) {
        emitterPos.z = emitterPos.z - 0x2d000;
        s32 callbackWord = 0x2f000;
        CreateEmitterAtWithWord(gBuildingEmitterKinds[buildingIndex], &emitterPos, &callbackWord);
    } else {
        CreateEmitterAt(gBuildingEmitterKinds[buildingIndex], &emitterPos);
    }
}

Process *CreateWorldMapCamera(void) {
    return new WorldMapCamera();
}

s32 WorldMapCamera::TryInitOnCreate() {
    gCameraZoom = 0x1000;
    MTX_Identity43_(&gCameraRotationMatrix);
    mCamUp.x = 0;
    mCamUp.y = 0x1000;
    mCamUp.z = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    mCamTarget.x = 0;
    mCamTarget.y = 0;
    mCamTarget.z = 0;
    mCamPos.x = 0;
    mCamPos.y = 0;
    mCamPos.z = 0x200000;
    mViewIndex = 0;
    s32 worldIndex = gSaveCache.mWorldIndex;
    mViewOffset.y = GetViewOffsetY(worldIndex, mViewIndex);
    mViewOffset.z = GetViewOffsetZ(worldIndex, mViewIndex);
    mViewOffset.x = GetViewOffsetX(worldIndex, mViewIndex);
    mAngleDegrees = GetAngleDegrees(worldIndex, mViewIndex);
    mTargetMinHorizontal = GetTargetMinHorizontal(worldIndex);
    mTargetMaxHorizontal = GetTargetMaxHorizontal(worldIndex);
    mLightDirection.x = GetLightDirectionX(worldIndex);
    mLightDirection.y = GetLightDirectionY(worldIndex);
    mLightDirection.z = GetLightDirectionZ(worldIndex);
    for (s32 i = 0; i < 4; i++) {
        {
            Vector lightDirection(mLightDirection);
            NormalizeAndStoreLightVector(i, &lightDirection);
        }
        gLightColors[i] = 0x7fff;
    }
    NNS_G3dGlbLightVector(0, mLightDirection.x, mLightDirection.y, mLightDirection.z);
    NNS_G3dGlbLightVector(1, mLightDirection.x, mLightDirection.y, mLightDirection.z);
    NNS_G3dGlbLightVector(2, mLightDirection.x, mLightDirection.y, mLightDirection.z);
    NNS_G3dGlbLightVector(3, mLightDirection.x, mLightDirection.y, mLightDirection.z);
    NNS_G3dGlbLightColor(0, 0x7fff);
    NNS_G3dGlbLightColor(1, 0x7fff);
    NNS_G3dGlbLightColor(2, 0x7fff);
    NNS_G3dGlbLightColor(3, 0x7fff);
    NNS_G3dGlbMaterialColorDiffAmb(0x2954, 0x18c6, 0);
    NNS_G3dGlbMaterialColorSpecEmi(0x20a, 0x38c6, 0);
    NNS_G3dGlbPolygonAttr(0, 0, 2, 0, 0x1c, 0x800);
    gSwapBuffersBit0 = 1;
    gSwapBuffersBit1 = 1;
    SetState(WORLD_MAP_CAMERA_STATE_FOLLOW_SCROLL);
    AdvanceOnExecute();
    return 1;
}

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

s32 WorldMapCamera::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3i_LookAt_(GetVectorAsVec3(&mCamPos), GetVectorAsVec3(&mCamUp),
                GetVectorAsVec3(&mCamTarget), 1, &mViewMatrix);
    Vec3 *targetVec = GetVectorAsVec3(&mCamTarget);
    Vec3 *upVec = GetVectorAsVec3(&mCamUp);
    Vec3 *posVec = GetVectorAsVec3(&mCamPos);
    NNS_G3dGlb.mCamPos = *posVec;
    NNS_G3dGlb.mCamUp = *upVec;
    NNS_G3dGlb.mCamTarget = *targetVec;
    G3i_LookAt_(posVec, upVec, targetVec, 0, &NNS_G3dGlb.mCameraMtx);
    NNS_G3dGlb.mFlag = NNS_G3dGlb.mFlag & ~0xe8;
    return CameraProcess::DrawObject();
}

static inline void SetVectorComponentsByPointer(Vector *vector, s32 valueX, s32 valueY, s32 valueZ) {
    vector->x = valueX;
    vector->y = valueY;
    vector->z = valueZ;
}

s32 WorldMapCamera::AdvanceOnExecute() {
    Vector targetPoint;
    Vector cameraTargetPos;
    NNS_G3dGeFlushBuffer();
    AdvanceState();
    s32 clampedHorizontal = mTargetPos.x;
    s32 minHorizontal = mTargetMinHorizontal;
    u8 isScrolling = gIsScrolling;
    if (clampedHorizontal <= minHorizontal) {
        clampedHorizontal = minHorizontal;
        isScrolling = 0;
    } else if (clampedHorizontal >= mTargetMaxHorizontal) {
        clampedHorizontal = mTargetMaxHorizontal;
        isScrolling = 0;
    }
    if (isScrolling != 0) {
        StartSoundIdUnlessRunning(SE_SYS_CAMERA_MOVE, NULL);
    }
    gClampedCameraHorizontal = clampedHorizontal;
    mRotation.mAngleX = mViewOffset.x >> 4;
    s32 scaledViewOffsetZ = MUL_FIXED12_ROUNDED(mViewOffset.z, gViewOffsetZScale);
    cameraTargetPos.x = clampedHorizontal;
    cameraTargetPos.y = mTargetPos.y;
    cameraTargetPos.z = mTargetPos.z + scaledViewOffsetZ;
    WriteRotationMatrixX(&gScratchMatrix, mRotation.mAngleX);
    MTX_MultVec43(&cameraTargetPos, &gScratchMatrix, &cameraTargetPos);
    if ((gCurrentFlags & 4) == 0) {
        if (cameraTargetPos.z < 0) {
            mCamUp.x = 0;
            mCamUp.y = -0x1000;
            mCamUp.z = 0;
        } else {
            mCamUp.x = 0;
            mCamUp.y = 0x1000;
            mCamUp.z = 0;
        }
    }
    targetPoint.x = clampedHorizontal;
    targetPoint.y = mTargetPos.y + mViewOffset.y;
    targetPoint.z = mTargetPos.z;
    cameraTargetPos.x = 0;
    cameraTargetPos.y = 0;
    cameraTargetPos.z = scaledViewOffsetZ;
    WriteRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX);
    MTX_MultVec43(&cameraTargetPos, &gScratchMatrix, &cameraTargetPos);
    gCameraRotationMatrix = gScratchMatrix;
    cameraTargetPos += targetPoint;
    Vector shakeOffset;
    s32 cameraShakeAmount = gCameraShakeAmount;
    if (cameraShakeAmount != 0) {
        u32 i = AdvanceRandomAndSetCaller();
        i = ((i & 0x7fff) << 3) >> 15;
        shakeOffset.x = cameraShakeAmount * gWorldMapCameraShakeDirections[i][0];
        shakeOffset.y = cameraShakeAmount * gWorldMapCameraShakeDirections[i][1];
        shakeOffset.z = 0;
        MTX_MultVec43(&shakeOffset, &gScratchMatrix, &shakeOffset);
        targetPoint += shakeOffset;
        cameraTargetPos += shakeOffset;
    }
    SetVectorComponentsByPointer(&mCamTarget, targetPoint.x, targetPoint.y, targetPoint.z);
    SetVectorComponentsByPointer(&mCamPos, cameraTargetPos.x, cameraTargetPos.y, cameraTargetPos.z);
    s32 degrees = mAngleDegrees >> 12;
    s32 shiftedDegrees = (degrees + 90) % 360;
    LoadOrWriteMatrix44(gSineByDegree[degrees], gSineByDegree[shiftedDegrees], 0x1555, 0x1000, 0x800000, 0x1000, 1,
                        NULL);
    LoadOrWriteMatrix44(gSineByDegree[degrees], gSineByDegree[shiftedDegrees], 0x1555, 0x1000, 0x800000, 0x1000, 0,
                        &NNS_G3dGlb.mProjMtx);
    NNS_G3dGlb.mFlag = NNS_G3dGlb.mFlag & ~0x50;
    return 1;
}

void WorldMapCamera::NopHandler() {}

void WorldMapCamera::AdvanceFollowScrollTarget() {
    if (mViewIndex != 0) {
        return;
    }
    mTargetPos.x = gCameraTargetPos.x;
    mTargetPos.y = gCameraTargetPos.y;
    mTargetPos.z = gCameraTargetPos.z;
}

void WorldMapCamera::EnterToggleViewState() {
    mViewIndex = mViewIndex ^ 1;
    if (mViewIndex != 0) {
        StartSoundId(SE_SYS_ZOOM_OUT, NULL);
    } else {
        StartSoundId(SE_SYS_ZOOM_IN, NULL);
    }
    mEaseFrames = 0;
}

void WorldMapCamera::AdvanceEaseToView() {
    Vector targetValues;
    s32 world = gSaveCache.mWorldIndex;
    targetValues.y = GetViewOffsetY(world, mViewIndex);
    targetValues.z = GetViewOffsetZ(world, mViewIndex);
    targetValues.x = GetViewOffsetX(world, mViewIndex);
    s32 offsetRemaining = mViewOffset.ApproachTarget(&targetValues, 0x200, 0x100000, 0x200);
    s32 angleRemaining =
        ApproachTargetValueByFraction(&mAngleDegrees, GetAngleDegrees(world, mViewIndex), 0x200, 0x1000, 0x1000);
    if (mViewIndex != 0) {
        targetValues.x = 0;
        targetValues.y = 0;
        targetValues.z = 0;
    } else {
        targetValues.x = gCameraTargetPos.x;
        targetValues.y = gCameraTargetPos.y;
        targetValues.z = gCameraTargetPos.z;
    }
    s32 targetRemaining = mTargetPos.ApproachTarget(&targetValues, 0x200, 0x100000, 0x200);
    mEaseFrames = mEaseFrames + 1;
    if (offsetRemaining == 0 && angleRemaining == 0 && targetRemaining == 0) {
        gIsMapHandlersEnabled = 1;
        SetState(WORLD_MAP_CAMERA_STATE_FOLLOW_SCROLL);
    }
}

void WorldMapCamera::SetState(s32 state) {
    mState = state;
    mStateFunc = gWorldMapCameraStateAdvanceFuncs[state];
    mEnterPending = 1;
}

void WorldMapCamera::AdvanceState() {
    if (mEnterPending != 0) {
        (this->*gWorldMapCameraStateEnterFuncs[mState])();
        mEnterPending = 0;
    }
    (this->*mStateFunc)();
}

void (WorldMapCamera::*gWorldMapCameraStateEnterFuncs[])() = {&WorldMapCamera::NopHandler,
                                                              &WorldMapCamera::EnterToggleViewState};
void (WorldMapCamera::*gWorldMapCameraStateAdvanceFuncs[])() = {&WorldMapCamera::AdvanceFollowScrollTarget,
                                                                &WorldMapCamera::AdvanceEaseToView};
