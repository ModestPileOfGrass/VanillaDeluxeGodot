#pragma once

#include "types.h"
#include "fixed_vector_math_4.h"
#include "fixed12.h"

typedef struct MtxFx43 MtxFx43;
typedef struct SPLManager SPLManager;
typedef struct ParticleEmitter ParticleEmitter;
typedef struct ParticleInstance ParticleInstance;

typedef struct ParticleList {
    /* 00 */ ParticleInstance *mFront;
    /* 04 */ s32 mCount;
    /* 08 */ ParticleInstance *mBack;
} ParticleList;

#ifdef __cplusplus
extern "C" {
#endif

void UpdateSoundPlayers(void);
s32 LoadSoundGroupWithCharacterGroups(s32 a);
s32 LoadSoundGroupUnlessCurrent(s32 a);
void RestoreSoundHeapState(void);
void RestoreSoundHeapStateBy(s32 a);
void RestoreSoundHeapBaseState(void);
void InitFileSoundState(void);
s32 LoadSeqAndSaveHeapState(s32 a);
void CreateCaptureThreadAndStartEffect(void *a, s32 b);
void InitSoundArcOnMemoryAndSlots(u8 *a);
void InitSoundFromFileArchive(void);
void InitSoundAndCreateHeap(void *a, s32 b);
void EmitParticlesFromManagerList(SPLManager *a, ParticleEmitter *b);
ParticleEmitter *SPLManager_CreateEmitterWithCallback(SPLManager *mgr, s32 resourceId, Vec3 *pos, void *param,
                                                      void (*initCallback)(ParticleEmitter *, void *));
ParticleEmitter *SPLManager_CreateEmitter(SPLManager *mgr, s32 resourceId, Vec3 *pos);
void SPLManager_Draw(SPLManager *mgr, MtxFx43 *viewMatrix);

#ifdef __cplusplus
}
#endif

typedef struct MtxFx43 MtxFx43;

