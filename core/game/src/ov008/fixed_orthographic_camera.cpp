#include "ov008/fixed_orthographic_camera.h"
#include "ov008/staffroll_scene.h"
#include "ov008/line_glyphs.h"
#include "ov008/staffroll_files_and_textures.h"
#include "ov008/staffroll_queued_uploads.h"
#include "types.h"
#include "main/second_startup_screen.h"
#include "main/sound_requests.h"
#include "autoload_2/process_create_delete.h"
#include "main/touch_record.h"
#include "main/display_and_geometry_init.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_attachment.h"
#include "main/textured_strip.h"
#include "ov008/save_slot_scene.h"
#include "ov008/common.h"
#include "ov008/world_select_camera.h"
#include "geometry_engine_setup.h"
#include "model_draw_state.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_arctangent.h"
#include "ov000/camera_process.h"

const s32 gGlyphThirdSoundIds[7] = {0x15b, 0x15e, 0x16a, 0x163, 0x167, 0x177, 0x178};
const s32 gGlyphFirstSoundIds[26] = {0x34,  0x35,  0x39,  0x6e,  0x6f,  0x70,  0xf5,  0xfa,  0x128,
                                     0x103, 0x123, 0x10b, 0x166, 0x14f, 0x149, 0x152, 0x153, 0x168,
                                     0x16c, 0x171, 0x172, 0x17b, 0x17c, 0x1a9, 0x1ab, 0x1ad};
const s32 gGlyphSecondSoundIds[22] = {0x36,  0x37,  0x3b,  0x3c,  0x3d,  0x77,  0xf6,  0xfc,  0xff,  0x10a, 0x101,
                                      0x102, 0x104, 0x109, 0x10d, 0x10e, 0x10f, 0x110, 0x170, 0x174, 0x13a, 0x13e};

void DrawGlyphsIfStateInRange(void) {
    s32 state = gSubScreenState;
    if (state < 2) {
        return;
    }
    if (state > 5) {
        return;
    }
    DrawGlyphs();
}

BOOL IsFlyOffStageNonZero(void) {
    return gFlyOffStage != 0;
}

void SetSubBlendFadeRequested(void) {
    gIsSubBlendFadeRequested = 1;
}

void AdvanceTouchRipples(void) {
    u8 touchIndex = gTouchRecordIndex;
    BOOL isDownWithSecondByteSet = FALSE;
    if (gTouchRecords[touchIndex].mDown != 0) {
        isDownWithSecondByteSet = gTouchRecords[touchIndex].mDownChanged != 0;
    }
    if (isDownWithSecondByteSet) {
        s32 rippleIndex = GetInactiveRippleIndex();
        u8 touchIndexNow = gTouchRecordIndex;
        u8 pointX = gTouchRecords[touchIndexNow].mX;
        u8 pointY = gTouchRecords[touchIndexNow].mY;
        if (rippleIndex != -1) {
            gTouchRipples[rippleIndex].StartAtPoint(pointX, pointY);
        } else {
            StartSoundAtPoint(pointX, pointY, 0x148);
        }
    }
    AdvanceRippleRadii();
    for (s32 i = 0; i < 6; i++) {
        if (gGlyphLines[i].mLineState != 0) {
            AdvanceLineGlyphRipples(i);
        }
    }
    AdvanceRippleBlinkTimers();
}

void AdvanceRippleBlinkTimers(void) {
    for (s32 i = 0; i < 4; i++) {
        gTouchRipples[i].AdvanceBlinkTimer();
    }
}

BOOL IsGlyphBlinkOnInAnyRipple(s32 glyphIndex) {
    BOOL isBlinkOn = FALSE;
    for (s32 i = 0; i < 4; i++) {
        isBlinkOn = isBlinkOn | gTouchRipples[i].IsGlyphBlinkOn(glyphIndex);
    }
    return isBlinkOn;
}

