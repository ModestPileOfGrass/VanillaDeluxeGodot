#include "ov130/mode_menu_screen.h"
#include "types.h"
#include "main/nameplate_screen.h"
#include "autoload_2/process_create_delete.h"
#include "ov130/common.h"
#include "ov130/entry_menu_screen.h"
#include "ov130/quaternion.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"

inline EntryMenuScreen::~EntryMenuScreen() {}

Process *CreateKind329(void) {
    return new ModeMenuScreen();
}

void ModeMenuScreen::SetEntryCount() {
    mEntryCount = 5;
}

char *ModeMenuScreen::GetEntryText(s32 entryIndex) {
    return gMenuEntryLabels[entryIndex];
}

void ModeMenuScreen::RequestEntryScene(s32 entryIndex) {
    switch (entryIndex) {
        case 0:
            SetMenuLevel(1);
            RequestObjectIfChangedWithValue(0x153, 0, 0);
            break;
        case 1:
            gObjectIdToRequest = 0x14a;
            RequestObjectIfChangedWithValue(0x14e, 0, 0);
            SetMenuLevel(2);
            break;
        case 2:
            gObjectIdToRequest = 0x14a;
            RequestObjectIfChangedWithValue(0x14e, 1, 0);
            SetMenuLevel(2);
            break;
        case 3:
            gObjectIdToRequest = 0x14a;
            RequestObjectIfChangedWithValue(0x14e, 2, 0);
            SetMenuLevel(2);
            break;
        case 4:
            gObjectIdToRequest = 0x152;
            RequestObjectIfChangedWithValue(0x14e, 3, 0);
            SetMenuLevel(2);
            break;
    }
    mIsTouchPickEnabled = 0;
}

ProcessKind gKindRecord329 = {CreateKind329, 0x149, 0x149};

char *gMenuEntryLabels[5] = {"1P MODE", "MULTIBOOT VS MENU MODE", "ROM VS MENU MODE - PARENT", "ROM VS CHILD",
                             "ROM VS FAKE CHILD"};
