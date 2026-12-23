#pragma once
#include "types.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "ov000/sub_screen_panel.h"
#include "ov000/camera_process.h"

class ReservedByte;

extern u16 gTileValueTable[];

typedef struct MemberFunctionPointer {
    /* 00 */ s32 mFunctionOrVirtualOffset;
    /* 04 */ s32 mThisOffsetAndVirtualFlag;
} MemberFunctionPointer;

class WorldObject;

extern PlaneVector gBoxScaleByState[4];

class WorldObject;

class Collider;

typedef void (*ColliderContactFn)(Collider *, Collider *);

typedef struct ColliderParams {
    /* 00 */ s32 mOffsetX;
    /* 04 */ s32 mOffsetY;
    /* 08 */ s32 mHalfWidth;
    /* 0c */ s32 mHalfHeight;
    /* 10 */ u8 mCategory;
    /* 11 */ u8 mSecondCategory;
    /* 12 */ u16 mCategoryMask;
    /* 14 */ u16 mSecondCategoryMask;
    /* 16 */ u16 mFlags;
    /* 18 */ ColliderContactFn mContactCallback;
} ColliderParams;

#define COLLIDER_DISABLED_ACTIONS_BLOCKED 1

#define COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED 2

#define COLLIDER_DISABLED_ANY (COLLIDER_DISABLED_ACTIONS_BLOCKED | COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED)

#define COLLIDER_NONZERO_SECOND_CATEGORY_BITS 0xfffe

#define COLLIDER_DEPTH_FILTER_ANY 0xff

#define COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING 10

#define COLLIDER_SECOND_CATEGORY_NET_ATTACK 9

#define COLLIDER_SECOND_BIT_CARRIED_SLIDING 0x400

#define COLLIDER_CATEGORY_MASK_CARRIED 0x100

#define COLLIDER_CATEGORY_MASK_THROWN_OR_SLIDING 0x140

#define COLLIDER_SECOND_MISMATCH_FIRST_BIT 1

#define COLLIDER_SECOND_MISMATCH_SECOND_BIT 2

#define COLLIDER_FLAG_IGNORED_BY_REACTIVE 0x8000

// Value of ColliderParams.mSecondCategory that SlotPlayer::AdvanceSlip gives mSecondCollider; TryClaimContactFromPlayer
// skips TryRequestPlayerAttack for it.
#define COLLIDER_SECOND_CATEGORY_SLIP 5

// Bit of ColliderParams.mSecondCategoryMask for COLLIDER_SECOND_CATEGORY_SLIP (1 << 5); TryClaimContactFromPlayer calls
// TryRequestMovingPlayer when it is set and the player has PLAYER_FLAG_SLIPPING.
#define COLLIDER_SECOND_BIT_SLIP 0x20

// Collider.mContactCategoryBits: bit n is set while a collider of mCategory n overlaps; category 1 is the SlotPlayer
// second collider.
#define COLLIDER_CONTACT_CATEGORY_PLAYER_SECOND 2

#define COLLIDER_CONTACT_CATEGORY_SCALE_PULSE 0x80

#define COLLIDER_SHAPE_KIND_CENTER_DISTANCE 1

#define COLLIDER_SHAPE_KIND_X_SLOPE 2

#define COLLIDER_SHAPE_KIND_Y_SLOPE 3

class Collider {
public:
    Collider();
    virtual ~Collider();
    static void operator delete(void *memory) {
        ::operator delete(memory);
    }
    u16 RecordContactsAtPosition(Vector *position, const ColliderParams *params, u8 depthFilter, s32 ignoredByCallee);
    u16 RecordListContacts(s32 unused);
    void RemoveFromColliderList();
    void AddToColliderList();
    void ResetContactsKeepPrevBits();
    void SetRotatedOffset(s16 angle, s32 vectorX, s32 vectorY);
    void SetupCollider(WorldObject *owner, const ColliderParams *params, u8 depthFilter);
    void ClearListLinks();
    BOOL DoesContainCollider(Collider *other);
    void SlotColliderCallback(Collider *other);
    BOOL TrySetPairOverlapAtX(Collider *otherCollider, s32 thisColumn, s32 otherColumn);
    void ProbeTilesInRect(u32 requestFlags, u8 direction, s8 ownerSlot, u8 ownerGroup);