#ifdef __cplusplus
extern "C" {
#endif

struct ParticleEmitter;

typedef struct Unk0204f4e0H {
    /* 00 */ u32 mEmitShape : 4;
    /* 00 */ u32 mDrawKind : 2;
    /* 00 */ u32 mAxisSource : 2;
    /* 00 */ u32 mHasScaleAnim : 1;
    /* 00 */ u32 mHasColorAnim : 1;
    /* 00 */ u32 mHasAlphaAnim : 1;
    /* 00 */ u32 mHasTextureAnim : 1;
    /* 00 */ u32 mRandomAngleSpeed : 1;
    /* 00 */ u32 mRandomStartAngle : 1;
    /* 00 */ u32 mEndsAtDuration : 1;
    /* 00 */ u32 mFollowEmitter : 1;
    /* 00 */ u32 mHasChildren : 1;
    /* 00 */ u32 mRotateFuncIndex : 2;
    /* 00 */ u32 mPlaneDrawFuncIndex : 1;
    /* 00 */ u32 mRandomSecondTimeOffset : 1;
    /* 00 */ u32 mDrawChildrenFirst : 1;
    /* 00 */ u32 mHideParticles : 1;
    /* 00 */ u32 mTranslateByOffset : 1;
    /* 00 */ u32 mHasGravity : 1;
    /* 00 */ u32 mHasRandomMotion : 1;
    /* 00 */ u32 mHasMagnet : 1;
    /* 00 */ u32 mHasSpin : 1;
    /* 00 */ u32 mHasCollisionPlane : 1;
    /* 00 */ u32 mHasConvergence : 1;
    /* 00 */ u32 mFixedPolygonId : 1;
    /* 00 */ u32 mChildFixedPolygonId : 1;
} Unk0204f4e0H;

typedef struct Unk0204f4e0S {
    /* 00 */ u32 mStretchAmount : 24;
    /* 00 */ u32 mUScaleShift : 2;
    /* 00 */ u32 mVScaleShift : 2;
    /* 00 */ u32 mScaleMode : 3;
    /* 00 */ u32 mAlignToOffset : 1;
} Unk0204f4e0S;

typedef struct Unk0204f4e0R {
    /* 00 */ Unk0204f4e0H mFlags;
    /* 04 */ Vec3 mPositionOffset;
    /* 10 */ s32 mEmitRate;
    /* 14 */ s32 mEmitRadius;
    /* 18 */ s32 mEmitRadiusY;
    /* 1c */ s32 mEmitRadiusZ;
    /* 20 */ u16 mAxisX;
    /* 22 */ u16 mAxisY;
    /* 24 */ u16 mAxisZ;
    /* 26 */ u16 mColor;
    /* 28 */ s32 mRadialSpeed;
    /* 2c */ s32 mAxisSpeed;
    /* 30 */ s32 mStartSize;
    /* 34 */ s16 mWidthScale;
    /* 36 */ u16 mStartDelay;
    /* 38 */ s16 mAngleSpeedLow;
    /* 3a */ s16 mAngleSpeedHigh;
    /* 3c */ u16 mStartAngle;
    /* 3e */ u8 mEmitRateVariance;
    /* 3f */ u8 mUnk_3f;
    /* 40 */ u16 mEmitDuration;
    /* 42 */ u16 mLife;
    /* 44 */ u8 mSizeVariance;
    /* 45 */ u8 mLifeVariance;
    /* 46 */ u8 mSpeedVariance;
    /* 47 */ u8 mUnk_47;
    /* 48 */ u8 mEmitInterval;
    /* 49 */ u8 mBaseAlpha;
    /* 4a */ u8 mVelocityFactor;
    /* 4b */ u8 mTextureIndex;
    union {
        /* 4c */ Unk0204f4e0S mDrawParams;
        /* 4c */ u8 mSecondTimeLife;
    };
    /* 50 */ u32 mFlipU : 1;
    /* 50 */ u32 mFlipV : 1;
    /* 50 */ u32 mUnk_50_c : 3;
    /* 50 */ u32 mAxisFromViewMatrix : 1;
    /* 50 */ u32 mUnk_50_d : 26;
    /* 54 */ s16 mPlaneCenterX;
    /* 56 */ s16 mPlaneCenterYOrZ;
    /* 58 */ u8 mUnk_58[4];
    /* 5c */ u16 mEmitAngleY;
} Unk0204f4e0R;

typedef struct Unk0204f4e0A {
    /* 00 */ u16 mApplyBehaviors : 1;
    /* 00 */ u16 mHasScaleAnim : 1;
    /* 00 */ u16 mHasAlphaAnim : 1;
    /* 00 */ u16 mAngleMode : 2;
    /* 00 */ u16 mFollowEmitter : 1;
    /* 00 */ u16 mUseOwnColor : 1;
    /* 00 */ u16 mDrawKind : 2;
    /* 00 */ u16 mRotateFuncIndex : 2;
    /* 00 */ u16 mPlaneDrawFuncIndex : 1;
    /* 00 */ u16 mUnk_00_12 : 4;
    /* 02 */ s16 mVelocitySpread;
    /* 04 */ s16 mEndScale;
    /* 06 */ u16 mLife;
    /* 08 */ u8 mVelocityScale;
    /* 09 */ u8 mSizeScale;
    /* 0a */ u16 mColor;
    /* 0c */ u8 mEmitCount;
    /* 0d */ u8 mEmitStartLifeFraction;
    /* 0e */ u8 mEmitInterval;
    /* 0f */ u8 mTextureIndex;
    /* 10 */ u32 mUScaleShift : 2;
    /* 10 */ u32 mVScaleShift : 2;
    /* 10 */ u32 mFlipU : 1;
    /* 10 */ u32 mFlipV : 1;
    /* 10 */ u32 mAlignToOffset : 1;
    /* 10 */ u32 mUnk_10_f : 25;
    /* 14 */ s16 mVelocityYPerCall;
} Unk0204f4e0A;

typedef struct Unk02055298 Unk02055298;
typedef struct Unk020550e4 Unk020550e4;
typedef struct Unk0205500c Unk0205500c;
typedef struct Unk02054fb4 Unk02054fb4;
typedef struct Unk0204ff64G Unk0204ff64G;

typedef struct ParticleResource {
    /* 00 */ Unk0204f4e0R *mEmitterSettings;
    /* 04 */ Unk02055298 *mScaleAnim;
    /* 08 */ Unk020550e4 *mColorAnim;
    /* 0c */ Unk0205500c *mAlphaAnim;
    /* 10 */ Unk02054fb4 *mTextureAnim;
    /* 14 */ Unk0204f4e0A *mChildSettings;
    /* 18 */ Unk0204ff64G *mBehaviors;
    /* 1c */ u16 mBehaviorCount;
} ParticleResource;

typedef struct ParticleTextureParam {
    /* 00 */ u32 mFormat : 4;
    /* 00 */ u32 mSizeS : 4;
    /* 00 */ u32 mSizeT : 4;
    /* 00 */ u32 mWrapS : 2;
    /* 00 */ u32 mWrapT : 2;
    /* 00 */ u32 mColor0Transparent : 1;
    /* 00 */ u32 mSharesTexture : 1;
    /* 00 */ u32 mSharedTextureIndex : 8;
    /* 00 */ u32 mUnk_i : 6;
} ParticleTextureParam;

typedef struct ParticleTextureHeader {
    /* 00 */ s32 mUnk_00;
    /* 04 */ ParticleTextureParam mImageParam;
    /* 08 */ s32 mTextureSize;
    /* 0c */ s32 mPaletteOffset;
    /* 10 */ s32 mPaletteSize;
    /* 14 */ u8 mUnk_14[8];
    /* 1c */ s32 mBlockSize;
} ParticleTextureHeader;

typedef struct ParticleTexture {
    /* 00 */ ParticleTextureHeader *mHeader;
    /* 04 */ s32 mTextureVramAddr;
    /* 08 */ s32 mPaletteVramAddr;
    /* 0c */ ParticleTextureParam mParam;
    /* 10 */ u16 mWidth;
    /* 12 */ u16 mHeight;
} ParticleTexture;

typedef struct ParticleFileHeader {
    /* 00 */ u8 mUnk_00[8];
    /* 08 */ u16 mResCount;
    /* 0a */ u16 mTexCount;
} ParticleFileHeader;

typedef struct ParticleEmitter {
    /* 00 */ struct ParticleEmitter *mNext;
    /* 04 */ struct ParticleEmitter *mPrev;
    /* 08 */ ParticleList mParticles;
    /* 14 */ ParticleList mChildParticles;
    /* 20 */ ParticleResource *mResource;
    union {
        /* 24 */ u32 mUnk_24;
        struct {
            /* 24 */ u32 mIsEnded : 1;
            /* 24 */ u32 mEmitBlocked : 1;
            /* 24 */ u32 mSkipUpdate : 1;
            /* 24 */ u32 mSkipDraw : 1;
            /* 24 */ u32 mDelayElapsed : 1;
            /* 24 */ u32 mUnk_24_f : 27;
        };
    };
    /* 28 */ Vec3 mPosition;
    /* 34 */ Vec3 mOffsetStep;
    /* 40 */ Vec3 mBaseVelocity;
    /* 4c */ u16 mAge;
    /* 4e */ s16 mEmitRemainder;
    /* 50 */ Vec3s16 mAxis;
    /* 56 */ u16 mStartAngle;
    /* 58 */ s32 mEmitRate;
    /* 5c */ s32 mEmitRadius;
    /* 60 */ s32 mEmitRadiusY;
    /* 64 */ s32 mEmitRadiusZ;
    /* 68 */ s32 mRadialSpeed;
    /* 6c */ s32 mAxisSpeed;
    /* 70 */ s32 mStartSize;
    /* 74 */ u16 mStartLife;
    /* 76 */ u16 mColorTint;
    /* 78 */ u32 mPlaneYOverride;
    /* 7c */ s16 mTexCoordU;
    /* 7e */ s16 mTexCoordV;
    /* 80 */ s16 mChildTexCoordU;
    /* 82 */ s16 mChildTexCoordV;
    union {
        struct {
            /* 84 */ u8 mEmitInterval;
            /* 85 */ u8 mStartAlpha;
        };
        struct {
            /* 84 */ u32 mUnk_84_a : 16;
            /* 84 */ u32 mUpdateCycle : 3;
            /* 84 */ u32 mUnk_84_c : 13;
        };
    };
    /* 88 */ Vec3s16 mOrthoAxisA;
    /* 8e */ Vec3s16 mOrthoAxisB;
    /* 94 */ void (*mUpdateCallback)(struct ParticleEmitter *a, s32 b);
    /* 98 */ s32 mUnk_98;
    /* 9c */ s32 mUnk_9c;
    /* a0 */ u16 mEmitAngleY;
    /* a2 */ u16 mUnk_a2;
} ParticleEmitter;

typedef struct SPLManager {
    /* 00 */ void *(*mUnk_00)(u32);
    /* 04 */ ParticleList mUnk_04;
    /* 10 */ ParticleList mUnk_10;
    /* 1c */ ParticleList mUnk_1c;
    /* 28 */ ParticleResource *mResources;
    /* 2c */ ParticleTexture *mTextures;
    /* 30 */ u16 mResCount;
    /* 32 */ u16 mTexCount;
    /* 34 */ u16 mMaxEmitters;
    /* 36 */ u16 mMaxParticles;
    /* 38 */ u32 mUnk_0a : 6;
    /* 38 */ u32 mUnk_0b : 6;
    /* 38 */ u32 mUnk_0c : 6;
    /* 38 */ u32 mUnk_0d : 6;
    /* 38 */ u32 mUnk_0e : 1;
    /* 38 */ u32 mUnk_0f : 7;
    /* 3c */ s32 mMiscPolygonAttr;
    /* 40 */ ParticleEmitter *mRenderStateEmitter;
    /* 44 */ MtxFx43 *mRenderStateViewMatrix;
    /* 48 */ u16 mCurrentCycle;
} SPLManager;

void SPLManager_Update(SPLManager *mgr);
s32 SPLManager_UploadPalettes(SPLManager *mgr);
s32 SPLManager_UploadTextures(SPLManager *mgr);
s32 SPLManager_UploadPalettesEx(SPLManager *mgr, s32 (*vramAlloc)(s32, s32));
s32 SPLManager_UploadTexturesEx(SPLManager *mgr, s32 (*vramAlloc)(s32, s32));
void SPLManager_LoadResources(SPLManager *mgr, ParticleFileHeader *data);
SPLManager *SPLManager_Create(void *(*alloc)(u32), s32 maxEmitters, s32 maxParticles, s32 fixPolyId, u16 minPolyId,
                              u16 maxPolyId);
s32 SPLUtil_AllocPaletteVRAM(s32 size, s32 is4Pltt);
s32 SPLUtil_AllocTextureVRAM(s32 size, s32 is4x4);
void EmitParticlesWithManagerArg(SPLManager *a, ParticleEmitter *b, ParticleList *c);
void SPLManager_DoDraw(SPLManager *mgr);
void SPLManager_DrawChildParticles(SPLManager *mgr);
void SPLManager_DrawParticles(SPLManager *mgr);

#ifdef __cplusplus
}
#endif

