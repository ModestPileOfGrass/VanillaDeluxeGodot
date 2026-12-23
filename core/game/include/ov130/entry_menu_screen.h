#pragma once

#include "types.h"
#include "main/end_fade_process.h"

class EntryMenuScreen : public EndFadeProcess {
public:
    EntryMenuScreen() {}
    virtual ~EntryMenuScreen();
    virtual BOOL TryPassCreateGate();
    virtual BOOL TryPassExecuteGate();
    virtual void SetEntryCount() = 0;
    virtual char *GetEntryText(s32 entryIndex) = 0;
    virtual void RequestEntryScene(s32 entryIndex) = 0;
    void RefreshBg1Scr();
    void MoveSelectedEntry();
    BOOL TryAdvanceDownRepeat();
    BOOL TryAdvanceUpRepeat();
    void PickSelectedOrTouchedEntry();

// Gate for the touch pick only; the press that picks the selected entry does not test it.
    /* 64 */ BOOL mIsTouchPickEnabled;
    /* 68 */ s32 mEntryCount;
    /* 6c */ s32 mSelectedEntryIndex;
// Calls the bit has been held since the last repeat; counts up to the limit and then restarts.
    /* 70 */ s16 mUpRepeatFrames;
    /* 72 */ s16 mDownRepeatFrames;
// Call count after which the next repeat comes: set from the table entry at the stage, then the stage steps up to 4; 0
// while the bit is not held.
    /* 74 */ s16 mUpRepeatFrameCount;
    /* 76 */ s16 mUpRepeatStage;
    /* 78 */ s16 mDownRepeatFrameCount;
    /* 7a */ s16 mDownRepeatStage;
};

extern const s16 gEntryMenuRepeatFrameCounts[];
