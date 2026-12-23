#include "main/file_ids.h"
#include "ov127/floater.h"
#include "ov130/mgvs_sound_ids.h"
#include "types.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov130/model_render_default_scale.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "ov127/common.h"
#include "ov127/character.h"
#include "autoload_3/scratch_matrix.h"
#include "main/connection_callback_queue.h"
#include "main/end_fade_process.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/line_rider.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "main/common.h"
#include "ov127/scene.h"
#include "fixed12.h"
#include "ov127/dealer.h"
#include "ov127/fall_marker.h"
#include "fixed_vector_math_2.h"
#include "model_set_and_texture_getters.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "animation_object_calc.h"
#include "timing.h"

enum {
    HANDLER_ADVANCE_APPROACH_DURING_PLAY,
    HANDLER_ADVANCE_DODGE,
    HANDLER_ADVANCE_V_SHAPE_SHUTTLE,
    HANDLER_ADVANCE_DIAGONAL_SHUTTLE_RISING,
};

enum {
    HANDLER_ADVANCE_FLY_AWAY_THEN_PARK,
    HANDLER_ADVANCE_APPROACH_AT_GAME_START,
};

static inline BOOL IsKindNumberEqual(u16 kindNumber, s32 comparedKind) {
    return kindNumber == comparedKind;
}

static inline s32 ComputeVectorMagnitude(Vector *velocity) {
    return VEC_Mag(velocity);
}

static inline void AddVec3ToVector(Vector *position, Vec3 *delta) {
    VEC_Add(position, delta, position);
}

const FloaterParams gEarlyAppearRecords[9][2] = {
    {{0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, 0x78000, 0}, 1},
     {0x1998, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {0x68000, 0x78000, 0}, 2}},
    {{0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x78000, 0}, 1},
     {0x1998, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {-0x68000, 0x78000, 0}, 2}},
    {{0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, 0x18000, 0}, 1},
     {0x1998, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {0x68000, 0x18000, 0}, 2}},
    {{0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x18000, 0}, 1},
     {0x1998, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {-0x68000, 0x18000, 0}, 2}},
    {{0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, -0x18000, 0}, 1},
     {0x1998, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {0x68000, -0x18000, 0}, 2}},
    {{0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, -0x18000, 0}, 1},
     {0x1998, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {-0x68000, -0x18000, 0}, 2}},
    {{0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, -0xc0000, 0}, 1},
     {0x1998, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x8000, 0x60000}, {0x68000, -0xc0000, 0}, 2}},
    {{0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, -0xc0000, 0}, 1},
     {0x1998, {0x1000, 0x1000, 0}, {-0xc0000, 0xc0000, -0x8000, 0x60000}, {-0x68000, -0xc0000, 0}, 2}},
    {{0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0xc0000, 0}, 1},
     {0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0x90000, 0}, 1}}};
ModelFile gFloaterModelFile(FILE_P_HEYHO_P_HEYHO_MINI_NSBMD);
s32 gFloaterCount;
void AdvanceCharactersAndFallMarkers() {
    s32 i;
    gIndicatorAngle = gIndicatorAngle + 0x800;
    for (i = 0; i < gCharacterTotal; i++) {
        gCharacterArray[i].AdvanceHandlerAndMove();
    }
    AdvanceFallMarkers();
}

void DrawCharactersAndFallMarkers() {
    s32 i;
    for (i = 0; i < gCharacterTotal; i++) {
        gCharacterArray[i].DrawModelAndIndicator();
    }
    DrawFallMarkers();
}

void RefreshCharacterSpeedsFromSquared(s32 squared) {
    s32 root;
    if (squared > 0x3000) {
        squared = 0x3000;
    }
    root = FX_Sqrt(squared);
    gMaxFallVelocityY = MUL_FIXED12_ROUNDED(root, -0x2400);
    gFallGravity = MUL_FIXED12_ROUNDED(squared, 0xe0);
    gLaunchVelocityY = MUL_FIXED12_ROUNDED(root, 0x4c00);
    gLaunchVelocityXPerPixel = MUL_FIXED12_ROUNDED(root, 0x200);
    gStartVelocityXFactor = MUL_FIXED12_ROUNDED(root, 0x180);
    gRequestLaunchVelocityY = MUL_FIXED12_ROUNDED(root, 0x5000);
}

Floater::Floater() {}

Floater::~Floater() {
    ReleaseFileReference(&gFloaterModelFile);
    ReleaseFileReference(&gFloaterAnimationFile);
}

BOOL Floater::TryInitModelAndAnimation() {
    u16 kindNumber;
    NNSG3dResFileHeader *modelResource = AcquireFileHeaderWithResSetup(&gFloaterModelFile);
    NNSG3dResFileHeader *animation = AcquireFileHeader(&gFloaterAnimationFile);
    if (!mModel.TryInitModelAndAnm(modelResource, animation, 0, 0, 0)) {
        return FALSE;
    }
    mModel.StartAnm(animation, 0, 0, 0x800, 0);
    NNS_G3dMdlSetMdlLightEnableFlagAll(mModel.mModelResource, 2);
    kindNumber = gEndFadeProcess->mKindNumber;
    if (IsKindNumberEqual(kindNumber, 0x15a) || IsKindNumberEqual(kindNumber, 360)) {
        NNS_G3dMdlSetMdlDiffAll(mModel.mModelResource, 0x63ff);
        NNS_G3dMdlSetMdlAmbAll(mModel.mModelResource, 0x6214);
    }
    RefreshModelMatrix();
    EnterParkedState();
    return TRUE;
}
void Floater::StartFromSideAtGameStart(const FloaterParams *params) {
    static Vector leftOffset(-0x100000, 0, 0);
    static Vector rightOffset(0x100000, 0, 0);
    FloaterParams::operator=(*params);
    if (((const Floater *) this)->mHomePos.x > 0) {
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        AddVec3ToVector(&mPos, &rightOffset);
    } else {
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        AddVec3ToVector(&mPos, &leftOffset);
    }
    mScaleFactors.x = 0x1400;
    mScaleFactors.y = 0x1400;
    mScaleFactors.z = 0x1400;
    mScale = mStartScale;
    mRotation.mAngleY = 0;
    mTimer = 8;
    mIsBumped = 0;
    mHandlerFunc = HandlerForGroup2(HANDLER_ADVANCE_APPROACH_AT_GAME_START);
}

inline FloaterFn Floater::HandlerForGroup1(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_ADVANCE_DIAGONAL_SHUTTLE_RISING ? &Floater::AdvanceDiagonalShuttleRising
           : use == HANDLER_ADVANCE_V_SHAPE_SHUTTLE ? &Floater::AdvanceVShapeShuttle
           : use == HANDLER_ADVANCE_APPROACH_DURING_PLAY ? &Floater::AdvanceApproachDuringPlay
           : &Floater::AdvanceDodge;
}
void Floater::AdvanceApproachAtGameStart() {
    mSineAngle = mSineAngle + 0x200;
    mVelocity.x = MUL_FIXED12_ROUNDED(mHomePos.x - mPos.x, 0x100);
    mVelocity.y = MUL_FIXED12_ROUNDED(mHomePos.y - mPos.y, 0x100);
    mVelocity.z = MUL_FIXED12_ROUNDED(mHomePos.z - mPos.z, 0x100);
    AddVec3ToVector(&mPos, &mVelocity);
    if ((mVelocity.x < 0 ? -mVelocity.x : mVelocity.x) < 16 && (mVelocity.y < 0 ? -mVelocity.y : mVelocity.y) < 16) {
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        switch (mPatternKind) {
            case 0:
                StartWaveInPlace();
                break;
            case 1:
                StartWaveAcross();
                break;
            case FLOATER_PATTERN_REFLECT_VERTICALLY:
                StartReflectVertically();
                break;
            case FLOATER_PATTERN_REFLECT_IN_FIXED_BOX:
                StartReflectInFixedBox();
                break;
            case FLOATER_PATTERN_V_SHAPE_SHUTTLE:
                StartVShapeShuttle();
                break;
            case FLOATER_PATTERN_REFLECT_IN_BOUNDS:
                StartReflectInBounds();
                break;
            case FLOATER_PATTERN_DIAGONAL_SHUTTLE_FALLING:
                StartDiagonalShuttleFalling();
                break;
            case FLOATER_PATTERN_DIAGONAL_SHUTTLE_RISING:
                StartDiagonalShuttleRising();
                break;
            case FLOATER_PATTERN_EDGES_CLOCKWISE:
                StartEdgesClockwise();
                break;
            case FLOATER_PATTERN_EDGES_COUNTERCLOCKWISE:
                StartEdgesCounterclockwise();
                break;
            case FLOATER_PATTERN_DODGE:
                StartDodge();
                break;
            default:
                StartWaveInPlace();
                break;
        }
    }
    ApproachTargetValueHalfword(&mTimer, 0, 1);
    if (mTimer == 1) {
        StartSoundWithPanFromFixedX(NCS_SE_MGS_HEIHOFLY, mPos.x + 0x80000);
    }
}

