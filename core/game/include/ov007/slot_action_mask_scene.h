#pragma once

#include "types.h"
#include "main/second_startup_screen.h"

struct ProcessKind;

class SlotActionMaskScene : public ScreenTransitionProcess {
public:
    SlotActionMaskScene() {}
    virtual ~SlotActionMaskScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();

    /* 64 */ s32 mSelectedIndex;
    /* 68 */ s32 mChoiceIndices[6];
};

Process *CreateSlotActionMaskScene(void);

extern u16 gChoiceValues[6];
extern s32 gChoiceTargetIndices[6];

extern ProcessKind gSlotActionMaskSceneRecord;