typedef struct MtxFx43 MtxFx43;
typedef struct SPLManager SPLManager;

#ifdef __cplusplus
extern "C" {
#endif


typedef struct Unk0204ff64G {
    /* 00 */ void (*mApply)(void *a, ParticleInstance *b, Vec3 *c, struct ParticleEmitter *d);
    /* 04 */ void *mParams;
} Unk0204ff64G;

void SPLEmitter_Update(SPLManager *mgr, ParticleEmitter *emtr);

#ifdef __cplusplus
}
#endif

typedef struct MtxFx43 MtxFx43;
typedef struct ParticleTexture ParticleTexture;
typedef struct ParticleResource ParticleResource;
typedef struct SPLManager SPLManager;
typedef struct ParticleEmitter ParticleEmitter;
typedef struct ParticleInstance ParticleInstance;
typedef struct ParticleInstance ParticleInstance;

typedef u32 Unk02050aa4A;  // PORT: was an enum; the callers pass bit-field values

#ifdef __cplusplus
extern "C" {
#endif

extern void (*gSplRotateFunctions[])(s32 a, s32 b, MtxFx43 *c);
extern void (*gSplPlaneDrawFunctions[])(s32 a, s32 b, s32 c, s32 d);

void SPLEmitter_Init(ParticleEmitter *emtr, ParticleResource *res, Vec3 *pos);
void SPLUtil_SetTextureNop(void);
void SPLUtil_SetTexture(ParticleTexture *tex);
void SPLDraw_Child_DirectionalPolygon(SPLManager *mgr, ParticleInstance *ptcl);
void SPLDraw_DirectionalPolygon(SPLManager *mgr, ParticleInstance *ptcl);
void SPLDraw_Child_Polygon(SPLManager *mgr, ParticleInstance *ptcl);
void SPLDraw_Polygon(SPLManager *mgr, ParticleInstance *ptcl);

#ifdef __cplusplus
}
#endif