void Floater::StartFromSideDuringPlay(const FloaterParams *params) {
    static Vector leftOffset(-0x100000, 0, 0);
    static Vector rightOffset(0x100000, 0, 0);
    FloaterParams::operator=(*params);
    if (((const Floater *) this)->mHomePos.x > 0) {
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        AddVec3ToVector(&mPos, &rightOffset);
    } else {
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        AddVec3ToVector(&mPos, &leftOffset);
    }
    mTimer = 8;
    mScaleFactors.x = 0x1400;
    mScaleFactors.y = 0x1400;
    mScaleFactors.z = 0x1400;
    mScale = mStartScale;
    mRotation.mAngleY = 0;
    mIsBumped = 0;
    mHandlerFunc = HandlerForGroup1(HANDLER_ADVANCE_APPROACH_DURING_PLAY);
}

void Floater::AdvanceApproachDuringPlay() {
    mSineAngle = mSineAngle + 0x200;
    mVelocity.x = MUL_FIXED12_ROUNDED(mHomePos.x - mPos.x, 0x100);
    mVelocity.y = MUL_FIXED12_ROUNDED(mHomePos.y - mPos.y, 0x100);
    mVelocity.z = MUL_FIXED12_ROUNDED(mHomePos.z - mPos.z, 0x100);
    AddVec3ToVector(&mPos, &mVelocity);
    if ((mVelocity.x < 0 ? -mVelocity.x : mVelocity.x) < 24 && (mVelocity.y < 0 ? -mVelocity.y : mVelocity.y) < 24) {
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        switch (mPatternKind) {
            case 0:
                StartWaveInPlace();
                break;
            case 1:
                StartWaveAcross();
                break;
            case FLOATER_PATTERN_REFLECT_VERTICALLY:
                StartReflectVertically();
                break;
            case FLOATER_PATTERN_REFLECT_IN_FIXED_BOX:
                StartReflectInFixedBox();
                break;
            case FLOATER_PATTERN_V_SHAPE_SHUTTLE:
                StartVShapeShuttle();
                break;
            case FLOATER_PATTERN_REFLECT_IN_BOUNDS:
                StartReflectInBounds();
                break;
            case FLOATER_PATTERN_DIAGONAL_SHUTTLE_FALLING:
                StartDiagonalShuttleFalling();
                break;
            case FLOATER_PATTERN_DIAGONAL_SHUTTLE_RISING:
                StartDiagonalShuttleRising();
                break;
            case FLOATER_PATTERN_EDGES_CLOCKWISE:
                StartEdgesClockwise();
                break;
            case FLOATER_PATTERN_EDGES_COUNTERCLOCKWISE:
                StartEdgesCounterclockwise();
                break;
            case FLOATER_PATTERN_DODGE:
                StartDodge();
                break;
            default:
                StartWaveInPlace();
                break;
        }
        StartSoundWithPanFromFixedX(NCS_SE_MGS_HEIHOFLY, mPos.x + 0x80000);
    }
    ApproachTargetValueHalfword(&mTimer, 0, 1);
    if (mTimer == 1) {
        StartSoundWithPanFromFixedX(NCS_SE_MGS_HEIHOFLY, mPos.x + 0x80000);
    }
    if (ComputeVectorMagnitude(&mVelocity) < 0x1000) {
        StartSquashOrPushOnContact();
    } else {
        StartSquashOnLandingFromAbove();
    }
}

void Floater::StartFlyAway() {
    if (mHandlerFunc == NopHandler2Func()) {
        return;
    }
    if (mHandlerFunc == AdvanceSquashFunc()) {
        return;
    }
    static Vector leftOffset(-0x100000, 0, 0);
    static Vector rightOffset(0x100000, 0, 0);
    Vector unusedVector;
    if (mPos.x > 0) {
        Vector rightTarget = ComputeVectorSum(mPos, rightOffset);
        mTargetPos.x = rightTarget.x;
        mTargetPos.y = rightTarget.y;
        mTargetPos.z = rightTarget.z;
    } else {
        Vector leftTarget = ComputeVectorSum(mPos, leftOffset);
        mTargetPos.x = leftTarget.x;
        mTargetPos.y = leftTarget.y;
        mTargetPos.z = leftTarget.z;
    }
    mScaleFactors.x = 0x1400;
    mScaleFactors.y = 0x1400;
    mScaleFactors.z = 0x1400;
    mHandlerFunc = HandlerForGroup2(HANDLER_ADVANCE_FLY_AWAY_THEN_PARK);
}

inline FloaterFn Floater::NopHandlerFunc() {  // PORT: by value, was a reference to a temporary
    return &Floater::NopHandler;
}
void Floater::AdvanceFlyAwayThenPark() {
    mSineAngle = mSineAngle + 0x200;
    {
        Vector toTarget = ComputeVectorDifference(mTargetPos, mPos);
        mVelocity = toTarget.ComputeMultiplied(0x100);
    }
    AddVec3ToVector(&mPos, &mVelocity);
    if (mVelocity.x > 0) {
        ApproachTargetAngle(&mRotation.mAngleY, 0x3000, 0x200);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, -0x3000, 0x200);
    }
    if ((mVelocity.x < 0 ? -mVelocity.x : mVelocity.x) < 32 && (mVelocity.y < 0 ? -mVelocity.y : mVelocity.y) < 32) {
        EnterParkedState();
    }
}
void Floater::StartWaveInPlace() {
    mRotation.mAngleY = 0;
    mHandlerFunc = &Floater::AdvanceWaveInPlace;
}

void Floater::AdvanceWaveInPlace() {
    mSineAngle = mSineAngle + 0x200;
    mVelocity.x = 0;
    mVelocity.y = FX_SinIdx((u16) mSineAngle) >> 3;
    mPos.y = mPos.y + mVelocity.y;
    StartSquashOrPushOnContact();
}

void Floater::StartWaveAcross() {
    mVelocity.x = 0x800;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mHandlerFunc = &Floater::AdvanceWaveAcross;
}

void Floater::AdvanceWaveAcross() {
    mSineAngle = mSineAngle + 0x200;
    mVelocity.y = FX_SinIdx((u16) mSineAngle) >> 3;
    AddVec3ToVector(&mPos, &mVelocity);
    if (mVelocity.x < 0 && mPos.x < -0x68000) {
        mVelocity.x = -mVelocity.x;
    } else if (mVelocity.x > 0 && mPos.x > 0x68000) {
        mVelocity.x = -mVelocity.x;
    }
    if (mVelocity.x > 0) {
        ApproachTargetAngle(&mRotation.mAngleY, 0x3000, 0x200);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, -0x3000, 0x200);
    }
    StartSquashOrPushOnContact();
}

void Floater::StartReflectVertically() {
    mVelocity.x = 0;
    mVelocity.y = 0x800;
    mVelocity.z = 0;
    mHandlerFunc = AdvanceReflectVerticallyFunc();
    mRotation.mAngleY = 0;
}

void Floater::AdvanceReflectVertically() {
    if (mPos.y < mHomePos.y + mBounds[2] && mVelocity.y < 0) {
        mVelocity.y = -mVelocity.y;
        mSineAngle = 0;
    } else if (mPos.y > mHomePos.y + mBounds[3] && mVelocity.y > 0) {
        mVelocity.y = -mVelocity.y;
        mSineAngle = 0;
    }
    AddVec3ToVector(&mPos, &mVelocity);
    StartSquashOrPushOnContact();
}

