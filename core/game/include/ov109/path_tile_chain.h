#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"

class SlotPlayer;
struct BoundsRecord;

struct ProcessKindRecord;

extern ProcessKindRecord gPathTileChainRecord;

class Process;

Process *CreatePathTileChain(void);

BOOL NopLoadPathTileChainFiles();

class PathTileChain;

class PathTileChainEnd;

typedef void (PathTileChain::*PathTileChainVoidNoArgFn)();

typedef BOOL (PathTileChain::*PathTileChainBoolNoArgFn)();

typedef BOOL (PathTileChain::*PathTileChainCurrentFn)(s32);

extern s8 gInstanceCount;
extern const s32 gDirectionOffsetX[5];
extern const s32 gDirectionOffsetY[5];
extern BoundsRecord gPathTileChainEndBoundsRecord;
extern BoundsRecord gPathTileChainElementBoundsRecord;

// PathTileChainElement: one entry of PathTileChain::mElements.
class PathTileChainElement {
public:
    PathTileChainElement();
    ~PathTileChainElement();
    void RemoveLineFromListAtPos();
    void RefreshLinePointsAtPos();
    void SetupLineAndAddToList();
    void RemoveFromListAtPos();
    void RefreshBoundsAtPos();
    void InitFromRecordAndAddToList();
    void DrawElement();

    /* 000 */ u8 mPresent;
    /* 001 */ u8 pad_001[3];
    /* 004 */ PlaneVector mPos;
    /* 010 */ PlaneVector mPrevPos;
    /* 01c */ PlaneVector mVelocity;
    /* 028 */ s16 mTimer;
    /* 02a */ u8 pad_02a[2];
    /* 02c */ Bounds mBounds;
    /* 098 */ AngleLine mLine;
    /* 108 */ ReactiveObject *mOwner;
};

// PathTileChainEnd: one of the two entries of PathTileChain::mEnds.
class PathTileChainEnd {
public:
    PathTileChainEnd();
    ~PathTileChainEnd();
    void RemoveFromListAtPos();
    void RefreshBoundsAtPos();
    void InitFromRecordAndAddToList();
    void DrawEnd();
    void DrawAtTileCenter();
    void InitEnd(PathTileChain *owner, Vector *position, u16 pathIndex, s32 *pathIndexForwardPtr,
                 s32 *pathIndexReversedPtr);
    void AdvancePathIndex();
    BOOL AdvanceAlongPath();

    /* 000 */ Vector mPos;
    /* 010 */ Vector mPrevPos;
    /* 020 */ PlaneVector mTileStartPos;
    /* 02c */ s32 mPathIndexForward;
    /* 030 */ s32 mPathIndexReversed;
    /* 034 */ u16 mPathIndex;
    /* 036 */ u8 pad_036[2];
    /* 038 */ Bounds mBounds;
    /* 0a4 */ PathTileChain *mOwner;
};

// PathTileChain: two ends move along a path of step codes with tile value 13 written on the leading end and the
// positions behind it; at the path end a handler chosen by the creation word writes the end tiles, reverses the path,
// or creates one element per position and runs a state that moves the elements.
class PathTileChain : public ReactiveObject {
public:
    PathTileChain();
    virtual ~PathTileChain();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual void ReactToStomp();
    void DrawElements();
    void DrawElementsWrapper();
    void DrawEnds();
    void InitDirectionCodes();
    void ClearPositionTiles();
    void WritePositionTiles();
    void PushEndPosition();
    void InitPositions();
    void InitEnds();
    void InitPathEndHandler();
    void InitSpeed();
    BOOL AdvanceFallOneByOne(s32 funcArgument);
    BOOL AdvanceFallOneByOneOnPath(s32 funcArgument);
    void InitElements();
    BOOL AdvanceElementsByVelocity(s32 funcArgument);
    BOOL AdvanceReverseXThenPick(s32 funcArgument);
    BOOL IsPlayerOnLine();
    void SetupBoundsBetweenEnds();
    BOOL AdvanceUntilRiddenThenMoveEnds(s32 funcArgument);
    void EnterReverseXFromParam();
    void ReversePath();
    void EnterReverseXThenVelocity();
    void WriteEndTiles();
    BOOL IsAtPathEnd();
    BOOL AdvanceEndsOrRunPathEndHandler(s32 funcArgument);
    BOOL AdvanceCurrentFunc(s32 funcArgument);
    void SetCurrentFunc(PathTileChainCurrentFn newFunc, s32 funcArgument);
    PathTileChainVoidNoArgFn GetDrawEndsFunc();
    static void ResolveEndSideContact(PathTileChain *chain, SlotPlayer *player);
    static void ResolveEndTopContact(PathTileChain *chain, SlotPlayer *player);

    /* 3f4 */ u8 mInnerCount;
    /* 3f5 */ u8 mUnk_3f5;
    /* 3f6 */ u8 mUnk_3f6;
    /* 3f7 */ u8 pad_3f7;
    /* 3f8 */ PlaneVector *mPositions;
    /* 3fc */ s16 mTimer;
    /* 3fe */ s8 mUnk_3fe;
    /* 3ff */ u8 pad_3ff;
    // Step codes read through gDirectionOffsetX and gDirectionOffsetY: 0 ends the path, 1 and 2 add +1 and -1 to y, 3
    // and 4 add -1 and +1 to x; the ends subtract them while the path is reversed.
    /* 400 */ s8 *mDirectionCodes;
    /* 404 */ s32 mDirectionCodeCount;
    /* 408 */ s8 mClearTilesPending;
    // Function entered after AdvanceReverseXThenPick: 0 AdvanceElementsByVelocity, 1 AdvanceFallOneByOneOnPath, 2
    // AdvanceFallOneByOne.
    /* 409 */ s8 mNextFuncKind;
    /* 40a */ s8 mLastFallingIndex;
    /* 40b */ s8 mFramesSinceFallStart;
    /* 40c */ PathTileChainVoidNoArgFn mPathEndHandler;
    /* 414 */ u8 pad_414[4];
    /* 418 */ s32 mSpeed;
    /* 41c */ AngleLine mLine;
    /* 48c */ PathTileChainCurrentFn mCurrentFunc;
    /* 494 */ s8 mCurrentFuncStep;
    /* 495 */ u8 pad_495[3];
    /* 498 */ PathTileChainVoidNoArgFn mDrawFunc;
    /* 4a0 */ PathTileChainEnd mEnds[2];
    /* 5f0 */ PathTileChainElement *mElements;
};
