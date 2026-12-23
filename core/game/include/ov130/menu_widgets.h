#pragma once

#include "types.h"
#include "main/plane_vector.h"

struct NNSG3dResFileHeader;

struct ReferenceCountedFile;

extern u8 gSlideRowByPlayerCountAndPlayer[][4];

NNSG3dResFileHeader *AcquireFileHeader(ReferenceCountedFile *referenceCountedFile);

ReferenceCountedFile *SetAnimationFileIdGlobalAndReturnFile(ReferenceCountedFile *referenceCountedFile);

void *InitAnimationFileAndReturn(void *file, u32 fileId);

NNSG3dResFileHeader *AcquireFileHeaderWithResSetup(ReferenceCountedFile *referenceCountedFile);

BOOL NopAlwaysTrueAfterResSetup(ReferenceCountedFile *referenceCountedFile);

ReferenceCountedFile *SetModelFileIdGlobalAndReturnFile(ReferenceCountedFile *referenceCountedFile);

void *InitModelFileAndReturn(void *file, u32 fileId);

class Widget {
public:
    Widget();
    virtual ~Widget();
    virtual void UpdateItem();
    virtual void DrawItem();
    void FlipImageAndStartTimer();
    void ShowAlternateImageOrFlip();
    BOOL TryTakePress(s32 slotIndex);
    void InitWidget(s32 touchKind, s32 centerColumn, s32 centerRow, s16 halfWidth, s16 halfHeight);

    /* 04 */ s16 mPosX;
    /* 06 */ s16 mPosY;
    /* 08 */ s16 mTouchHalfWidth;
    /* 0a */ s16 mTouchHalfHeight;
    /* 0c */ s32 mFlipTimer;
    /* 10 */ u8 mIsAlternateImage;
    /* 11 */ u8 mIsEnabled;
    /* 12 */ u8 pad_12[0x2];
    /* 14 */ s32 mTouchKind;
    /* 18 */ s32 mFlipTimerMax;
    /* 1c */ u8 mWasInside;
    /* 1d */ u8 pad_1d[0x3];
};

class MovingWidget : public Widget {
public:
    MovingWidget();
    virtual ~MovingWidget();
    virtual void UpdateItem();
    void StartEasedMove(PlaneVector *targetPos, s32 speed);
    void StartLinearMove(PlaneVector *targetPos, s32 speed);
    BOOL TryTakePressUnlessMoving(s32 slotIndex);
    void InitMovingWidget(s32 touchKind, s32 centerColumn, s32 centerRow, s16 halfWidth, s16 halfHeight);

    /* 20 */ PlaneVector mFixedPos;
    /* 2c */ PlaneVector mTargetFixedPos;
    /* 38 */ s32 mSpeedPerCall;
    /* 3c */ s32 mMoveState;
};

class PlayerNameplate : public MovingWidget {
public:
    PlayerNameplate();
    virtual ~PlayerNameplate();
    virtual void DrawItem();
    void StartBlinkIfOwnPlayer();
    void InitPlayerNameplate(s32 playerIndex, s32 column, s32 row, s32 oamListKind);

    /* 40 */ u16 mNameImageIndex;
    /* 42 */ u8 mPlayerIndex;
    /* 43 */ u8 mOamListKind;
    /* 44 */ u8 mIsBlinking;
    /* 45 */ u8 mCycle;
};

class BackButton : public MovingWidget {
public:
    BackButton();
    virtual ~BackButton();
    virtual void UpdateItem();
    virtual void DrawItem();
    void StartSlideToShownOrStart(s32 useShownPos);
    BOOL TryTakeBackPress(s32 slotIndex);
    void InitBackButton(s16 shownColumn, s16 shownRow, s32 isParentOrChooser, u8 isShownAtOnce);

    /* 40 */ PlaneVector mStartFixedPos;
    /* 4c */ PlaneVector mShownFixedPos;
    /* 58 */ s32 mIsShown;
    /* 5c */ u16 mImageIndex;
};

class CornerBadge : public MovingWidget {
public:
    CornerBadge();
    virtual ~CornerBadge();
    virtual void UpdateItem();
    virtual void DrawItem();
    void StartSlideToShownPos();
    void InitCornerBadge(s16 shownColumn, s16 shownRow, u8 isDrawn, u8 isShownAtOnce);

    /* 40 */ PlaneVector mShownFixedPos;
    /* 4c */ s32 mIsShown;
    /* 50 */ u16 mImageIndex;
    /* 52 */ u8 mIsDrawn;
};

class PlayerRow : public PlayerNameplate {
public:
    PlayerRow();
    virtual ~PlayerRow();
    virtual void DrawItem();
    void InitPlayerRow(s32 playerIndex, s32 oamListKind, s32 isRankAndCountShown);

    /* 46 */ u8 pad_46[0x2];
    /* 48 */ s32 mCount;
    /* 4c */ u8 mIsRankAndCountShown;
    /* 4d */ u8 mRank;
};

class SlidingPlayerNameplate : public PlayerNameplate {
public:
    SlidingPlayerNameplate();
    virtual ~SlidingPlayerNameplate();
    void StartSlideIn();
    void InitSlidingPlayerNameplate(s32 playerIndex);
};

extern u8 gRowSpacingByPlayerCount[];
extern u8 gFirstRowByPlayerCount[];