void Floater::StartReflectInFixedBox() {
    mRotation.mAngleY = 0;
    mVelocity.x = mStartVelocity.x;
    mVelocity.y = mStartVelocity.y;
    mVelocity.z = mStartVelocity.z;
    mHandlerFunc = &Floater::AdvanceReflectInFixedBox;
}

void Floater::AdvanceReflectInFixedBox() {
    if (mPos.y < mHomePos.y && mVelocity.y < 0) {
        mVelocity.y = -mVelocity.y;
        mSineAngle = 0;
    } else if (mPos.y > mHomePos.y + 0x60000 && mVelocity.y > 0) {
        mVelocity.y = -mVelocity.y;
        mSineAngle = 0;
    }
    if (mPos.x < mHomePos.x - 0x60000 && mVelocity.x < 0) {
        mVelocity.x = -mVelocity.x;
        mSineAngle = 0;
    } else if (mPos.x > mHomePos.x + 0x60000 && mVelocity.x > 0) {
        mVelocity.x = -mVelocity.x;
        mSineAngle = 0;
    }
    AddVec3ToVector(&mPos, &mVelocity);
    if (mVelocity.x > 0) {
        ApproachTargetAngle(&mRotation.mAngleY, 0x3000, 0x200);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, -0x3000, 0x200);
    }
    StartSquashOrPushOnContact();
}

void Floater::StartVShapeShuttle() {
    s32 distanceToLeft;
    s32 distanceToRight;
    s32 distanceToMiddle;
    mRotation.mAngleY = 0;
    mVelocity.x = mStartVelocity.x;
    mVelocity.y = mStartVelocity.y;
    mVelocity.z = mStartVelocity.z;
    mSpeed = ComputeVectorMagnitude(&mVelocity);
    Vector leftCorner(mBounds[0], mBounds[3], 0);
    Vector rightCorner(mBounds[1], mBounds[3], 0);
    Vector bottomMiddle((mBounds[0] + mBounds[1]) >> 1, mBounds[2], 0);
    {
        Vector toLeftCorner = ComputeVectorDifference(leftCorner, mPos);
        distanceToLeft = toLeftCorner.ComputeLength();
    }
    {
        Vector toRightCorner = ComputeVectorDifference(rightCorner, mPos);
        distanceToRight = toRightCorner.ComputeLength();
    }
    {
        Vector toBottomMiddle = ComputeVectorDifference(bottomMiddle, mPos);
        distanceToMiddle = toBottomMiddle.ComputeLength();
    }
    if (distanceToMiddle < distanceToRight && distanceToMiddle < distanceToLeft) {
        mTargetPos.x = bottomMiddle.x;
        mTargetPos.y = bottomMiddle.y;
        mTargetPos.z = bottomMiddle.z;
    } else if (distanceToRight < distanceToLeft) {
        mTargetPos.x = rightCorner.x;
        mTargetPos.y = rightCorner.y;
        mTargetPos.z = rightCorner.z;
    } else {
        mTargetPos.x = leftCorner.x;
        mTargetPos.y = leftCorner.y;
        mTargetPos.z = leftCorner.z;
    }
    {
        Vector toTarget = ComputeVectorDifference(mTargetPos, mPos);
        mVelocity.x = toTarget.x;
        mVelocity.y = toTarget.y;
        mVelocity.z = toTarget.z;
    }
    if (mVelocity.TryNormalize() == 0) {
        mVelocity.x = mStartVelocity.x;
        mVelocity.y = mStartVelocity.y;
        mVelocity.z = mStartVelocity.z;
    } else {
        mVelocity.MultiplyInPlace(mSpeed);
    }
    mHandlerFunc = HandlerForGroup1(HANDLER_ADVANCE_V_SHAPE_SHUTTLE);
}

static inline void AddVelocityToPosition(Vector *position, Vec3 *delta) {
    VEC_Add(position, delta, position);
}

static inline s32 ComputeVelocityMagnitude(Vector *velocity) {
    return VEC_Mag(velocity);
}

void Floater::AdvanceVShapeShuttle() {
    BOOL hasReachedTargetHorizontal;
    BOOL hasReachedTargetVertical;
    hasReachedTargetHorizontal =
        ApproachTargetValue(&mPos.x, mTargetPos.x, mVelocity.x < 0 ? -mVelocity.x : mVelocity.x);
    hasReachedTargetVertical = ApproachTargetValue(&mPos.y, mTargetPos.y, mVelocity.y < 0 ? -mVelocity.y : mVelocity.y);
    if (hasReachedTargetHorizontal && hasReachedTargetVertical && mTargetPos.y == mBounds[2]) {
        if (mVelocity.x > 0) {
            mTargetPos.x = mBounds[1];
            mTargetPos.y = mBounds[3];
        } else {
            mTargetPos.x = mBounds[0];
            mTargetPos.y = mBounds[3];
        }
        {
            Vector towardCorner = ComputeVectorDifference(mTargetPos, mPos);
            mVelocity.x = towardCorner.x;
            mVelocity.y = towardCorner.y;
            mVelocity.z = towardCorner.z;
        }
        { Vector normalizedVelocity = mVelocity.Normalize(); }
        mVelocity.MultiplyInPlace(mSpeed);
        mSineAngle = 0;
    } else if (hasReachedTargetHorizontal && hasReachedTargetVertical && mTargetPos.y == mBounds[3]) {
        mTargetPos.x = (mBounds[0] + mBounds[1]) >> 1;
        mTargetPos.y = mBounds[2];
        {
            Vector towardMiddle = ComputeVectorDifference(mTargetPos, mPos);
            mVelocity.x = towardMiddle.x;
            mVelocity.y = towardMiddle.y;
            mVelocity.z = towardMiddle.z;
        }
        { Vector normalizedVelocity = mVelocity.Normalize(); }
        mVelocity.MultiplyInPlace(mSpeed);
        mSineAngle = 0;
    }
    if (mVelocity.x > 0) {
        ApproachTargetAngle(&mRotation.mAngleY, 0x3000, 0x200);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, -0x3000, 0x200);
    }
    StartSquashOrPushOnContact();
}
void Floater::StartReflectInBounds() {
    mVelocity.x = mStartVelocity.x;
    mVelocity.y = mStartVelocity.y;
    mVelocity.z = mStartVelocity.z;
    mHandlerFunc = &Floater::AdvanceReflectInBounds;
}

void Floater::AdvanceReflectInBounds() {
    s32 horizontalVelocity;
    s32 verticalVelocity;
    horizontalVelocity = mVelocity.x;
    if (horizontalVelocity < 0 && mPos.x < mHomePos.x + mBounds[0]) {
        mVelocity.x = -horizontalVelocity;
    } else if (horizontalVelocity > 0 && mPos.x > mHomePos.x + mBounds[1]) {
        mVelocity.x = -horizontalVelocity;
    }
    verticalVelocity = mVelocity.y;
    if (verticalVelocity < 0 && mPos.y < mHomePos.y + mBounds[2]) {
        mVelocity.y = -verticalVelocity;
    } else if (verticalVelocity > 0 && mPos.y > mHomePos.y + mBounds[3]) {
        mVelocity.y = -verticalVelocity;
    }
    AddVelocityToPosition(&mPos, &mVelocity);
    if (mVelocity.x > 0) {
        ApproachTargetAngle(&mRotation.mAngleY, 0x3000, 0x200);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, -0x3000, 0x200);
    }
    StartSquashOrPushOnContact();
}

