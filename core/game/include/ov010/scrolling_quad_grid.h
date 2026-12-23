#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

class PlaneVector;
class Vector;

struct ProcessKindRecord;

extern ProcessKindRecord gHazeQuadGridRecord;
extern ProcessKindRecord gCloudQuadGridRecord;
extern ProcessKindRecord gSeaFirstQuadGridRecord;
extern ProcessKindRecord gSeaSecondQuadGridRecord;
extern ProcessKindRecord gSnowFirstQuadGridRecord;
extern ProcessKindRecord gSnowSecondQuadGridRecord;
extern ProcessKindRecord gSnowThirdQuadGridRecord;
extern ProcessKindRecord gSparkFirstQuadGridRecord;
extern ProcessKindRecord gSparkSecondQuadGridRecord;
extern ProcessKindRecord gSparkThirdQuadGridRecord;
extern ProcessKindRecord gTreeFirstQuadGridRecord;
extern ProcessKindRecord gTreeSecondQuadGridRecord;
extern ProcessKindRecord gTcloudFirstQuadGridRecord;
extern ProcessKindRecord gTcloudSecondQuadGridRecord;

class Process;

extern s16 gQuadWidthByKind[];
extern s16 gQuadHeightByKind[];
extern s16 gColumnCountByKind[];
extern s16 gRowCountByKind[];
extern u32 gPolygonIds[];
extern u16 gAlphaByKind[];

class CrossWatcher;

class ScrollingQuadGrid;

class Coin;

typedef BOOL (Coin::*CoinFn)();

#define COIN_PULSE_SCALE_MIN 0xc00

#define COIN_PULSE_SCALE_MAX 0x1000

#define COIN_EXTRA_SCALE_MIN 0x1000

#define COIN_EXTRA_SCALE_MAX 0x1200

BOOL LoadEvfTcloud1BNsbtx(void);

BOOL LoadEvfTcloud1ANsbtx(void);

BOOL LoadEvfTree1BNsbtx(void);

BOOL LoadEvfTree1ANsbtx(void);

BOOL LoadEvfSpark1CNsbtx(void);

BOOL LoadEvfSpark1BNsbtx(void);

BOOL LoadEvfSpark1ANsbtx(void);

BOOL LoadEvfSnow1CNsbtx(void);

BOOL LoadEvfSnow1BNsbtx(void);

BOOL LoadEvfSnow1ANsbtx(void);

BOOL LoadEvfSea1BNsbtx(void);

BOOL LoadEvfSea1ANsbtx(void);

BOOL LoadEvfCloud1Nsbtx(void);

BOOL LoadEvfHaze1Nsbtx(void);

Process *CreateQuadGrid(void);

Process *CreateTcloudFirstQuadGrid(void);

Process *CreateTreeSecondQuadGrid(void);

Process *CreateTreeFirstQuadGrid(void);

Process *CreateSparkThirdQuadGrid(void);

Process *CreateSparkSecondQuadGrid(void);

Process *CreateSparkFirstQuadGrid(void);

Process *CreateSnowThirdQuadGrid(void);

Process *CreateSnowSecondQuadGrid(void);

Process *CreateSnowFirstQuadGrid(void);

Process *CreateSeaSecondQuadGrid(void);

Process *CreateSeaFirstQuadGrid(void);

Process *CreateCloudQuadGrid(void);

Process *CreateHazeQuadGrid(void);

class ScrollingQuadGrid;

typedef void (ScrollingQuadGrid::*ScrollingQuadGridFn)();

class ScrollingQuadGrid : public ReactiveObject {
public:
    ScrollingQuadGrid();
    virtual ~ScrollingQuadGrid() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL TryPassExecuteGate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void AdvanceScroll();
    void AdvanceWaveOffset();
    void NopScrollingQuadGrid();
    void ComputePosY();
    void ComputePosX();
    void SetTextureOffsetCoarse(u32 initWord);
    void SetTextureOffsetFine(u32 initWord);
    void SetWaveParams(u32 initWord);

    /* 3f4 */ u8 pad_3f4[0x3f8 - 0x3f4];
    /* 3f8 */ u32 mTexImageParam;
    /* 3fc */ u32 mTexPlttBase;
    /* 400 */ Vector mDrawPos;
    /* 410 */ PlaneVector mQuadOffset;
    /* 41c */ PlaneVector mScrollPos;
    /* 428 */ PlaneVector mTextureCoordEnd;
    /* 434 */ PlaneVector mScrollPerCall;
    /* 440 */ PlaneVector mSlotPosScale;
    /* 44c */ PlaneVector mTextureOffset;
    /* 458 */ PlaneVector mDrawOffset;
    /* 464 */ s16 mQuadWidth;
    /* 466 */ s16 mQuadHeight;
    /* 468 */ s16 mGridWidth;
    /* 46a */ s16 mGridHeight;
    /* 46c */ u16 mKind;
    /* 46e */ u16 mWaveAngle;
    /* 470 */ u16 mWaveAnglePerCall;
    /* 472 */ u8 pad_472[0x2];
    /* 474 */ s32 mWaveAmplitude;
    /* 478 */ s32 mWaveOffset;
    /* 47c */ s32 mAlpha;
    /* 480 */ s32 mPolygonId;
};

extern ScrollingQuadGridFn gWaveAdvanceFuncs[];