void AdvanceRippleRadii(void) {
    for (s32 i = 0; i < 4; i++) {
        gTouchRipples[i].AdvanceRadius();
    }
}

void AdvanceLineGlyphRipples(s32 lineIndex) {
    s32 glyphIndex = gGlyphLines[(u32) lineIndex].mFirstGlyphIndex;
    if (glyphIndex > gGlyphLines[lineIndex].mLastGlyphIndex) {
        return;
    }
    u8 *reachTimer = gGlyphReachTimers + glyphIndex;
    GlyphLine *line = &gGlyphLines[lineIndex];
    do {
        ApplyRipplesToGlyph(glyphIndex);
        gGlyphRippleOffsetX[glyphIndex] = 0;
        gGlyphRippleOffsetY[glyphIndex] = 0;
        s32 i;
        s32 *displacements = gRippleGlyphDisplacements[0];
        u16 *angles = gRippleGlyphAngles[0];
        s32 *speeds = gRippleGlyphSpeeds[0];
        for (i = 0; i < 4; displacements += 0x80, angles += 0x80, speeds += 0x80, i++) {
            if (displacements[glyphIndex] == 0 && speeds[glyphIndex] == 0) {
                continue;
            }
            if (displacements[glyphIndex] >= -0x100 && displacements[glyphIndex] <= 0x100 &&
                speeds[glyphIndex] >= -32 && speeds[glyphIndex] <= 32) {
                displacements[glyphIndex] = 0;
                speeds[glyphIndex] = 0;
                continue;
            }
            displacements[glyphIndex] = displacements[glyphIndex] + speeds[glyphIndex];
            speeds[glyphIndex] = speeds[glyphIndex] * 15 >> 4;
            speeds[glyphIndex] = speeds[glyphIndex] - (displacements[glyphIndex] >> 5);
            gGlyphRippleOffsetX[glyphIndex] =
                gGlyphRippleOffsetX[glyphIndex] +
                (displacements[glyphIndex] * FX_SinCosTable_[(angles[glyphIndex] >> 4 << 1) + 1] >> 12);
            gGlyphRippleOffsetY[glyphIndex] =
                gGlyphRippleOffsetY[glyphIndex] +
                (displacements[glyphIndex] * FX_SinCosTable_[angles[glyphIndex] >> 4 << 1] >> 12);
        }

        glyphIndex++;
        if (*reachTimer != 0) {
            *reachTimer = *reachTimer - 1;
        }
        reachTimer++;
    } while (glyphIndex <= line->mLastGlyphIndex);
}

void ApplyRipplesToGlyph(s32 glyphIndex) {
    BOOL isPositionRead = FALSE;
    s32 glyphX;
    s32 glyphY;
    for (s32 i = 0; i < 4; i++) {
        if (gTouchRipples[i].IsActive() != 0 && gTouchRipples[i].IsGlyphReached((u32) glyphIndex) == 0) {
            if (isPositionRead == 0) {
                glyphX = gGlyphHomeX[glyphIndex];
                glyphY = gGlyphHomeY[glyphIndex];
                isPositionRead = TRUE;
            }
            gRippleGlyphSpeeds[i][glyphIndex] = gTouchRipples[i].ReachGlyphAndGetSpeed(glyphX, glyphY, glyphIndex, i);
        }
    }
}

void CombineLineIntoAllReachedMasks(s32 lineIndex) {
    for (s32 i = 0; i < 4; i++) {
        gTouchRipples[i].CombineLineGlyphsIntoReachedMask(lineIndex);
    }
}

s32 GetInactiveRippleIndex(void) {
    for (s32 i = 0; i < 4; i++) {
        if (gTouchRipples[i].IsInactive() != 0) {
            return i;
        }
    }
    return -1;
}

TouchRipple::TouchRipple() {}

TouchRipple::~TouchRipple() {}

void TouchRipple::ResetState() {
    mRadius = 8;
    mIsActive = 0;
    for (s32 i = 0; i < 4; i++) {
        mReachedMask[i] = 0;
    }
    mNearestGlyphIndex = -1;
}