static inline void CopyVec3ToVector(Vector *dest, const Vec3 &source) {
    dest->x = source.x;
    dest->y = source.y;
    dest->z = source.z;
}
void Floater::StartDiagonalShuttleFalling() {
    s32 distanceToFirstCorner;
    s32 distanceToSecondCorner;
    mVelocity.x = mStartVelocity.x;
    mVelocity.y = mStartVelocity.y;
    mVelocity.z = mStartVelocity.z;
    mSpeed = ComputeVelocityMagnitude(&mVelocity);
    mRotation.mAngleY = 0;
    Vector firstCorner(mBounds[0], mBounds[3], 0);
    Vector secondCorner(mBounds[1], mBounds[2], 0);
    {
        Vector toFirstCorner = ComputeVectorDifference(firstCorner, mPos);
        distanceToFirstCorner = toFirstCorner.ComputeLength();
    }
    {
        Vector toSecondCorner = ComputeVectorDifference(secondCorner, mPos);
        distanceToSecondCorner = toSecondCorner.ComputeLength();
    }
    if (distanceToSecondCorner < distanceToFirstCorner) {
        mTargetPos.x = firstCorner.x;
        mTargetPos.y = firstCorner.y;
        mTargetPos.z = firstCorner.z;
    } else {
        mTargetPos.x = secondCorner.x;
        mTargetPos.y = secondCorner.y;
        mTargetPos.z = secondCorner.z;
    }
    {
        Vector toTarget = ComputeVectorDifference(mTargetPos, mPos);
        mVelocity.x = toTarget.x;
        mVelocity.y = toTarget.y;
        mVelocity.z = toTarget.z;
    }
    if (!mVelocity.TryNormalize()) {
        mVelocity.x = mStartVelocity.x;
        mVelocity.y = mStartVelocity.y;
        mVelocity.z = mStartVelocity.z;
    } else {
        mVelocity.MultiplyInPlace(mSpeed);
    }
    mHandlerFunc = &Floater::AdvanceDiagonalShuttleFalling;
}

const FloaterParams gStartLayouts[15][3] = {
    {{0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x40000, -0xcb000, 0}, 0},
     {0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0xcb000, 0}, 0},
     {0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x40000, -0xcb000, 0}, 0}},
    {{0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x60000, -0xcb000, 0}, 0},
     {0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x40000, -0xcb000, 0}, 0},
     {0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x60000, -0xcb000, 0}, 0}},
    {{0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x40000, -0xcb000, 0}, 0},
     {0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0x90000, 0}, 1},
     {0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x40000, -0xcb000, 0}, 0}},
    {{0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x40000, -0xcb000, 0}, 1},
     {0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x20000, -0x9b000, 0}, 1},
     {0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0x6b000, 0}, 1}},
    {{0x1998, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {-0x60000, -0x70000, 0}, 2},
     {0x1998, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0xcb000, 0}, 1},
     {0x1998, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {0x60000, -0x70000, 0}, 2}},
    {{0x1000, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x40000, -0xcb000, 0}, 0},
     {0x1000, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0xcb000, 0}, 0},
     {0x1000, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x40000, -0xcb000, 0}, 0}},
    {{0x1000, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x60000, -0xcb000, 0}, 0},
     {0x1000, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x40000, -0xcb000, 0}, 0},
     {0x1000, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x60000, -0xcb000, 0}, 0}},
    {{0x1000, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x40000, -0xcb000, 0}, 0},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0x90000, 0}, 1},
     {0x1000, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x40000, -0xcb000, 0}, 0}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x40000, -0xcb000, 0}, 1},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x20000, -0x9b000, 0}, 1},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0x6b000, 0}, 1}},
    {{0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {-0x60000, -0x70000, 0}, 2},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0xcb000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {0x60000, -0x70000, 0}, 2}},
    {{0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x60000, 0x68000, 0}, 0},
     {0x1000, {0x800, 0x400, 0}, {-0x20000, 0x20000, 0, 0x80000}, {0, -0xcb000, 0}, 5},
     {0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x60000, 0x68000, 0}, 0}},
    {{0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x60000, -0xd0000, 0}, 0},
     {0x1000, {0x1000, 0x1000, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0x20000, 0}, 3},
     {0x1998, {0, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x60000, -0xd0000, 0}, 0}},
    {{0x1000, {0x1000, -0x1000, 0}, {-0x60000, 0x60000, -0xc0000, -0x18000}, {-0x60000, -0x18000, 0}, 6},
     {0x1000, {0, 0x1000, 0}, {0xc0000, 0xc0000, -0x60000, 0x60000}, {0x60000, 0x68000, 0}, 2},
     {0x1000, {-0x1000, -0x1000, 0}, {-0x60000, 0x60000, -0xc0000, -0x18000}, {0x60000, -0x18000, 0}, 7}},
    {{0x1000, {0x1000, 0x800, 0}, {-0x20000, 0x20000, 0, 0x100000}, {-0x40000, -0xcb000, 0}, 5},
     {0x1000, {0x1000, 0x800, 0}, {-0x20000, 0x20000, 0, 0x100000}, {0, -0xcb000, 0}, 5},
     {0x1000, {0x1000, 0x800, 0}, {-0x20000, 0x20000, 0, 0x100000}, {0x40000, -0xcb000, 0}, 5}},
    {{0x1000, {0, 0x1400, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x78000, 0}, 8},
     {0x1000, {0, -0x1400, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, -0x68000, 0}, 9},
     {0x1000, {0, 0x1400, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, -0x68000, 0}, 9}}};
void Floater::AdvanceDiagonalShuttleFalling() {
    BOOL hasReachedTargetHorizontal;
    BOOL hasReachedTargetVertical;
    hasReachedTargetHorizontal =
        ApproachTargetValue(&mPos.x, mTargetPos.x, mVelocity.x < 0 ? -mVelocity.x : mVelocity.x);
    hasReachedTargetVertical = ApproachTargetValue(&mPos.y, mTargetPos.y, mVelocity.y < 0 ? -mVelocity.y : mVelocity.y);
    if (hasReachedTargetHorizontal && hasReachedTargetVertical && mTargetPos.y == mBounds[2]) {
        mTargetPos.x = mBounds[0];
        mTargetPos.y = mBounds[3];
        {
            Vector towardFirstTarget = ComputeVectorDifference(mTargetPos, mPos);
            mVelocity.x = towardFirstTarget.x;
            mVelocity.y = towardFirstTarget.y;
            mVelocity.z = towardFirstTarget.z;
        }
        { Vector normalizedVelocity = mVelocity.Normalize(); }
        mVelocity.MultiplyInPlace(mSpeed);
        mSineAngle = 0;
    } else if (hasReachedTargetHorizontal && hasReachedTargetVertical && mTargetPos.y == mBounds[3]) {
        mTargetPos.x = mBounds[1];
        mTargetPos.y = mBounds[2];
        {
            Vector towardSecondTarget = ComputeVectorDifference(mTargetPos, mPos);
            mVelocity.x = towardSecondTarget.x;
            mVelocity.y = towardSecondTarget.y;
            mVelocity.z = towardSecondTarget.z;
        }
        { Vector normalizedVelocity = mVelocity.Normalize(); }
        mVelocity.MultiplyInPlace(mSpeed);
        mSineAngle = 0;
    }
    if (mVelocity.x > 0) {
        ApproachTargetAngle(&mRotation.mAngleY, 0x3000, 0x200);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, -0x3000, 0x200);
    }
    StartSquashOrPushOnContact();
}
void Floater::StartDiagonalShuttleRising() {
    s32 distanceToMaxCorner;
    s32 distanceToMinCorner;
    mVelocity.x = mStartVelocity.x;
    mVelocity.y = mStartVelocity.y;
    mVelocity.z = mStartVelocity.z;
    mSpeed = ComputeVelocityMagnitude(&mVelocity);
    mRotation.mAngleY = 0;
    Vector maxCorner(mBounds[1], mBounds[3], 0);
    Vector minCorner(mBounds[0], mBounds[2], 0);
    {
        Vector toMaxCorner = ComputeVectorDifference(maxCorner, mPos);
        distanceToMaxCorner = toMaxCorner.ComputeLength();
    }
    {
        Vector toMinCorner = ComputeVectorDifference(minCorner, mPos);
        distanceToMinCorner = toMinCorner.ComputeLength();
    }
    if (distanceToMinCorner < distanceToMaxCorner) {
        mTargetPos.x = maxCorner.x;
        mTargetPos.y = maxCorner.y;
        mTargetPos.z = maxCorner.z;
    } else {
        mTargetPos.x = minCorner.x;
        mTargetPos.y = minCorner.y;
        mTargetPos.z = minCorner.z;
    }
    {
        Vector toTarget = ComputeVectorDifference(mTargetPos, mPos);
        mVelocity.x = toTarget.x;
        mVelocity.y = toTarget.y;
        mVelocity.z = toTarget.z;
    }
    if (!mVelocity.TryNormalize()) {
        mVelocity.x = mStartVelocity.x;
        mVelocity.y = mStartVelocity.y;
        mVelocity.z = mStartVelocity.z;
    } else {
        mVelocity.MultiplyInPlace(mSpeed);
    }
    mHandlerFunc = HandlerForGroup1(HANDLER_ADVANCE_DIAGONAL_SHUTTLE_RISING);
}