typedef struct SPLManager SPLManager;
typedef struct ParticleInstance ParticleInstance;

#ifdef __cplusplus
extern "C" {
#endif

void SPLDraw_Child_DirectionalBillboard(SPLManager *mgr, ParticleInstance *ptcl);

#ifdef __cplusplus
}
#endif

typedef struct SPLManager SPLManager;
typedef struct ParticleInstance ParticleInstance;

#ifdef __cplusplus
extern "C" {
#endif

void SPLDraw_DirectionalBillboard(SPLManager *mgr, ParticleInstance *ptcl);

#ifdef __cplusplus
}
#endif

typedef struct MtxFx43 MtxFx43;
typedef struct SPLManager SPLManager;
typedef struct ParticleInstance ParticleInstance;

#ifdef __cplusplus
extern "C" {
#endif

void SPLDraw_Child_Billboard(SPLManager *mgr, ParticleInstance *ptcl);
void SPLDraw_Billboard(SPLManager *mgr, ParticleInstance *ptcl);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MtxFx22 {
    /* 00 */ s32 mElements[4];
} MtxFx22;

// Three rows of three words.
typedef struct MtxFx33 {
    union {
        /* 00 */ Vec3 mRows[3];
        /* 00 */ s32 mElements[9];
    };
} MtxFx33;

// Matrix of three direction vectors and a position.
typedef struct MtxFx43 {
    union {
        /* 00 */ Vec3 mRows[4];
        /* 00 */ MtxFx33 mAxes;
    };
} MtxFx43;

void SPLUtil_RotateY(s32 sinValue, s32 cosValue, MtxFx43 *mtx);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef union Unk02053484 {
    /* 00 */ u32 mUnk_00;
    /* 00 */ MtxFx43 mUnk_00_m;
} Unk02053484;

void SPLUtil_RotateXYZ(s32 sinValue, s32 cosValue, MtxFx43 *mtx);
void RotateAroundFlagSelectedAxis(s32 a, s32 b, Unk02053484 *c);
void SPLUtil_DrawXZPlane(s32 texCoordU, s32 texCoordV, s32 centerX, s32 centerZ);
void SPLUtil_DrawXYPlane(s32 texCoordU, s32 texCoordV, s32 centerX, s32 centerY);
void SPLEmitter_EmitChildren(ParticleInstance *ptcl, ParticleEmitter *emtr, ParticleList *list);

#ifdef __cplusplus
}
#endif