void TouchRipple::CombineLineGlyphsIntoReachedMask(s32 lineIndex) {
    s32 glyphIndex = gGlyphLines[lineIndex].mFirstGlyphIndex;
    s32 lastGlyphIndex = gGlyphLines[lineIndex].mLastGlyphIndex;
    s32 bitIndex = glyphIndex & 31;
    s32 wordIndex = glyphIndex >> 5 & 3;
    if (glyphIndex > lastGlyphIndex) {
        return;
    }
    GlyphLine *line = &gGlyphLines[(s64) lineIndex];
    do {
        mReachedMask[wordIndex] = mReachedMask[wordIndex] | 1 << bitIndex;
        glyphIndex++;
        bitIndex++;
        if (bitIndex >= 32) {
            bitIndex = 0;
            wordIndex++;
        }
    } while (glyphIndex <= line->mLastGlyphIndex);
}

void TouchRipple::AdvanceRadius() {
    if (mIsActive != 1) {
        return;
    }
    mRadius = mRadius + 2;
    if (mRadius >= 0x100) {
        ResetState();
        return;
    }
    mRadiusSquared = mRadius * mRadius;
    mGlyphSpeed = (0x100 - mRadius) * 3;
}

void TouchRipple::AdvanceBlinkTimer() {
    if (mIsActive != 1) {
        return;
    }
    if (mNearestGlyphIndex == -1) {
        return;
    }
    if (mBlinkTimer > 0) {
        mBlinkTimer = mBlinkTimer - 1;
    }
}

BOOL TouchRipple::IsGlyphBlinkOn(s32 glyphIndex) {
    if (mIsActive != 1) {
        return FALSE;
    }
    if (mNearestGlyphIndex != glyphIndex) {
        return FALSE;
    }
    s32 remainder = mBlinkTimer;
    while (remainder > 12) {
        remainder = remainder - 12;
    }
    return remainder > 6;
}

BOOL TouchRipple::IsInactive() {
    return mIsActive == 0;
}

BOOL TouchRipple::IsActive() {
    return mIsActive == 1;
}

void TouchRipple::StartAtPoint(s32 pointX, s32 pointY) {
    ResetState();
    mIsActive = 1;
    mCenterX = pointX;
    mCenterY = pointY;
    mRadius = 0;
    mRadiusSquared = 0;
    mGlyphSpeed = 0;
    mNearestGlyphIndex = GetNearestGlyphIndex(pointX, pointY);
    if (mNearestGlyphIndex >= 0) {
        mBlinkTimer = 0x42;
    }
    StartSoundAtPoint(pointX, pointY, ComputeNearestGlyphSoundId());
}

BOOL TouchRipple::IsGlyphReached(s32 glyphIndex) {
    if ((mReachedMask[(glyphIndex >> 5) & 3] & (1 << (glyphIndex & 31))) == 0) {
        return FALSE;
    }
    return TRUE;
}

s32 TouchRipple::ReachGlyphAndGetSpeed(s32 glyphX, s32 glyphY, s32 glyphIndex, s32 rippleIndex) {
    s32 centerY = mCenterY;
    s32 centerX = mCenterX;
    s32 dx = glyphX - centerX;
    s32 dy = glyphY - centerY;
    s32 distanceSquared = dx * dx + dy * dy;
    if (mRadiusSquared < distanceSquared) {
        return 0;
    }
    CombineGlyphIntoReachedMask(glyphIndex);
    if (gGlyphOffsetX[glyphIndex] != 0 || gGlyphOffsetY[glyphIndex] != 0) {
        return 0;
    }
    gGlyphReachTimers[glyphIndex] = 24;
    if (distanceSquared == 0) {
        return 0;
    }
    gRippleGlyphAngles[rippleIndex][glyphIndex] = FX_Atan2Idx(dy, dx);
    return mGlyphSpeed;
}

