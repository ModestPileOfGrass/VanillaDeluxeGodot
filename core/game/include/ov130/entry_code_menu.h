#pragma once

#include "types.h"
#include "ov130/entry_menu_screen.h"

struct ProcessKind;

extern ProcessKind gKindRecord338;

class Process;

Process *CreateEntryCodeMenu(void);

class EntryCodeMenu : public EntryMenuScreen {
public:
    EntryCodeMenu() {}
    virtual ~EntryCodeMenu() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual void SetEntryCount();
    virtual char *GetEntryText(s32 entryIndex);
    virtual void RequestEntryScene(s32 entryIndex);
};

extern u16 gMenuEntryCodes[];
