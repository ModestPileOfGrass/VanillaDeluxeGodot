#pragma once

#include "autoload_2/sine_table.h"
#include "types.h"
#include "main/plane_vector.h"

struct Bounds;

class TileContact;

BOOL TryAddToParentLists(TileContact *contact);

extern Bounds *gBoundsListTail;

class TileMapView;

class TileMapView;

struct TileRectWriter;

class PlaneVector;

union Bg1ControlWord {
    u16 mRaw;
    struct {
        u16 mUnk_00 : 2;
        u16 mCharBlock : 4;
        u16 mUnk_06 : 1;
        u16 mColorMode : 1;
        u16 mScreenBlock : 5;
        u16 mWrap : 1;
        u16 mScreenSize : 2;
    };
};

class TileMapView;

extern u16 gListedScreenIndices[];

extern u16 *gFirstBg1LineScrollBuffer;

extern u16 *gSecondBg1LineScrollBuffer;


extern u16 gTileColumnBitMasks[16];

extern u8 gHorizontalToTargetActive;

#define PHASE_RAMP_STATE_RAMP_DOWN 1

#define PHASE_RAMP_STATE_SWAP_TILE_MODE 2

#define PHASE_RAMP_STATE_RAMP_UP 3

#define PHASE_RAMP_STATE_FINISHED 4

extern u8 gPhaseRampState;

extern u8 gViewScrollMode;

extern u8 gIsAlternateTileMode;

extern u8 gGlobalTimerId;

extern u8 gLineScrollBufferIndex;

extern u8 gUnreadFlagRampMask;

extern u8 gPathScrollResetFlags[2];

extern u8 gQuadGridFlags[2];

extern u8 gIsKeyScrollDisabled[2];

extern u8 gRegionTransitionRecordNumber[2];

extern u16 gFileAndHandlerTableIndex;

extern u8 gScrollCatchUpRequested[2];

extern u8 gUnreadSlotExecuteBlocked[2];

extern u8 gRegionPartNumber[2];

extern u8 gRegionMovePending[2];

extern u8 gSurfaceInitValueBySlot[2];

extern u16 gGlobalTimerCycle;

extern u16 gGlobalTimerRemaining;

extern u16 gBg1LineScrollKinds[2];

extern u8 *gTileImageFileBuffer;

extern u8 *gSavedBg3ScreenBySlot[2];

extern u16 gBg3EntryScreenIndices[16];

extern u16 *gTilePages[128];

extern u16 *gAttributePages[128];

class QuadGrid;

struct UndersideStrikeRecord;

class Vector;

class QuadGrid; class Vector;

class TileContact;

struct Bounds;

typedef u32 (TileContact::*TileContactSideContactsFn)(u32, u32, s32);

BOOL IsPointInsideAnyBoundsWithFilter(s32 pointX, s32 pointY, u32 depthFilter);

BOOL IsScreenIndexListed(TileMapView *tileMapView, s32 screenIndex);

extern TileContactSideContactsFn gFindSideContactsFuncs[];

extern s32 gViewLeftBeforeShake[];

extern s32 gViewTopBeforeShake[];

extern s32 gInverseZoom[];

extern s32 gInverseZoomSquared[];

extern s32 gSlotShakeOffsetsX[];

extern s32 gSlotShakeOffsetsY[];

extern s32 *gFirstBg3LineScrollBuffer;

extern s32 *gSecondBg3LineScrollBuffer;

extern s32 gViewShakeDirections[][2];

extern s32 gScrollLockBits;

extern s32 gSFlagPosY;

extern s32 gSFlagPosX;

extern s32 gViewHeight[2];

extern s32 gPrevSurfaceHeights[2];

extern s32 gLeftBoundOverrides[2];

extern s32 gUnreadRightScrollBoundCopy[2];

extern s32 gSlotRectLeftRightFixed[2][2];

extern s32 gSlotRectTopBottomNegatedFixed[2][2];

typedef u32 (TileContact::*TileContactSideContactsInBoundsFn)(Bounds *, u32, s32);

extern TileContactSideContactsInBoundsFn gFindSideContactsInBoundsFuncs[];

extern TileContactSideContactsInBoundsFn gFindSideContactsInBoundsFunc;

typedef u32 (TileContact::*TileContactFindContactsFn)(u32, s32);

extern TileContactFindContactsFn gFindTopContactsFuncs[];

extern TileContactFindContactsFn gFindUndersideContactsFuncs[];

class PlaneVector;

typedef u32 (TileContact::*TileContactU32NoArgFn)();

extern TileContactFindContactsFn gFindTopContactsFunc;

extern TileContactSideContactsFn gFindSideContactsFunc;

extern TileContactFindContactsFn gFindUndersideContactsFunc;

class TileContact;

class ReactiveObject;

class WorldObject;

typedef void (*BoundsContactFn)(void *, void *);

void ClearAttachCandidates(TileContact *contact);

typedef void (TileMapView::*TileMapViewVoidNoArgFn)();

typedef void (TileMapView::*RandomTileValueFn)(TileRectWriter *);

typedef void (TileMapView::*TileMapViewIndexFn)(s32);

