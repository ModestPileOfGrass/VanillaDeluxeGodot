#pragma once

#include "types.h"
#include "ov130/entry_menu_screen.h"

struct ProcessKind;

class Process;

class ModeMenuScreen;

Process *CreateKind329(void);

extern ProcessKind gKindRecord329;

class ModeMenuScreen : public EntryMenuScreen {
public:
    ModeMenuScreen() {}
    virtual ~ModeMenuScreen() {}
    virtual void SetEntryCount();
    virtual char *GetEntryText(s32 entryIndex);
    virtual void RequestEntryScene(s32 entryIndex);
};

extern char *gMenuEntryLabels[];
