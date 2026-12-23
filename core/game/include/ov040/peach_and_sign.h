#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

#define PEACH_AND_SIGN_OH_CRY_STEP_WAIT_OH_FLAG 0
#define PEACH_AND_SIGN_OH_CRY_STEP_WAIT_CRY_FLAG 1
#define PEACH_AND_SIGN_OH_CRY_STEP_CRY_ANIMATION 2
#define PEACH_AND_SIGN_OH_CRY_STEP_FLIP_SIGN 3

// Values of mStep in AdvanceOhCryFallThankYouAndKiss. The ADVANCE_ steps wait for mAdvanceRequested.
// THANK_YOU_VOICE, FADE_OUT, KISS and SET_COURSE_END_FLAG count mUnk_564 down and act at 0; SECOND_WIPE counts it up
// and acts at 41. TURN_AND_SHIFT counts it down before it turns.
#define PEACH_AND_SIGN_FALL_ADVANCE_OH 0
#define PEACH_AND_SIGN_FALL_ADVANCE_CRY 40
#define PEACH_AND_SIGN_FALL_ADVANCE_ANIMATION 1
#define PEACH_AND_SIGN_FALL_TURN_TO_ANGLE 42
#define PEACH_AND_SIGN_FALL_FACE_SLOT_OBJECT 44
#define PEACH_AND_SIGN_FALL_DECREASE_ANGLE_Y 2
#define PEACH_AND_SIGN_FALL_ANIMATION_THEN_FALL 3
#define PEACH_AND_SIGN_FALL_UNTIL_LANDING 4
#define PEACH_AND_SIGN_FALL_LAND_ANIMATION_END 5
#define PEACH_AND_SIGN_FALL_LANDED_COUNT_DOWN 6
#define PEACH_AND_SIGN_FALL_TURN_AND_SHIFT 10
#define PEACH_AND_SIGN_FALL_THANK_YOU_VOICE 11
#define PEACH_AND_SIGN_FALL_FADE_OUT 20
#define PEACH_AND_SIGN_FALL_KISS 21
#define PEACH_AND_SIGN_FALL_KISS_FRAMES 22
#define PEACH_AND_SIGN_FALL_SECOND_WIPE 25
#define PEACH_AND_SIGN_FALL_SET_COURSE_END_FLAG 26
#define PEACH_AND_SIGN_FALL_DONE 27

#define PEACH_AND_SIGN_FLIP_STEP_WAIT_ADVANCE 0
#define PEACH_AND_SIGN_FLIP_STEP_FLIP_SIGN 1

class PeachAndSign;

typedef BOOL (PeachAndSign::*PeachAndSignFn)(s32);

class PeachAndSign : public ReactiveObject {
public:
    PeachAndSign() {}
    virtual ~PeachAndSign() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL AdvanceFlipSignAfterRequest(s32 argument);
    BOOL AdvanceOhCryFallThankYouAndKiss(s32 argument);
    BOOL AdvanceOhCryThenFlipSign(s32 argument);
    BOOL SetCurrentFunc(PeachAndSignFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mPeachNsbmdAndNsbca;
    /* 49c */ ModelRender mW3SignOrW6SignNsbmd;
    /* 52c */ Vector mW3SignOrW6SignPos;
    /* 53c */ Rotation mW3SignOrW6SignRotation;
    /* 548 */ u32 mFirstFallEmitterEntry;
    /* 54c */ u32 mSecondFallEmitterEntry;
    /* 550 */ u32 mUnk_550;
    /* 554 */ u8 pad_554[4];
    /* 558 */ PeachAndSignFn mCurrentFunc;
    /* 560 */ s16 mCurrentFuncStep;
    /* 562 */ s16 mStep;
// Counts down by 1 per call in most steps; step 25 of AdvanceOhCryFallThankYouAndKiss counts it up.
    /* 564 */ s16 mUnk_564;
// In AdvanceOhCryFallThankYouAndKiss: set to 5 in step 20 and to 0 in step 21, counted up in step 22.
    /* 566 */ s16 mUnk_566;
// Set to 1 by other objects that find this one by process kind 0x73; most steps that act on it clear it.
    /* 568 */ u8 mAdvanceRequested;
    /* 569 */ u8 mIsPeachShown;
    /* 56a */ u8 pad_56a[2];
};

extern const s32 gTriggerDistances[];
extern const TileBoundsRecord gPeachAndSignBoundsRecord;

Process *CreatePeachAndSign(void);
BOOL LoadPeachFilesAndW3SignAndW6Sign(void);

extern ProcessKindRecord gPeachAndSignRecord;