extern RandomTileValueFn gRandomTileValueHandlers[76];

extern TileMapViewIndexFn gMirrorTransitionStateHandlers[5];

void SetFindContactFuncsByWrapLevel(s32 wrapLevel);

void SetFileAndHandlerTableIndex(u16 index);

extern TileMapViewVoidNoArgFn gTileMapViewHandlers[3];

extern TileMapViewIndexFn gBg1VerticalModeHandlers[6];

extern TileMapViewIndexFn gBg3VerticalModeHandlers[6];

extern TileMapViewVoidNoArgFn gBg3ScreenHandlers[76];

extern TileMapViewVoidNoArgFn gBg1ScreenHandlers[76];

extern TileMapViewVoidNoArgFn gFileAndHandlerTableHandlers[76];

typedef void (TileContact::*TileContactVoidNoArgFn)();

struct BoundsRecord {
    /* 00 */ s32 mLeft;
    /* 04 */ s32 mTop;
    /* 08 */ s32 mRight;
    /* 0c */ s32 mBottom;
    /* 10 */ void *mTopContactFunc;
    /* 14 */ BoundsContactFn mUndersideContactFunc;
    /* 18 */ BoundsContactFn mSideContactFunc;
};

#define BOUNDS_OPTION_FLAG_STORE_PENDING_SHIFT 2

#define BOUNDS_OPTION_FLAG_NO_ATTACHED_X_SHIFT 4

#define BOUNDS_SCAN_FLAG_COIN_COLLECTED 4

#define BOUNDS_SCAN_FLAG_LAST_SIDE_NONZERO 8

#define BOUNDS_SCAN_FLAG_NO_TOP_CONTACT 0x20

#define BOUNDS_SCAN_FLAG_NO_UNDERSIDE_CONTACT 0x40

#define BOUNDS_SCAN_FLAG_NO_SIDE_CONTACT 0x80

#define BOUNDS_SCAN_FLAGS_EXCLUDED 6

// Bit of Bounds.mOptionFlags; FindTopContacts adds a bit to the bounds contact flags when it is set. HorizontalMover
// sets it from a bit of its creation word.
#define BOUNDS_OPTION_FLAG_ADD_TOP_CONTACT_BIT 0x80

// Bit of Bounds.mScanFlags; FindTopContacts skips the bounds while the TileContact has TILE_CONTACT_FLAG_TILE_TOP_HIT.
#define BOUNDS_SCAN_FLAG_SKIP_AFTER_TILE_TOP_HIT 0x10

#define BOUNDS_OPTION_FLAG_NO_TOP_CONTACT_FLAGS 8

#define BOUNDS_OPTION_FLAG_NO_BUMP 0x10

#define BOUNDS_CONTACT_FLAG_COIN_COLLECTED 0x400000

#define BOUNDS_CONTACT_FLAG_BUMP_HIT 0x20000000

#define BOUNDS_DEPTH_FILTER_ANY 0xff

struct Bounds {
    Bounds();
    ~Bounds();
    void OffsetMembersByOwnerDelta();
    void RefreshBounds();
    void RemoveFromList();
    void AddToList();
    void SetBoundsFromRecord(const BoundsRecord *record, Vector *scale);
    void SetLocalBoundsFromVectors(PlaneVector *topLeft, PlaneVector *bottomRight, PlaneVector *scale);
    void SetLocalBoundsFromInts(s32 left, s32 top, s32 right, s32 bottom, Vector *scale);
    void InitFromRecord(WorldObject *owner, BoundsRecord *record, u32 boundsValue, u8 depthFilter, Vector *scale);
    void InitWithBounds(WorldObject *owner, s32 left, s32 top, s32 right, s32 bottom, void *topContactFunc,
                        BoundsContactFn undersideContactFunc, BoundsContactFn sideContactFunc, u32 boundsValue,
                        u8 depthFilter, Vector *scale);
    void ClearLinks();

    /* 00 */ WorldObject *mOwner;
    /* 04 */ Bounds *mNext;
    /* 08 */ Bounds *mPrev;
    /* 0c */ TileContact *mAttachedContacts[3];
    /* 18 */ void *mTopContactFunc;
    /* 1c */ BoundsContactFn mUndersideContactFunc;
    /* 20 */ BoundsContactFn mSideContactFunc;
    /* 24 */ PlaneVector mTopLeft;
    /* 30 */ PlaneVector mBottomRight;
    /* 3c */ PlaneVector mLocalTopLeft;
    /* 48 */ PlaneVector mLocalBottomRight;
    /* 54 */ PlaneVector mPendingShift;
    /* 60 */ u32 mTileValue;
    /* 64 */ u32 mContactFlags;
    /* 68 */ u8 mInList;
    /* 69 */ u8 mDepthFilter;
    /* 6a */ u8 mScanFlags;
    /* 6b */ u8 mOptionFlags;
};

struct UndersideStrikeRecord {
    /* 00 */ s32 mStrikePosX;
    /* 04 */ s32 mStrikePosY;
    /* 08 */ u32 mStrikeTileBits;
};

extern Bounds *gBoundsListHead;


