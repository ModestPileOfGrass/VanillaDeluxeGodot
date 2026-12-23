#pragma once

#include "types.h"
#include "main/end_fade_process.h"

class SlidingPlayerNameplate;

// Values of NameplateScreen::mState.
#define NAMEPLATE_STATE_LOAD_OVERLAYS 0
#define NAMEPLATE_STATE_UNTIL_CALLBACK_DONE 1
#define NAMEPLATE_STATE_UNTIL_ALL_SYNC_BITS_SET 2
#define NAMEPLATE_STATE_REQUEST_OBJECT 4

class NameplateScreen : public EndFadeProcess {
public:
    virtual ~NameplateScreen() {}
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();

    /* 64 */ SlidingPlayerNameplate *mElements;
    /* 68 */ s32 mScrollPosX;
    /* 6c */ s32 mState;
    /* 70 */ s32 mStateCounter;
    /* 74 */ u16 mTimer;
    /* 76 */ u16 mElementSetupFrames;
    /* 78 */ u8 mSetupElementCount;
    /* 79 */ u8 mHasElements;
    /* 7a */ u8 pad_7a[0x2];
};

struct NameplateScreenRecord {
    NameplateScreen *(*mUnk_00)(void);
    u32 mUnk_04;
};

extern u16 gNextObjectId;
extern u16 gLoadedObjectId;
extern NameplateScreenRecord gNameplateScreenRecord;

extern "C" {
void ClearFourWordTable(void);
}

void ResetNextAndLoadedObjectIdToNone(void);