typedef struct MtxFx43 MtxFx43;

#ifdef __cplusplus
extern "C" {
#endif

#include "autoload_2/sine_table.h"  // PORT: one declaration of FX_SinCosTable_, with C++ linkage

void SPLEmitter_EmitParticles(ParticleEmitter *a, ParticleList *b, MtxFx43 *c);

#ifdef __cplusplus
}
#endif

typedef struct ParticleInstance ParticleInstance;
typedef struct ParticleEmitter ParticleEmitter;
typedef struct ParticleInstance ParticleInstance;
typedef struct ParticleResource ParticleResource;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02055298 {
    /* 00 */ s16 mStartScale;
    /* 02 */ s16 mHoldScale;
    /* 04 */ s16 mEndScale;
    /* 06 */ u8 mHoldStart;
    /* 07 */ u8 mHoldEnd;
    /* 08 */ u16 mTimeIndex : 1;
    /* 08 */ u16 mUnk_08_1 : 1;
    /* 08 */ u16 mUnk_08_2 : 14;
} Unk02055298;

typedef struct Unk020550e4 {
    /* 00 */ u16 mStartColor;
    /* 02 */ u16 mEndColor;
    /* 04 */ u8 mStartHoldEnd;
    /* 05 */ u8 mEmitterColorAt;
    /* 06 */ u8 mEndHoldStart;
    /* 07 */ u8 mUnk_07;
    /* 08 */ u16 mRandomPick : 1;
    /* 08 */ u16 mTimeIndex : 1;
    /* 08 */ u16 mInterpolate : 1;
    /* 08 */ u16 mUnk_08_3 : 13;
} Unk020550e4;