void TouchRipple::CombineGlyphIntoReachedMask(s32 glyphIndex) {
    s32 wordIndex = (glyphIndex >> 5) & 3;
    mReachedMask[wordIndex] = mReachedMask[wordIndex] | (1 << (glyphIndex & 31));
}

s32 TouchRipple::GetNearestGlyphIndex(s32 pointX, s32 pointY) {
    s32 nearestIndex = -1;
    s32 nearestDistanceSquared = 0x40;
    GlyphLine *line = gGlyphLines;
    for (s32 i = 0; i < 6; i++, line++) {
        if (line->mLineState == 0) {
            continue;
        }
        s32 j = line->mFirstGlyphIndex;
        s32 lastGlyphIndex = line->mLastGlyphIndex;
        for (; j <= lastGlyphIndex; j++) {
            if (gGlyphOffsetX[j] != 0 || gGlyphOffsetY[j] != 0) {
                continue;
            }
            s32 dx = gGlyphHomeX[j] + 8 - pointX;
            s32 dy = gGlyphHomeY[j] + 8 - pointY;
            s32 distanceSquared = dx * dx + dy * dy;
            if (distanceSquared < nearestDistanceSquared) {
                nearestDistanceSquared = distanceSquared;
                nearestIndex = j;
            }
        }
    }
    return nearestIndex;
}

s32 TouchRipple::ComputeNearestGlyphSoundId() {
    s32 glyphIndex = mNearestGlyphIndex;
    if (glyphIndex < 0) {
        return 0x148;
    }
    u8 glyphByte = gGlyphLineBytes[glyphIndex];
    if (glyphByte <= 25) {
        return gGlyphFirstSoundIds[(u8) (glyphByte - 0)];
    }
    if (glyphByte >= 26 && glyphByte <= 51) {
        return gGlyphFirstSoundIds[(u8) (glyphByte - 26)];
    }
    if (glyphByte >= 52 && glyphByte <= 73) {
        return gGlyphSecondSoundIds[(u8) (glyphByte - 52)];
    }
    if (glyphByte >= 75 && glyphByte <= 96) {
        return gGlyphSecondSoundIds[(u8) (glyphByte - 75)];
    }
    if (glyphByte == 74) {
        return 0x14d;
    }
    if (glyphByte >= 97 && glyphByte <= 103) {
        return gGlyphThirdSoundIds[(u8) (glyphByte - 97)];
    }
    return 0x148;
}

void StartSoundAtPoint(s32 pointX, s32 pointY, s32 soundId) {
    Vector position(pointX, pointY, 0x76543210);
    StartSoundId(soundId, &position);
}

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

ProcessKind gFixedOrthographicCameraRecord = {CreateFixedOrthographicCamera, 0x144, 4};

Process *CreateFixedOrthographicCamera(void) {
    return new FixedOrthographicCamera();
}

s32 FixedOrthographicCamera::TryInitOnCreate() {
    gCameraZoom = 0x1000;
    MTX_Identity43_(&gCameraRotationMatrix);
    mCamUp.x = 0;
    mCamUp.y = 0x1000;
    mCamUp.z = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    Vector lightVector(0, -0x1000, -0x1000);
    { Vector normalizedLightVector = lightVector.Normalize(); }
    for (s32 i = 0; i < 4; i++) {
        {
            Vector lightVectorCopy(lightVector.x, lightVector.y, lightVector.z);
            NormalizeAndStoreLightVector(i, &lightVectorCopy);
        }
        gLightColors[i] = 0x7fff;
    }
    NNS_G3dGlbLightVector(0, lightVector.x, lightVector.y, lightVector.z);
    NNS_G3dGlbLightColor(0, 0x7fff);
    NNS_G3dGlbMaterialColorDiffAmb(0x2954, 0x18c6, 0);
    NNS_G3dGlbMaterialColorSpecEmi(0x20a, 0x38c6, 0);
    NNS_G3dGlbPolygonAttr(0, 0, 2, 0, 0x1c, 0x800);
    SetState(0);
    gSwapBuffersBit0 = 1;
    gSwapBuffersBit1 = 0;
    AdvanceOnExecute();
    return 1;
}