void Floater::AdvanceDiagonalShuttleRising() {
    BOOL hasReachedTargetHorizontal;
    BOOL hasReachedTargetVertical;
    hasReachedTargetHorizontal =
        ApproachTargetValue(&mPos.x, mTargetPos.x, mVelocity.x < 0 ? -mVelocity.x : mVelocity.x);
    hasReachedTargetVertical = ApproachTargetValue(&mPos.y, mTargetPos.y, mVelocity.y < 0 ? -mVelocity.y : mVelocity.y);
    if (hasReachedTargetHorizontal && hasReachedTargetVertical && mTargetPos.y == mBounds[2]) {
        mTargetPos.x = mBounds[1];
        mTargetPos.y = mBounds[3];
        {
            Vector towardMinCorner = ComputeVectorDifference(mTargetPos, mPos);
            mVelocity.x = towardMinCorner.x;
            mVelocity.y = towardMinCorner.y;
            mVelocity.z = towardMinCorner.z;
        }
        { Vector normalizedVelocity = mVelocity.Normalize(); }
        mVelocity.MultiplyInPlace(mSpeed);
        mSineAngle = 0;
    } else if (hasReachedTargetHorizontal && hasReachedTargetVertical && mTargetPos.y == mBounds[3]) {
        mTargetPos.x = mBounds[0];
        mTargetPos.y = mBounds[2];
        {
            Vector towardMaxCorner = ComputeVectorDifference(mTargetPos, mPos);
            mVelocity.x = towardMaxCorner.x;
            mVelocity.y = towardMaxCorner.y;
            mVelocity.z = towardMaxCorner.z;
        }
        { Vector normalizedVelocity = mVelocity.Normalize(); }
        mVelocity.MultiplyInPlace(mSpeed);
        mSineAngle = 0;
    }
    if (mVelocity.x > 0) {
        ApproachTargetAngle(&mRotation.mAngleY, 0x3000, 0x200);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, -0x3000, 0x200);
    }
    StartSquashOrPushOnContact();
}
void Floater::StartEdgesClockwise() {
    mRotation.mAngleY = 0;
    mVelocity.x = mStartVelocity.x;
    mVelocity.y = mStartVelocity.y;
    mVelocity.z = mStartVelocity.z;
    mHandlerFunc = AdvanceEdgesClockwiseFunc();
}

void Floater::AdvanceEdgesClockwise() {
    s32 horizontalVelocity;
    s32 verticalVelocity;
    horizontalVelocity = mVelocity.x;
    if (horizontalVelocity < 0 && mPos.x < -0x68000) {
        mVelocity.y = -horizontalVelocity;
        mVelocity.x = 0;
    } else if (horizontalVelocity > 0 && mPos.x > 0x68000) {
        mVelocity.y = -horizontalVelocity;
        mVelocity.x = 0;
    }
    verticalVelocity = mVelocity.y;
    if (verticalVelocity < 0 && mPos.y < 0x20000) {
        mVelocity.x = verticalVelocity;
        mVelocity.y = 0;
    } else if (verticalVelocity > 0 && mPos.y > 0xc0000) {
        mVelocity.x = verticalVelocity;
        mVelocity.y = 0;
    }
    AddVelocityToPosition(&mPos, &mVelocity);
    if (mVelocity.x > 0) {
        ApproachTargetAngle(&mRotation.mAngleY, 0x3000, 0x200);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, -0x3000, 0x200);
    }
    StartSquashOrPushOnContact();
}

void Floater::StartEdgesCounterclockwise() {
    mRotation.mAngleY = 0;
    mVelocity.x = mStartVelocity.x;
    mVelocity.y = mStartVelocity.y;
    mVelocity.z = mStartVelocity.z;
    mHandlerFunc = &Floater::AdvanceEdgesCounterclockwise;
}

s32 gIsScorePopupEnabled;
void *gUnreadFloaterStartArgument;
s32 gScore;
void Floater::AdvanceEdgesCounterclockwise() {
    s32 horizontalVelocity;
    s32 verticalVelocity;
    horizontalVelocity = mVelocity.x;
    if (horizontalVelocity < 0 && mPos.x < -0x68000) {
        mVelocity.y = horizontalVelocity;
        mVelocity.x = 0;
    } else if (horizontalVelocity > 0 && mPos.x > 0x68000) {
        mVelocity.y = horizontalVelocity;
        mVelocity.x = 0;
    }
    verticalVelocity = mVelocity.y;
    if (verticalVelocity < 0 && mPos.y < -0xc8000) {
        mVelocity.x = -verticalVelocity;
        mVelocity.y = 0;
    } else if (verticalVelocity > 0 && mPos.y > -0x20000) {
        mVelocity.x = -verticalVelocity;
        mVelocity.y = 0;
    }
    AddVelocityToPosition(&mPos, &mVelocity);
    if (mVelocity.x > 0) {
        ApproachTargetAngle(&mRotation.mAngleY, 0x3000, 0x200);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, -0x3000, 0x200);
    }
    StartSquashOrPushOnContact();
}
void Floater::StartDodge() {
    mRotation.mAngleY = 0;
    mTimer = ((AdvanceRandomAndSetCallerShifted() * 45) >> 12) + 15;
    mTargetPos.x = mPos.x;
    mTargetPos.y = mPos.y;
    mTargetPos.z = mPos.z;
    mVelocity.x = mStartVelocity.x;
    mVelocity.y = mStartVelocity.y;
    mVelocity.z = mStartVelocity.z;
    mHandlerFunc = HandlerForGroup1(HANDLER_ADVANCE_DODGE);
}

void Floater::AdvanceDodge() {
    BOOL hasReachedTargetHorizontal;
    BOOL hasReachedTargetVertical;
    s32 velocityDotOffset;
    s32 clampedX;
    s32 clampedY;
    s32 speed;
    s32 deltaX;
    s32 nearestDistance;
    s32 distance;
    ContactTarget *nearestTarget;
    s32 targetIndex;
    Vector *vectorPtr;
    if (mIsBumped) {
        ApproachTargetValue(&mTargetPos.x, mPos.x, 0x1000);
        ApproachTargetValue(&mTargetPos.y, mPos.y, 0x1000);
    }
    hasReachedTargetHorizontal =
        ApproachTargetValue(&mPos.x, mTargetPos.x, mVelocity.x < 0 ? -mVelocity.x : mVelocity.x);
    hasReachedTargetVertical = ApproachTargetValue(&mPos.y, mTargetPos.y, mVelocity.y < 0 ? -mVelocity.y : mVelocity.y);
    if (hasReachedTargetHorizontal) {
        mVelocity.x = 0;
    }
    if (hasReachedTargetVertical) {
        mVelocity.y = 0;
    }
    if (hasReachedTargetHorizontal && hasReachedTargetVertical && ApproachTargetAngle(&mRotation.mAngleY, 0, 0x200) &&
        ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        Vector nearestPoint;
        nearestTarget = NULL;
        nearestDistance = 0x20000;
        for (targetIndex = 0; targetIndex < gContactTargetCount; targetIndex++) {
            if (gContactTargets[targetIndex]->IsContactable()) {
                vectorPtr = gContactTargets[targetIndex]->GetPosition();
                Vector targetPos;
                targetPos.x = vectorPtr->x;
                targetPos.y = vectorPtr->y;
                targetPos.z = vectorPtr->z;
                Vector offsetFromTarget = ComputeVectorDifference(mPos, targetPos);
                vectorPtr = gContactTargets[targetIndex]->GetVelocity();
                Vector targetVelocity;
                targetVelocity.x = vectorPtr->x;
                targetVelocity.y = vectorPtr->y;
                targetVelocity.z = vectorPtr->z;
                if (targetVelocity.TryNormalize()) {
                    Vector closestPoint;
                    velocityDotOffset = targetVelocity.ComputeDotProduct(offsetFromTarget);
                    if (velocityDotOffset > 0) {
                        CopyVec3ToVector(&closestPoint, ComputeVectorSum(targetPos, targetVelocity.ComputeMultiplied(
                                                                                        velocityDotOffset)));
                        distance = mPos.ComputeDistanceTo(&closestPoint);
                        if (distance < nearestDistance) {
                            nearestDistance = distance;
                            nearestTarget = gContactTargets[targetIndex];
                            nearestPoint.x = closestPoint.x;
                            nearestPoint.y = closestPoint.y;
                            nearestPoint.z = closestPoint.z;
                        }
                    }
                }
            }
        }
        if (nearestTarget) {
            Vector awayFromPoint = ComputeVectorDifference(mPos, nearestPoint);
            if (!awayFromPoint.TryNormalize()) {
                awayFromPoint.x = 0x1000;
                awayFromPoint.y = 0;
                awayFromPoint.z = 0;
            }
            CopyVec3ToVector(&mTargetPos, ComputeVectorSum(mPos, awayFromPoint.ComputeMultiplied(0x40000)));
            clampedX = mTargetPos.x;
            if (clampedX < -0x68000) {
                clampedX = -0x68000;
            } else if (clampedX > 0x68000) {
                clampedX = 0x68000;
            }
            mTargetPos.x = clampedX;
            clampedY = mTargetPos.y;
            if (clampedY < -0xa8000) {
                clampedY = -0xa8000;
            } else if (clampedY > 0xa0000) {
                clampedY = 0xa0000;
            }
            mTargetPos.y = clampedY;
            Vector toDestination = ComputeVectorDifference(mTargetPos, mPos);
            speed = VEC_Mag(&mStartVelocity);
            if (toDestination.TryNormalize()) {
                CopyVec3ToVector(&mVelocity, toDestination.ComputeMultiplied(speed));
            } else {
                speed = MUL_FIXED12_ROUNDED(speed, 0xb50);
                mVelocity.x = speed;
                mVelocity.y = speed;
            }
            mTimer = ((AdvanceRandomAndSetCallerShifted() * 45) >> 12) + 15;
        }
    } else {
        deltaX = mTargetPos.x - mPos.x;
        if (deltaX > 0) {
            ApproachTargetAngle(&mRotation.mAngleY, 0x3000, 0x200);
        } else if (deltaX < 0) {
            ApproachTargetAngle(&mRotation.mAngleY, -0x3000, 0x200);
        }
    }
    StartSquashOrPushOnContact();
}