typedef struct Unk0205500c {
    /* 00 */ u16 mStartAlpha : 5;
    /* 00 */ u16 mHoldAlpha : 5;
    /* 00 */ u16 mEndAlpha : 5;
    /* 00 */ u16 mUnk_00_15 : 1;
    union {
        struct {
            /* 02 */ u8 mRandomReduction;
            /* 03 */ u8 mUnk_03;
        };
        struct {
            /* 02 */ u16 mUnk_02_0 : 8;
            /* 02 */ u16 mTimeIndex : 1;
            /* 02 */ u16 mUnk_02_9 : 7;
        };
    };
    /* 04 */ u8 mHoldStart;
    /* 05 */ u8 mHoldEnd;
} Unk0205500c;

typedef struct Unk02054fb4 {
    /* 00 */ u8 mTextureIndices[8];
    union {
        struct {
            /* 08 */ u8 mTextureCount;
            /* 09 */ u8 mTimePerTexture;
        };
        struct {
            /* 08 */ u32 mUnk_08_0 : 8;
            /* 08 */ u32 mUnk_08_8 : 8;
            /* 08 */ u32 mRandomPick : 1;
            /* 08 */ u32 mTimeIndex : 1;
            /* 08 */ u32 mUnk_08_18 : 14;
        };
    };
} Unk02054fb4;

typedef struct Unk02054f70 {
    /* 00 */ u8 mUnk_00[4];
    /* 04 */ s16 mUnk_04;
} Unk02054f70;

typedef struct ParticleBehaviorCollisionPlane {
    /* 00 */ s32 mPlaneY;
    /* 04 */ s16 mBounceFactor;
    /* 06 */ u16 mMode : 2;
    /* 06 */ u16 mUnk_06_2 : 14;
} ParticleBehaviorCollisionPlane;

typedef struct Unk0205531c {
    /* 00 */ Vec3 mUnk_00;
    /* 0c */ s16 mUnk_0c;
} Unk0205531c;

typedef struct Unk020554c8 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
} Unk020554c8;

typedef struct Unk0205561c {
    /* 00 */ Vec3s16 mUnk_00;
    /* 06 */ u16 mUnk_06;
} Unk0205561c;

void RotateVectorAroundYAxis(s32 a, Vec3 *b, Vec3 *c);
void SPLUtil_TiltCoordinates(Vec3 *ptclPos, Vec3 *pos, ParticleEmitter *emtr);
void SPLEmitter_ComputeOrthogonalAxes(ParticleEmitter *emtr);
void SPLAnim_ChildAlpha(ParticleInstance *ptcl, ParticleResource *res, s32 lifeRate);
void SPLAnim_ChildScale(ParticleInstance *ptcl, ParticleResource *res, s32 lifeRate);
void SPLAnim_Texture(ParticleInstance *a, ParticleResource *b, s32 c);
void SPLAnim_Alpha(ParticleInstance *ptcl, ParticleResource *res, s32 lifeRate);
void SPLAnim_Color(ParticleInstance *ptcl, ParticleResource *res, s32 lifeRate);
void SPLAnim_Scale(ParticleInstance *ptcl, ParticleResource *res, s32 lifeRate);
void SPLBehavior_ApplyConvergence(Unk0205531c *a, ParticleInstance *b);
void SPLBehavior_ApplyCollisionPlane(ParticleBehaviorCollisionPlane *plane, ParticleInstance *ptcl, void *acc,
                                     ParticleEmitter *emtr);
