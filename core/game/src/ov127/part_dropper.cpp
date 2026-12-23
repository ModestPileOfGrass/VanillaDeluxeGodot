#include "main/file_ids.h"
#include "ov127/part_dropper.h"
#include "main/slot_players.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/vector_arithmetic.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/line_rider.h"
#include "ov127/dealer.h"
#include "matrix_3x3_basic_3.h"
#include "matrix_4x3_basic_2.h"
#include "model_set_and_texture_getters.h"
#include "model_draw_state.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "animation_object_calc.h"

FallingPart::FallingPart() {}

PartDropper::PartDropper()
    : mModelFile(FILE_FLOWER_YOSHI_YOSHI_MODEL_FL_NSBMD), mFallingPartModelFile(FILE_FLOWER_YOSHI_F_PARTS_NSBMD),
      mWaitAnimationFile(FILE_FLOWER_YOSHI_YOSHI_WAIT_NSBCA), mPickAnimationFile(FILE_FLOWER_YOSHI_YOSHI_PICK_NSBCA),
      mLikeAnimationFile(FILE_FLOWER_YOSHI_YOSHI_LIKE_NSBCA), mHateAnimationFile(FILE_FLOWER_YOSHI_YOSHI_HATE_NSBCA) {}

PartDropper::~PartDropper() {
    ReleaseFileReference(&mModelFile);
    ReleaseFileReference(&mFallingPartModelFile);
    ReleaseFileReference(&mWaitAnimationFile);
    ReleaseFileReference(&mPickAnimationFile);
    ReleaseFileReference(&mLikeAnimationFile);
    ReleaseFileReference(&mHateAnimationFile);
}

FallingPart::~FallingPart() {}

BOOL PartDropper::InitModelAndFallingParts() {
    NNSG3dResFileHeader *modelResource = AcquireFileHeaderWithResSetup(&mModelFile);
    NNSG3dResFileHeader *waitFileAnimation = AcquireFileHeader(&mWaitAnimationFile);
    AcquireFileHeader(&mPickAnimationFile);
    AcquireFileHeader(&mLikeAnimationFile);
    AcquireFileHeader(&mHateAnimationFile);
    mModel.TryInitModelAndAnm(modelResource, waitFileAnimation, 0, 0, 0);
    EnterReadyState();
    NNSG3dResFileHeader *partModelResource = AcquireFileHeaderWithResSetup(&mFallingPartModelFile);
    s32 i;
    for (i = 0; i < 22; i++) {
        mFallingParts[i].InitModelAndDeactivate(partModelResource);
        mFallingParts[i].mIsActive = 0;
    }
    return TRUE;
}

void PartDropper::AdvanceHandlerAndFallingParts() {
    s32 i;
    (this->*mHandlerFunc)();
    mModel.mFrameIndexCounter.AdvanceFrame();
    for (i = 0; i < 22; i++) {
        if (mFallingParts[i].mIsActive != 0) {
            mFallingParts[i].AdvanceFallAndTumble();
        }
    }
}

void PartDropper::DrawModelAndFallingParts() {
    s32 i;
    Vector lightDirection(0, 0, -0xff8);
    lightDirection.RotateYZ(0);
    lightDirection.RotateXZ(0x600);
    NNS_G3dGlbLightVector(0, lightDirection.x, lightDirection.y, lightDirection.z);
    NNS_G3dGlbLightColor(0, 0x7fff);
    NNS_G3dMdlSetMdlDiffAll(mModel.mModelResource, 0x2bff);
    NNS_G3dMdlSetMdlAmbAll(mModel.mModelResource, 0x1211);
    mModel.mDrawMatrix = gFigureIdentityMatrix;
    mModel.DrawWithScale(NULL);
    for (i = 0; i < 22; i++) {
        if (mFallingParts[i].mIsActive != 0) {
            mFallingParts[i].RefreshAndDrawModel();
        }
    }
}

void PartDropper::ClearFallingPartsAndEnterReady() {
    s32 i;
    for (i = 0; i < 22; i++) {
        mFallingParts[i].mIsActive = 0;
    }
    EnterReadyState();
}

void Camera::ResetFallingPartsView() {
    mCamTarget.x = 0x1b000;
    mCamTarget.y = 0x17600;
    mCamTarget.z = -0x22f00;
    mCamPos.x = 0x38000;
    mCamPos.y = 0x22500;
    mCamPos.z = -0x51200;
    mFovAngle = 0xb30;
    RefreshMatrices();
}

void PartDropper::EnterReadyState() {
    mModel.StartAnm(mWaitAnimationFile.mData, 0, 0, 0x800, 0);
    mHandlerFunc = &PartDropper::NopHandler;
}

void PartDropper::NopHandler() {}