void Floater::StartSquash() {
    s32 screenColumn;
    s32 screenRow;
    mSineAngle = 0;
    StartSoundWithPanFromFixedX(NCS_SE_MGS_MUGYU, mPos.x + 0x80000);
    if ((u16) (gEndFadeProcess->mKindNumber + 0xfe99) <= 1) {
        gFirstCamera->ProjectToScreenInts(&mPos, &screenColumn, &screenRow);
        PlaneVector screenPos(screenColumn << 12, screenRow << 12);
        StartCounterAddToken(screenPos, mContactPlayerIndex, 1);
    }
    mHandlerFunc = &Floater::AdvanceSquash;
}

void Floater::AdvanceSquash() {
    s32 tableIndex;
    s32 squashWidth;
    s32 squashHeight;
    if (mSineAngle < 0x4000) {
        mSineAngle = mSineAngle + 0x400;
        tableIndex = (u16) mSineAngle >> 4;
        squashWidth = MUL_FIXED12_ROUNDED((FX_SinCosTable_[tableIndex * 2] >> 1) + 0x1000, 0x1400);
        mScaleFactors.x = squashWidth;
        squashHeight = MUL_FIXED12_ROUNDED((FX_SinCosTable_[tableIndex * 2 + 1] >> 1) + 0x800, 0x1400);
        mScaleFactors.y = squashHeight;
        mScaleFactors.z = squashWidth;
    } else {
        StartSoundWithPanFromFixedX(NCS_SE_MGS_KIERU, mPos.x + 0x80000);
        AddScoreAndPark();
    }
}

void Floater::AddScoreAndPark() {
    s32 screenColumn;
    s32 screenRow;
    ParticleEmitter *firstCreated;
    ParticleEmitter *secondCreated;
    s32 scaleShifted;
    Camera *camera;
    u16 kindNumber;
    {
        Vector firstCreatePos(mPos.x, mPos.y, mPos.z);
        firstCreated = CreateEmitterAt(9, &firstCreatePos);
    }
    {
        Vector secondCreatePos(mPos.x, mPos.y, mPos.z);
        secondCreated = CreateEmitterAt(10, &secondCreatePos);
    }
    scaleShifted = (mScale << 28) >> 16;
    if (firstCreated) {
        firstCreated->mStartSize = scaleShifted;
    }
    if (secondCreated) {
        firstCreated->mStartSize = scaleShifted;
    }
    ApproachTargetValue(&gActiveFloaterCount, 0, 1);
    ApproachTargetValue(&gScore, 0x270f, 1);
    if (gIsScorePopupEnabled) {
        kindNumber = gEndFadeProcess->mKindNumber;
        if (mPos.y > 0) {
            camera = (u16) (kindNumber + 0xfe99) <= 1 ? gSecondCamera : gSceneSecondCamera;
            camera->ProjectToScreenInts(&mPos, &screenColumn, &screenRow);
            screenRow = screenRow - (GetScreenGap() + 192);
        } else {
            camera = (u16) (kindNumber + 0xfe99) <= 1 ? gFirstCamera : gSceneFirstCamera;
            camera->ProjectToScreenInts(&mPos, &screenColumn, &screenRow);
        }
        screenRow = screenRow - 32;
        if (IsKindNumberInOv128Range(kindNumber)) {
            AddNumberPopup(screenColumn << 12, screenRow << 12, (s16) gScore);
        }
    }
    EnterParkedState();
}
void Floater::EnterParkedState() {
    mHandlerFunc = &Floater::NopHandler;
}

ContactTarget *gContactTargets[4];
void Floater::NopHandler() {}

void Floater::AdvanceHandlerAnimationAndMatrix() {
    (this->*mHandlerFunc)();
    mModel.mFrameIndexCounter.AdvanceFrame();
    RefreshModelMatrix();
}

void Floater::DrawModelUnlessParked() {
    if (mHandlerFunc == &Floater::NopHandler) {
        return;
    }
    Vector scale = mScaleFactors.ComputeMultiplied(mScale);
    mModel.DrawWithScale(&scale);
}

void Floater::RefreshModelMatrix() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    mModel.mDrawMatrix = gScratchMatrix;
}

static inline void AddOffsetToVector(Vector *position, const Vec3 &offset) {
    VEC_Add(position, &offset, position);
}

static inline void SubtractVectorInPlace(Vector *minuend, const Vec3 &subtrahend) {
    VEC_Subtract(minuend, &subtrahend, minuend);
}

void Floater::StartSquashOrPushOnContact() {
    ContactTarget *contactTarget;
    s32 targetIndex;
    s32 contactRadius;
    s32 i;
    s32 offsetAndVelocityLength;
    contactRadius = (((s64) mScale * 0x12000 + 0x800) >> 12);
    for (i = 0; i < gContactTargetCount; i++) {
        if (GetParticipantRandomSeed(gOwnParticipantIndex) & 1) {
            targetIndex = i;
        } else {
            targetIndex = gContactTargetCount - i - 1;
        }
        if (!gContactTargets[targetIndex]->IsContactable()) {
            continue;
        }
        Vector offset = ComputeVectorDifference(*gContactTargets[targetIndex]->GetPosition(), mPos);
        offset.y = offset.y - (contactRadius >> 1);
        if (offset.y < 0) {
            if (offset.y > -0x18000) {
                offset.y = 0;
            } else {
                offset.y = offset.y + 0x18000;
            }
        } else if (offset.x > 0x2000) {
            offset.x = offset.x - 0x2000;
        } else if (offset.x < -0x2000) {
            offset.x = offset.x + 0x2000;
        } else {
            offset.x = 0;
        }
        Vector relativeVelocity = ComputeVectorDifference(*gContactTargets[targetIndex]->GetVelocity(), mVelocity);
        offsetAndVelocityLength = VEC_Mag(&ComputeVectorSum(offset, relativeVelocity));
        if (offsetAndVelocityLength <= contactRadius) {
            if (!offset.TryNormalize()) {
                gContactTargets[targetIndex]->mRequestCode = CONTACT_TARGET_REQUEST_RISE_WITH_SOUND;
                contactTarget = gContactTargets[targetIndex];
                contactTarget->mContactPos.x = mPos.x;
                contactTarget->mContactPos.y = mPos.y;
                contactTarget->mContactPos.z = mPos.z;
                mContactPlayerIndex = gContactTargets[targetIndex]->GetPlayerIndex();
                StartSquash();
                return;
            }
            Vector upDirection(0, 0x1000, 0);
            if (upDirection.ComputeDotProduct(offset) > 0) {
                gContactTargets[targetIndex]->mRequestCode = CONTACT_TARGET_REQUEST_RISE_WITH_SOUND;
                contactTarget = gContactTargets[targetIndex];
                contactTarget->mContactPos.x = mPos.x;
                contactTarget->mContactPos.y = mPos.y;
                contactTarget->mContactPos.z = mPos.z;
                mContactPlayerIndex = gContactTargets[targetIndex]->GetPlayerIndex();
                StartSquash();
                return;
            }
            gContactTargets[targetIndex]->mRequestCode = CONTACT_TARGET_REQUEST_HURT_WITH_PUSH;
            contactTarget = gContactTargets[targetIndex];
            contactTarget->mContactPos.x = mPos.x;
            contactTarget->mContactPos.y = mPos.y;
            contactTarget->mContactPos.z = mPos.z;
        }
    }
}