void SPLBehavior_ApplySpin(Unk020554c8 *a, ParticleInstance *b);
void SPLBehavior_ApplyMagnet(Unk0205531c *a, ParticleInstance *b, Vec3 *c);
void SPLBehavior_ApplyRandom(Unk0205561c *a, ParticleInstance *b, Vec3 *c);
void SPLBehavior_ApplyGravity(Vec3s16 *a, void *b, Vec3 *c);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

// A particle, linked through mNext and mPrev, with its offset, velocity, angle, life and age.
typedef struct ParticleInstance {
    /* 00 */ struct ParticleInstance *mNext;
    /* 04 */ struct ParticleInstance *mPrev;
    /* 08 */ Vec3 mOffset;
    /* 14 */ Vec3 mVelocity;
    /* 20 */ u16 mAngle;
    /* 22 */ s16 mAngleSpeed;
    /* 24 */ u16 mLife;
    /* 26 */ u16 mAge;
    /* 28 */ u16 mSecondTimeScale;
    /* 2a */ u16 mFirstTimeScale;
    /* 2c */ u8 mTextureIndex;
    /* 2d */ u8 mSecondTimeOffset;
    /* 2e */ u16 mBaseAlpha : 5;
    /* 2e */ u16 mAnimAlpha : 5;
    /* 2e */ u16 mPolygonId : 6;
    /* 30 */ s32 mSize;
    /* 34 */ s16 mScale;
    /* 36 */ u16 mColor;
    /* 38 */ Vec3 mEmitterPosition;
} ParticleInstance;

// Used by SPLList_PushFront, SPLList_Erase and SPLList_PopFront.
ParticleInstance *SPLList_Erase(ParticleList *list, ParticleInstance *node);
ParticleInstance *SPLList_PopFront(ParticleList *list);
void SPLList_PushFront(ParticleList *list, ParticleInstance *node);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02055930 {
    s16 mUnk_00 : 12;
    u16 mUnk_0c : 2;
} Unk02055930;

typedef struct Unk02055a0cEntry {
    /* 00 */ Unk02055930 mUnk_00;
    /* 02 */ Unk02055930 mUnk_02;
    /* 04 */ u8 mUnk_04;
    /* 05 */ u8 mUnk_05;
} Unk02055a0cEntry;

typedef struct RectTable {
    /* 00 */ u8 mUnk_00[6];
    /* 06 */ u16 mUnk_06;
    /* 08 */ Unk02055a0cEntry mUnk_08[1];
} RectTable;

typedef struct Unk02055978 {
    /* 00 */ u8 mUnk_00[4];
    /* 04 */ u16 mUnk_04;
    /* 06 */ u8 mUnk_06[2];
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u32 mUnk_10;
    /* 14 */ u32 mUnk_14;
    /* 18 */ u32 mUnk_18 : 3;
    /* 18 */ u32 mUnk_18_3 : 29;
} Unk02055978;

void SPLRandom_VecFx32_XY(Vec3 *vec);
void SPLRandom_VecFx32(Vec3 *vec);
s32 GetLayoutAxisStartY(Unk02055930 axis, s32 size);
s32 GetLayoutAxisStartX(Unk02055930 axis, s32 size);
u32 ComputeLayoutDispcntBits(Unk02055978 *a);
void *GetLayoutEntry(Unk02055978 *a, s32 b);
u32 GetLayoutObjDataSize(Unk02055978 *a);
void *GetLayoutObjData(Unk02055978 *a);
void *GetLayoutEntryFirstRecord(Unk02055978 *a, s32 b);
u16 GetLayoutEntryRecordCount(Unk02055978 *a, s32 b);
s32 RectTableFindContaining(RectTable *table, s32 pointX, s32 pointY);
u16 RectTableGetCount(RectTable *table);

#ifdef __cplusplus
}
#endif