void PartDropper::StartDropPart() {
    s32 i;
    mModel.StartAnm(mPickAnimationFile.mData, 0, 0x40000000, 0x800, 0);
    mModel.mFrameIndexCounter.mFramePosition = 0;
    for (i = 0; i < 22; i++) {
        if (mFallingParts[i].mIsActive != 0) {
            continue;
        }
        Vector startPos(0x2000, 0xa000, 0x1000);
        Vector startVelocity(0x600, 0xa00, 0xa00);
        startVelocity.x = startVelocity.x + (AdvanceRandomAndSetCallerShifted() >> 2);
        startVelocity.y = startVelocity.y + (AdvanceRandomAndSetCallerShifted() >> 2);
        startVelocity.z = startVelocity.z + (AdvanceRandomAndSetCallerShifted() >> 2);
        mFallingParts[i].StartFall(startPos, startVelocity);
        break;
    }
    mHandlerFunc = &PartDropper::AdvanceDropThenEnterReady;
}

void PartDropper::AdvanceDropThenEnterReady() {
    if (mModel.mFrameIndexCounter.IsAtEnd()) {
        EnterReadyState();
    }
}

const MtxFx43 gFigureIdentityMatrix = {{{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}, {0, 0, 0}}}};

void PartDropper::StartLikeFileAnm() {
    mModel.StartAnm(mLikeAnimationFile.mData, 0, 0x40000000, 0x800, 0);
    mHandlerFunc = &PartDropper::NopLikeFileAnmHandler;
}

void PartDropper::NopLikeFileAnmHandler() {}

void PartDropper::StartHateFileAnm() {
    mModel.StartAnm(mHateAnimationFile.mData, 0, 0x40000000, 0x800, 0);
    mHandlerFunc = &PartDropper::NopHateFileAnmHandler;
}

void PartDropper::NopHateFileAnmHandler() {}

const Vec3 gUpVector = {0, 0x1000, 0};

void FallingPart::InitModelAndDeactivate(NNSG3dResFileHeader *modelResource) {
    mModel.InitRenderObject(modelResource, 0, 0);
    mIsActive = 0;
}

void FallingPart::StartFall(Vector startPos, Vector startVelocity) {
    static Vector upDirection(0, 0x1000, 0);
    mPos.x = startPos.x;
    mPos.y = startPos.y;
    mPos.z = startPos.z;
    mVelocity.x = startVelocity.x;
    mVelocity.y = startVelocity.y;
    mVelocity.z = startVelocity.z;
    mGravity.x = 0;
    mGravity.y = -0x40;
    mGravity.z = 0;
    mTimer = 0xb4;
    mUpAxis.x = upDirection.x;
    mUpAxis.y = upDirection.y;
    mUpAxis.z = upDirection.z;
    mUpAxis.RotateYZ((s16) AdvanceRandomAndSetCaller());
    mRotation = gInitialQuaternion;
    WriteQuaternionBetweenVectors(&mRotation, &upDirection, &mUpAxis);
    mIsActive = 1;
}

static inline void AddVectorInPlace(Vector *vector, Vec3 *addend) {
    VEC_Add(vector, addend, vector);
}

static inline void SubtractVectorInPlace(Vector *minuend, const Vec3 &subtrahend) {
    VEC_Subtract(minuend, &subtrahend, minuend);
}

static inline s32 DotProductWith(Vector *vector, Vec3 *other) {
    return VEC_DotProduct(vector, other);
}

void FallingPart::AdvanceFallAndTumble() {
    s32 windStrength;
    s32 facingDot;
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        mIsActive = 0;
        return;
    }
    AddVectorInPlace(&mPos, &mVelocity);
    mGravity.y = -0x40;
    AddVectorInPlace(&mVelocity, &mGravity);
    windStrength = FX_SinIdx((u16) (mPos.y >> 1));
    Vector windVector(windStrength, 0, windStrength);
    windVector.MultiplyInPlace(0x400);
    Vector velocityWithWind = ComputeVectorSum(mVelocity, windVector);
    facingDot = DotProductWith(&mUpAxis, &velocityWithWind);
    Vector dragVector = mUpAxis.ComputeMultiplied(facingDot);
    dragVector.MultiplyInPlace(0x300);
    SubtractVectorInPlace(&mVelocity, dragVector);
    Vector airflowVector(velocityWithWind.x, velocityWithWind.y, velocityWithWind.z);
    if (airflowVector.TryNormalize()) {
        Quaternion airflowRotation;
        Quaternion stepRotation = gInitialQuaternion;
        WriteQuaternionBetweenVectors(&airflowRotation, &mUpAxis, &airflowVector);
        stepRotation.Blend(&airflowRotation, 0x200, &stepRotation);
        stepRotation.Normalize();
        mRotation.Multiply(&stepRotation, &mRotation);
    }
}

void FallingPart::RefreshAndDrawModel() {
    Vec3 scale;
    RefreshModelMatrix();
    scale.z = 0x1000;
    scale.y = 0x1000;
    scale.x = 0x1000;
    mModel.DrawWithScale(&scale);
}

void FallingPart::RefreshModelMatrix() {
    MtxFx43 rotationMatrix;
    WriteRotationMatrixAtOrigin(&mRotation, &rotationMatrix);
    MTX_MultVec33(&gUpVector, (MtxFx33 *) &rotationMatrix, &mUpAxis);
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    MTX_Concat43(&rotationMatrix, &gScratchMatrix, &gScratchMatrix);
    mModel.mDrawMatrix = gScratchMatrix;
}