s32 FixedOrthographicCamera::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3i_LookAt_(GetVectorAsVec3(&mCamPos), GetVectorAsVec3(&mCamUp), GetVectorAsVec3(&mCamTarget), 1, &mViewMatrix);
    Vec3 *cameraTargetPtr = GetVectorAsVec3(&mCamTarget);
    Vec3 *cameraUpPtr = GetVectorAsVec3(&mCamUp);
    Vec3 *cameraPosPtr = GetVectorAsVec3(&mCamPos);
    NNS_G3dGlb.mCamPos = *cameraPosPtr;
    NNS_G3dGlb.mCamUp = *cameraUpPtr;
    NNS_G3dGlb.mCamTarget = *cameraTargetPtr;
    G3i_LookAt_(cameraPosPtr, cameraUpPtr, cameraTargetPtr, 0, &NNS_G3dGlb.mCameraMtx);
    NNS_G3dGlb.mFlag = NNS_G3dGlb.mFlag & ~0xe8;
    return CameraProcess::DrawObject();
}

s32 FixedOrthographicCamera::AdvanceOnExecute() {
    NNS_G3dGeFlushBuffer();
    AdvanceState();
    return 1;
}

void FixedOrthographicCamera::NopStateHandler() {}

void FixedOrthographicCamera::AdvanceOrthoView() {
    Vector targetPos = VectorWrapper(0, -0xc0000, 0);
    s32 targetX = targetPos.x;
    s32 targetZ = targetPos.z;
    s32 targetY = targetPos.y;
    mCamTarget.x = targetX;
    mCamTarget.y = targetY;
    mCamTarget.z = targetZ;
    Vector w(0, 0, 0x400000);
    s32 cameraPosX = targetPos.x + w.x;
    s32 cameraPosY = targetPos.y + w.y;
    s32 cameraPosZ = targetPos.z + w.z;
    w.x = cameraPosX;
    w.y = cameraPosY;
    w.z = cameraPosZ;
    mCamPos.x = cameraPosX;
    mCamPos.y = cameraPosY;
    mCamPos.z = cameraPosZ;
    SetOrthoProjection(0xc0000, 0, 0, 0x100000);
}

void FixedOrthographicCamera::SetState(s32 stateIndex) {
    mState = stateIndex;
    mStateFunc = gFixedOrthographicCameraStateFuncs[stateIndex];
    mEnterPending = 1;
}

void FixedOrthographicCamera::AdvanceState() {
    if (mEnterPending != 0) {
        (this->*gFixedOrthographicCameraEnterFuncs[mState])();
        mEnterPending = 0;
    }
    (this->*mStateFunc)();
}

Vector FixedOrthographicCamera::VectorWrapper(s32 valueX, s32 valueY, s32 valueZ) {
    return Vector(valueX, valueY, valueZ);
}

void FixedOrthographicCamera::SetOrthoProjection(s32 top, s32 bottom, s32 left, s32 right) {
    G3i_OrthoW_(top, bottom, left, right, 0x1000, 0x800000, 0x80000, 1, NULL);
    G3i_OrthoW_(top, bottom, left, right, 0x1000, 0x800000, 0x80000, 0, &NNS_G3dGlb.mProjMtx);
    NNS_G3dGlb.mFlag = NNS_G3dGlb.mFlag & ~0x50;
}

void (FixedOrthographicCamera::*gFixedOrthographicCameraEnterFuncs[])() = {&FixedOrthographicCamera::NopStateHandler};
void (FixedOrthographicCamera::*gFixedOrthographicCameraStateFuncs[])() = {&FixedOrthographicCamera::AdvanceOrthoView};