void Floater::StartSquashOnLandingFromAbove() {
    ContactTarget *contactTarget;
    s32 contactRadius;
    s32 i;
    s32 offsetAndVelocityLength;
    contactRadius = (((s64) mScale * 0x12000 + 0x800) >> 12);
    for (i = 0; i < gContactTargetCount; i++) {
        if (!gContactTargets[i]->IsContactable()) {
            continue;
        }
        Vector offset = ComputeVectorDifference(*gContactTargets[i]->GetPosition(), mPos);
        offset.y = offset.y - (contactRadius >> 1);
        if (offset.y < 0) {
            if (offset.y > -0x18000) {
                offset.y = 0;
            } else {
                offset.y = offset.y + 0x18000;
            }
        } else if (offset.x > 0x2000) {
            offset.x = offset.x - 0x2000;
        } else if (offset.x < -0x2000) {
            offset.x = offset.x + 0x2000;
        } else {
            offset.x = 0;
        }
        Vector relativeVelocity = ComputeVectorDifference(*gContactTargets[i]->GetVelocity(), mVelocity);
        offsetAndVelocityLength = VEC_Mag(&ComputeVectorSum(offset, relativeVelocity));
        if (offsetAndVelocityLength <= contactRadius) {
            if (!offset.TryNormalize()) {
                gContactTargets[i]->mRequestCode = CONTACT_TARGET_REQUEST_RISE_WITH_SOUND;
                contactTarget = gContactTargets[i];
                contactTarget->mContactPos.x = mPos.x;
                contactTarget->mContactPos.y = mPos.y;
                contactTarget->mContactPos.z = mPos.z;
                mContactPlayerIndex = gContactTargets[i]->GetPlayerIndex();
                StartSquash();
            }
            Vector upDirection(0, 0x1000, 0);
            if (upDirection.ComputeDotProduct(offset) > 0 && relativeVelocity.y < 0) {
                gContactTargets[i]->mRequestCode = CONTACT_TARGET_REQUEST_RISE_WITH_SOUND;
                contactTarget = gContactTargets[i];
                contactTarget->mContactPos.x = mPos.x;
                contactTarget->mContactPos.y = mPos.y;
                contactTarget->mContactPos.z = mPos.z;
                mContactPlayerIndex = gContactTargets[i]->GetPlayerIndex();
                StartSquash();
                return;
            }
        }
    }
}

BOOL Floater::IsBumpable() {
    BOOL isBumpable = FALSE;
    BOOL isNotFlyingAway = mHandlerFunc != &Floater::AdvanceFlyAwayThenPark;
    if (isNotFlyingAway) {
        BOOL isNotDodgeTilted = TRUE;
        BOOL isNotDodging = mHandlerFunc != AdvanceDodge2Func();
        if (!isNotDodging) {
            if (mRotation.mAngleY != 0) {
                isNotDodgeTilted = FALSE;
            }
        }
        if (isNotDodgeTilted) {
            isBumpable = TRUE;
        }
    }
    return isBumpable;
}

const FloaterParams gRandomStartRecords[4][4] = {
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, 0x78000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {0x68000, 0x78000, 0}, 2},
     {0x1000, {0x1000, 0x1000, 0}, {-0x68000, 0x68000, 0x18000, 0x78000}, {0x68000, 0x78000, 0}, 4},
     {0x1000, {0, -0x1000, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, 0x78000, 0}, 8}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x78000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {-0x68000, 0x78000, 0}, 2},
     {0x1000, {0x1000, 0x1000, 0}, {-0x68000, 0x68000, 0x18000, 0x78000}, {-0x68000, 0x78000, 0}, 4},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x78000, 0}, 8}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, 0x18000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {0x68000, 0x18000, 0}, 2},
     {0x1000, {0x1000, 0x1000, 0}, {-0x68000, 0x68000, -0x18000, 0x18000}, {0x68000, 0x18000, 0}, 4},
     {0x1000, {-0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, 0x18000, 0}, 8}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x18000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {-0x68000, 0x18000, 0}, 2},
     {0x1000, {0x1000, 0x1000, 0}, {-0x68000, 0x68000, -0x18000, 0x18000}, {-0x68000, 0x18000, 0}, 4},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x18000, 0}, 8}}};
s32 gUsedStartRowIndices[3];
s32 gActiveFloaterCount;
s32 gStartLayoutIndex;
AnimationFile gFloaterAnimationFile(0xdc01);
Floater *gFloaters;
s32 gContactTargetCount;
const FloaterParams gLateAppearRecords[9][5] = {
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, 0x78000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {0x68000, 0x78000, 0}, 2},
     {0x1000, {0x1000, 0x1000, 0}, {-0x68000, 0x68000, 0x18000, 0x78000}, {0x68000, 0x78000, 0}, 4},
     {0x1000, {0, -0x1000, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, 0x78000, 0}, 8},
     {0x1000, {-0x1000, -0x1000, 0}, {-0x68000, 0x68000, 0x30000, 0x78000}, {0x68000, 0x78000, 0}, 7}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x78000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {-0x68000, 0x78000, 0}, 2},
     {0x1000, {0x1000, 0x1000, 0}, {-0x68000, 0x68000, 0x18000, 0x78000}, {-0x68000, 0x78000, 0}, 4},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x78000, 0}, 8},
     {0x1000, {-0x1000, -0x1000, 0}, {-0x68000, 0x68000, 0x30000, 0x78000}, {-0x68000, 0x78000, 0}, 6}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, 0x18000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {0x68000, 0x18000, 0}, 2},
     {0x1000, {0x1000, 0x1000, 0}, {-0x68000, 0x68000, -0x18000, 0x18000}, {0x68000, 0x18000, 0}, 4},
     {0x1000, {-0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, 0x18000, 0}, 8},
     {0x1000, {-0x1000, -0x1000, 0}, {-0x68000, 0x68000, 0x18000, 0x90000}, {0x68000, 0x18000, 0}, 6}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x18000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {-0x68000, 0x18000, 0}, 2},
     {0x1000, {0x1000, 0x1000, 0}, {-0x68000, 0x68000, -0x18000, 0x18000}, {-0x68000, 0x18000, 0}, 4},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, 0x18000, 0}, 8},
     {0x1000, {-0x1000, -0x1000, 0}, {-0x68000, 0x68000, 0x18000, 0x90000}, {-0x68000, 0x18000, 0}, 7}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, -0x18000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {0x68000, -0x18000, 0}, 2},
     {0x1000, {0x1000, 0x1000, 0}, {-0x68000, 0x68000, -0x48000, -0x18000}, {0x68000, -0x18000, 0}, 4},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, -0x18000, 0}, 9},
     {0x1000, {-0x1000, -0x1000, 0}, {-0x68000, 0x68000, -0xc0000, -0x18000}, {0x68000, -0x18000, 0}, 7}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, -0x18000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x60000, 0x60000}, {-0x68000, -0x18000, 0}, 2},
     {0x1000, {0x1000, 0x1000, 0}, {-0x68000, 0x68000, -0x48000, -0x18000}, {-0x68000, -0x18000, 0}, 4},
     {0x1000, {-0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, -0x18000, 0}, 9},
     {0x1000, {-0x1000, -0x1000, 0}, {-0x68000, 0x68000, -0xc0000, -0x18000}, {-0x68000, -0x18000, 0}, 6}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, -0xc0000, 0}, 1},
     {0x1000, {0, 0x1000, 0}, {-0xc0000, 0xc0000, -0x8000, 0x60000}, {0x68000, -0xc0000, 0}, 2},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, -0xc0000, 0}, 1},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0x68000, -0xc0000, 0}, 9},
     {0x1000, {-0x1000, -0x1000, 0}, {-0x68000, 0x68000, -0xc0000, -0x18000}, {0x68000, -0xc0000, 0}, 6}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, -0xc0000, 0}, 1},
     {0x1000, {0x1000, 0x1000, 0}, {-0xc0000, 0xc0000, -0x8000, 0x60000}, {-0x68000, -0xc0000, 0}, 2},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, -0xc0000, 0}, 1},
     {0x1000, {-0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {-0x68000, -0xc0000, 0}, 9},
     {0x1000, {-0x1000, -0x1000, 0}, {-0x68000, 0x68000, -0xc0000, -0x18000}, {-0x68000, -0xc0000, 0}, 7}},
    {{0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0xc0000, 0}, 1},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0x90000, 0}, 1},
     {0x1000, {0x1000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0x60000, 0}, 1},
     {0x1000, {0x2000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0x60000, 0}, 0xa},
     {0x1000, {0x2000, 0, 0}, {-0xc0000, 0xc0000, -0xc0000, 0xc0000}, {0, -0x30000, 0}, 0xa}}};