    /* 04 */ WorldObject *mOwner;
    /* 08 */ u8 pad_08[4];
    /* 0c */ Collider *mNext;
    /* 10 */ Collider *mPrev;
    /* 14 */ ColliderParams mParams;
    /* 30 */ PlaneVector mBoxCenter;
    /* 3c */ s32 mHalfOverlapColumns[10];
    /* 64 */ s32 mHalfOverlapRows[10];
    /* 8c */ s32 mFirstEdgeStartOffset;
    /* 90 */ s32 mSecondEdgeStartOffset;
    /* 94 */ s32 mFirstEdgeEndOffset;
    /* 98 */ s32 mSecondEdgeEndOffset;
    /* 9c */ s32 mUnk_9c;
    /* a0 */ u16 mContactCategoryBits;
    /* a2 */ u16 mContactSecondCategoryBits;
    /* a4 */ u8 mDepthFilter;
    /* a5 */ u8 mSecondMismatchBits;
    /* a6 */ u8 mDisabledBits;
    /* a7 */ s8 mContactSlot;
    /* a8 */ u8 mInList;
    /* a9 */ u8 mUnk_a9;
    /* aa */ u8 mShapeKind;
    /* ab */ u8 pad_ab;
    /* ac */ u16 mPrevContactCategoryBits;
    /* ae */ u8 pad_ae[2];
};

class SubScreen {
public:
    SubScreen();
    virtual ~SubScreen();
    void DrawSubScreen();
    void AdvanceButtonStateUnlessZero(s32 slot);
    void AdvanceSubScreen();
    void LoadSubScreenGraphics(s32 slot);
    void InitSubScreen();
    void DrawSelectionRowsWrapper(s32 slot);
    void UploadGameShowBgsAndCopyState(s32 slot);
    void AdvanceSelectionInputAndCopyState(s32 slot);
    void InitSelectionRowsAndCopyState(s32 slot);
    void AdvanceRowsOrScrollAndCopyState(s32 slot);
    void AdvanceBySelectionStateAndCopyState(s32 slot);
    void DrawByButtonStateWrapper(s32 slot);

    /* 04 */ SubScreenPanel mPanel;
};

extern u16 gFlaggedTileValues[];
extern u8 gPendingScreenWriteCount;
extern u8 gMirrorTransitionState;
extern u8 gPaletteCycleMode;
extern u8 gIsTilePageRestoreRequested;
extern u8 *gSecondPaletteTable;
extern u8 *gBg2CharSourceBlock;
extern u32 *gTileFlagTable;
extern u16 *gBg2ScreenEntryTable;
extern u16 *gPaletteCycleTable;
extern u8 *gQuadGridCellValues;

extern void *gNeverAssignedBuffer;
extern u8 *gFirstPaletteTable;
extern u8 gDeathStartedForScroll[2];
extern u8 gScrollEdgeKind[2];
extern u8 gPathScrollNextPointIndex[2];
extern u16 gBg3LineScrollKinds[2];
extern s32 gLeftScrollBounds[2];
extern s32 gSlotTopBounds[2];
extern s32 gViewTop[2];
extern s32 gViewWidth[2];
extern s32 gZoom[2];
extern s32 gSlotLeftBounds[2];
extern s32 gRightScrollBounds[2];
extern s32 gSlotRightBounds[2];
extern s32 gViewLeft[2];
extern s32 gZoomFactorMax[2];
extern u16 *gTileChangeFlagTables[4];
extern ReservedByte gTileMapViewReservedByte;

struct BgScrolls {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mBg1Scroll;
    /* 08 */ s32 mMainScroll;
    /* 0c */ s32 mBg3Scroll;
};

extern BgScrolls gHorizontalScrolls[2];
extern BgScrolls gVerticalScrolls[2];
extern Vector gSlotViewCenterPos[2];
extern Vector gSlotViewVelocity[2];

class CameraPose : public CameraProcess {
public:
    virtual ~CameraPose() {}

    /* cc */ Vector mCamTarget;
    /* dc */ Vector mCamPos;
    /* ec */ Vector mCamUp;
    /* fc */ Rotation mRotation;
};
