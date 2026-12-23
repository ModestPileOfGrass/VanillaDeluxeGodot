#pragma once

#include "types.h"
#include "ov000/common.h"

class Vector;

class Process;

struct ProcessKind;

class FixedOrthographicCamera;

#define GLYPH_LINE_STATE_KEPT 2

// GlyphLine: the first and last glyph index and the row of one added line of glyphs.
typedef struct GlyphLine {
    /* 00 */ u8 mFirstGlyphIndex;
    /* 01 */ u8 mLastGlyphIndex;
    /* 02 */ u8 mHomeY;
    /* 03 */ u8 mLevelOffset;
    /* 04 */ u8 mLineState;
    /* 05 */ u8 pad_05[3];
    /* 08 */ s32 mWaveFrames;
} GlyphLine;

// TouchRipple: a ring that grows from a touch point; a glyph inside it is handed a speed at most once, and the glyph
// nearest to the touch point blinks and picks the sound.
class TouchRipple {
public:
    TouchRipple();
    ~TouchRipple();
    s32 ComputeNearestGlyphSoundId();
    s32 GetNearestGlyphIndex(s32 pointX, s32 pointY);
    void CombineGlyphIntoReachedMask(s32 glyphIndex);
    s32 ReachGlyphAndGetSpeed(s32 glyphX, s32 glyphY, s32 glyphIndex, s32 rippleIndex);
    BOOL IsGlyphReached(s32 glyphIndex);
    void StartAtPoint(s32 pointX, s32 pointY);
    BOOL IsActive();
    BOOL IsInactive();
    BOOL IsGlyphBlinkOn(s32 glyphIndex);
    void AdvanceBlinkTimer();
    void AdvanceRadius();
    void CombineLineGlyphsIntoReachedMask(s32 lineIndex);
    void ResetState();

    /* 00 */ s32 mRadius;
    /* 04 */ s32 mRadiusSquared;
    /* 08 */ s32 mGlyphSpeed;
    /* 0c */ s32 mIsActive;
    /* 10 */ s32 mCenterX;
    /* 14 */ s32 mCenterY;
    /* 18 */ s32 mNearestGlyphIndex;
    /* 1c */ s32 mBlinkTimer;
// TouchRipple.mReachedMask: one bit per glyph index, set for glyphs the ring has covered and for every glyph of a
// line record that the glyph code switches off.
    /* 20 */ u32 mReachedMask[4];
};

extern const s32 gGlyphFirstSoundIds[26];
extern const s32 gGlyphSecondSoundIds[22];
extern const s32 gGlyphThirdSoundIds[7];
extern ProcessKind gFixedOrthographicCameraRecord;

Process *CreateFixedOrthographicCamera(void);

void StartSoundAtPoint(s32 pointX, s32 pointY, s32 soundId);

s32 GetInactiveRippleIndex(void);

void CombineLineIntoAllReachedMasks(s32 lineIndex);
void ApplyRipplesToGlyph(s32 glyphIndex);
void AdvanceLineGlyphRipples(s32 lineIndex);
void AdvanceRippleRadii(void);

BOOL IsGlyphBlinkOnInAnyRipple(s32 glyphIndex);

void AdvanceRippleBlinkTimers(void);
void AdvanceTouchRipples(void);
void SetSubBlendFadeRequested(void);

BOOL IsFlyOffStageNonZero(void);

void DrawGlyphsIfStateInRange(void);

class FixedOrthographicCamera : public CameraPose {
public:
    virtual ~FixedOrthographicCamera() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    Vector VectorWrapper(s32 valueX, s32 valueY, s32 valueZ);
    void SetOrthoProjection(s32 top, s32 bottom, s32 left, s32 right);
    void AdvanceState();
    void SetState(s32 stateIndex);
    void AdvanceOrthoView();
    void NopStateHandler();

    /* 108 */ void (FixedOrthographicCamera::*mStateFunc)();
    /* 110 */ Vector mUnk_110;
    /* 120 */ s32 mState;
    /* 124 */ s32 mEnterPending;
    /* 128 */ u8 pad_128[0x10];
};
