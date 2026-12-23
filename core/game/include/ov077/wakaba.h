#pragma once

#include "types.h"
#include "ov010/model_object.h"

struct TileBoundsRecord;

class Process;

BOOL LoadWakabaFiles(void);

Process *CreateWakaba(void);

class Collider;

struct ProcessKindRecord;

class Wakaba;

typedef BOOL (Wakaba::*WakabaFn)();

#define WAKABA_CRAWL_STEP_CRAWL_ALONG_SURFACE 0

#define WAKABA_CRAWL_STEP_APPROACH_BEND 1

#define WAKABA_CRAWL_STEP_HOLD_BEND 2

#define WAKABA_CRAWL_STEP_APPROACH_STRAIGHT 3

#define WAKABA_CRAWL_STEP_TAIL_FOLLOW_TO_CORNER 5

#define WAKABA_CRAWL_STEP_CORNER_MOVE 6

// Wakaba: wakaba is Japanese for young leaves; yoko in wakaba_yoko.nsbmd means side (third file: I_wakaba.nsbmd).
class Wakaba : public ModelObject {
public:
    static WakabaFn AdvanceLookAroundAfterEntryFunc();
    Wakaba() {}
    virtual ~Wakaba() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadValue);

    BOOL AdvanceDefeatedFall();
    BOOL AdvanceCrawl();
    BOOL AdvanceLookAroundAfterLanding();
    BOOL AdvanceLanding();
    BOOL AdvanceFall();
    BOOL AdvanceLookAroundAfterEntry();
    BOOL AdvanceEntryMove();
    BOOL AdvanceHoldBeforeEntry();
    void UpdateSegmentPositions();
    BOOL AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(WakabaFn *newFuncEntry);

    /* 4a0 */ ModelRender mSideModel;
    /* 530 */ ModelRender mSegmentModel;
    /* 5c0 */ TileContact mCrawlContact;
    /* 678 */ Vector mCrawlPos;
    /* 688 */ PlaneVector mCrawlPath[128];
    /* c88 */ s32 mPathDirection;
    /* c8c */ u8 mPathWriteIndex;
    /* c8d */ u8 mPathPosIndex;
    /* c8e */ u8 mPathAngleIndex;
    /* c8f */ u8 pad_c8f;
    /* c90 */ PlaneVector mTailPath[128];
    /* 1290 */ u8 mUnk_1290;
    /* 1291 */ u8 mTailPathIndex;
    /* 1292 */ u8 mUnk_1292;
    /* 1293 */ u8 pad_1293;
    /* 1294 */ u8 mAlignedFrames;
    /* 1295 */ s8 mTailPathLag;
    /* 1296 */ u8 pad_1296[2];
    /* 1298 */ Collider mBodyCollider;
    /* 1348 */ WakabaFn *mCurrentFuncEntry;
    /* 134c */ WakabaFn *mPrevFuncEntry;
    /* 1350 */ Vector mTailPos;
    /* 1360 */ Vector mEntryAcceleration;
    /* 1370 */ Vector mSegmentPositions[3];
    /* 13a0 */ Vector mVelocityHistory[64];
    /* 17a0 */ s32 mHistoryWriteIndex;
    /* 17a4 */ s32 mHistoryReadIndex;
    /* 17a8 */ s32 mSlowMoveSpeed;
    /* 17ac */ s32 mEntryTarget;
    /* 17b0 */ u32 mEntryKind;
    /* 17b4 */ u16 mLookStep;
    /* 17b6 */ u16 mStep;
    /* 17b8 */ u16 mTimer;
    /* 17ba */ s16 mSurfaceAngle;
    /* 17bc */ s16 mStraightAngle;
    /* 17be */ s16 mBendAngle;
    /* 17c0 */ s8 mCurrentFuncStep;
    /* 17c1 */ s8 mStateCounter;
    /* 17c2 */ u8 mRightOfPlayer;
    /* 17c3 */ u8 mSegmentDepthFollowsPos;
    /* 17c4 */ u8 mUnk_17c4;
    /* 17c5 */ u8 mSideModelShown;
    /* 17c6 */ u8 mTailCatchingUp;
    /* 17c7 */ u8 pad_17c7;
};

extern const s16 gEntryAngleY[4];
extern const s16 gEntryAngleX[4];
extern const TileBoundsRecord gSideBounds;
extern const s32 gEntryStartOffsetX[4];
extern const s32 gEntryStartOffsetY[4];
extern const TileBoundsRecord gEmptyBounds;
extern const s32 gEntryAccelerationX[4];
extern const s32 gEntryAccelerationY[4];
extern const s32 gEntryTargetOffsetX[4];
extern const s32 gAfterLookShiftX[4];
extern const s32 gEntryTargetOffsetY[4];
extern const ColliderParams gHeadColliderParams;
extern const ColliderParams gBodyColliderParams;
extern s16 gLookAngleZByFacing[2];

struct PathDirection {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mUnk_04;
};

extern PathDirection gPathDirectionByFacing[4];
extern ProcessKindRecord gWakabaRecord;
extern WakabaFn gLookAroundAfterEntryFuncEntry;
extern WakabaFn gFallFuncEntry;
extern WakabaFn gCrawlFuncEntry;
extern WakabaFn gLandingFuncEntry;
extern WakabaFn gDefeatedFallFuncEntry;
extern WakabaFn gEntryMoveFuncEntry;
extern WakabaFn gLookAroundAfterLandingFuncEntry;
extern WakabaFn gHoldBeforeEntryFuncEntry;