BOOL Floater::TryInitFloaters(s32 floaterCount) {
    s32 i;
    gIsScorePopupEnabled = 0;
    gFloaterCount = floaterCount;
    gActiveFloaterCount = floaterCount;
    gFloaters = this;
    gContactTargetCount = 0;
    for (i = 0; i < gFloaterCount; i++) {
        if (!gFloaters[i].TryInitModelAndAnimation()) {
            return FALSE;
        }
    }
    return TRUE;
}

void ClearScoreAndStartFloaters(void *unreadValue, s32 layoutIndex) {
    s32 i;
    s32 j;
    s32 startRow;
    s32 startColumn;
    s32 floaterCount = gFloaterCount;
    gStartLayoutIndex = layoutIndex;
    gUnreadFloaterStartArgument = unreadValue;
    gActiveFloaterCount = floaterCount;
    gScore = 0;
    for (i = 0; i < gFloaterCount; i++) {
        if (i < 3) {
            gFloaters[i].mSineAngle = 0;
            gFloaters[i].StartFromSideAtGameStart(&gStartLayouts[gStartLayoutIndex][i]);
            gFloaters[i].RefreshModelMatrix();
        } else {
            startRow = (AdvanceRandomAndSetCallerShifted() << 2) >> 12;
            startColumn = (AdvanceRandomAndSetCallerShifted() << 2) >> 12;
            for (j = 0; j < i - 3; j++) {
                if (startRow == gUsedStartRowIndices[j]) {
                    startRow = (AdvanceRandomAndSetCallerShifted() << 2) >> 12;
                    j = 0;
                }
            }
            gUsedStartRowIndices[i - 3] = startRow;
            gFloaters[i].mSineAngle = 0;
            gFloaters[i].StartFromSideAtGameStart(&gRandomStartRecords[startRow][startColumn]);
            gFloaters[i].RefreshModelMatrix();
        }
    }
}

void AdvanceFloatersAndPushApart() {
    s32 i;
    s32 j;
    s32 k;
    Vector *firstPos;
    Vector *firstVelocity;
    s32 otherIndex;
    Vector *secondPos;
    Floater *secondFloater;
    for (i = 0; i < gFloaterCount; i++) {
        gFloaters[i].AdvanceHandlerAnimationAndMatrix();
    }

    for (j = 0; j < gFloaterCount; j++) {
        gFloaters[j].mIsBumped = 0;
    }

    for (k = 0; k < gFloaterCount; k++) {
        if (!gFloaters[k].IsBumpable()) {
            continue;
        }
        firstPos = &gFloaters[k].mPos;
        firstVelocity = &gFloaters[k].mVelocity;
        for (otherIndex = k + 1; otherIndex < gFloaterCount; otherIndex++) {
            if (gFloaters[otherIndex].IsBumpable()) {
                secondFloater = &gFloaters[otherIndex];
                secondPos = &gFloaters[otherIndex].mPos;
                Vector offset = ComputeVectorDifference(*firstPos, *secondPos);
                Vector velocityDifference = ComputeVectorDifference(*firstVelocity, secondFloater->mVelocity);
                if (offset.ComputeLength() < 0x12000 && velocityDifference.ComputeLength() < 0x100 &&
                    offset.TryNormalize()) {
                    AddOffsetToVector(firstPos, offset);
                    SubtractVectorInPlace(secondPos, offset);
                    gFloaters[k].mIsBumped = 1;
                    gFloaters[otherIndex].mIsBumped = 1;
                }
            }
        }
    }
}

void DrawFloaters() {
    s32 i;
    for (i = 0; i < gFloaterCount; i++) {
        gFloaters[i].DrawModelUnlessParked();
    }
}
void StartParkedFloaterFromLateRecords() {
    s32 i;
    s32 row;
    s32 column;
    for (i = 0; i < gFloaterCount; i++) {
        if (gFloaters[i].mHandlerFunc == &Floater::NopHandler) {
            row = (AdvanceRandomAndSetCallerShifted() * 9) >> 12;
            column = (AdvanceRandomAndSetCallerShifted() * 5) >> 12;
            gFloaters[i].StartFromSideDuringPlay(&gLateAppearRecords[row][column]);
            ApproachTargetValue(&gActiveFloaterCount, gFloaterCount, 1);
            return;
        }
    }
}
inline FloaterFn Floater::AdvanceReflectVerticallyFunc() {  // PORT: by value, was a reference to a temporary
    return &Floater::AdvanceReflectVertically;
}
inline FloaterFn Floater::AdvanceSquashFunc() {  // PORT: by value, was a reference to a temporary
    return &Floater::AdvanceSquash;
}
inline FloaterFn Floater::NopHandler2Func() {  // PORT: by value, was a reference to a temporary
    return &Floater::NopHandler;
}
inline FloaterFn Floater::AdvanceEdgesClockwiseFunc() {  // PORT: by value, was a reference to a temporary
    return &Floater::AdvanceEdgesClockwise;
}
void StartParkedFloaterFromEarlyRecords() {
    s32 i;
    s32 row;
    s32 column;
    for (i = 0; i < gFloaterCount; i++) {
        if (gFloaters[i].mHandlerFunc ==
            &Floater::NopHandler) {
            row = (AdvanceRandomAndSetCallerShifted() * 9) >> 12;
            column = (AdvanceRandomAndSetCallerShifted() << 1) >> 12;
            gFloaters[i].StartFromSideDuringPlay(&gEarlyAppearRecords[row][column]);
            ApproachTargetValue(&gActiveFloaterCount, gFloaterCount, 1);
            return;
        }
    }
}

inline FloaterFn Floater::HandlerForGroup2(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_ADVANCE_FLY_AWAY_THEN_PARK ? &Floater::AdvanceFlyAwayThenPark
           : &Floater::AdvanceApproachAtGameStart;
}
inline FloaterFn Floater::AdvanceDodge2Func() {  // PORT: by value, was a reference to a temporary
    return &Floater::AdvanceDodge;
}
void StartAllFloatersFlyAway() {
    s32 i;
    for (i = 0; i < gFloaterCount; i++) {
        gFloaters[i].StartFlyAway();
    }
}

BOOL IsEveryFloaterParked() {
    s32 i;
    for (i = 0; i < gFloaterCount; i++) {
        if (!(gFloaters[i].mHandlerFunc == Floater::NopHandlerFunc())) {
            return FALSE;
        }
    }
    return TRUE;
}
ContactTarget::ContactTarget() {
    mRequestCode = 0;
}

s32 ContactTarget::GetPlayerIndex() {
    return 0;
}
