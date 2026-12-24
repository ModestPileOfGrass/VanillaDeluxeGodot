// Starts the game on the world map, without the title, the file menu and the opening, and gives the screen back when the
// player leaves for the title. It calls the same game functions as the game's start-up screen and title menu.
#include "platform.h"
#include "types.h"
#include "registers.h"
#include "wireless_system_commands.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "autoload_3/root_list_and_random_state.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/common.h"
#include "main/connection_callback_queue.h"
#include "main/display_and_geometry_init.h"
#include "main/remembered_game_state.h"
#include "autoload_2/object_lists.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/save_blocks.h"
#include "main/screen_transition_process.h"
#include "main/sound_requests.h"
#include "main/wireless_connection_stages.h"
#include "ov000/camera_process.h"
#include "ov000/tile_contact_find.h"
#include "main/file_slot.h"

enum { KIND_TITLE = 4, KIND_MAP = 9, KIND_SAVE_MESSAGE = 11 };
// The values the game itself leaves for main() when it resets: go to the title at once, without the logo screens, and the
// second program on the card, the minigames.
enum { RESET_TO_TITLE = 0x100, RESET_TO_MINIGAMES = 0x10101 };

static BOOL sActive;   // this game was started by core_start
static BOOL sPending;  // the first scene is still to come
static BOOL sLeft;
static s32 sFile, sCharacter, sNew;
static s32 sMinigames;  // 1 = started with the minigames, 2 = their list was shown

extern "C" {

void (*core_title_hook)(void);

static int start(u32 value) {
    if (hw_rom == NULL) return 2;
    if (hw_frame != 0 || !game_is_booted()) {
        hw_shutdown();
        int error = hw_boot(hw_rom, hw_rom_size);
        if (error != 0) return 0x100 + error;
    }
    SYSTEM_WORK_PTR->mUnk_020 = value;
    sActive = TRUE;
    sPending = value == RESET_TO_TITLE;
    sLeft = FALSE;
    sMinigames = 0;
    return 0;
}

int core_start(int file, int character, int mode) {
    if (file < 0 || file > 2 || character < 0 || character > 1 || mode < 0 || mode > 1) return 1;
    int error = start(RESET_TO_TITLE);
    sFile = file;
    sCharacter = character;
    sNew = mode == CORE_START_NEW;
    return error;
}

int core_start_minigames(void) {
    const int error = start(RESET_TO_MINIGAMES);
    sMinigames = 1;
    return error;
}

static void leave(void) {
    if (sLeft) return;
    sLeft = TRUE;
    if (core_title_hook != NULL) core_title_hook();
}

int start_takes_reset(void) {
    if (!sActive || (SYSTEM_WORK_PTR->mUnk_020 & 0xf) != 0) return FALSE;  // the last digit is main()'s choice of program
    leave();
    return TRUE;
}

int core_left(void) { return sLeft; }

void start_reset(void) { sActive = sPending = sLeft = FALSE; }

}  // extern "C"

// As StartupScreen::RefreshResultMasks: reads all five parts of the save memory and creates the ones that were never
// written. Returns the argument for the message scene, 0 = everything is fine.
static u32 check_save(void) {
    u32 broken = 0, unreadable = 0, unwritable = 0;
    for (u32 i = 0; i < 5; i++) {
        s32 result = i < 3    ? StoreIndexAndReadSlotSaveBlock(i, &gSaveCache)
                     : i == 3 ? ReadValueTableBlock(&gSaveCache.mValueTableBlock)
                              : ReadSlotIndexBlock(&gSaveCache.mSlotIndexBlock);
        u32 bit = 0x100 << i;
        if (result == 0) continue;
        if (result == BACKUP_READ_RESULT_RESET_AND_WRITE) {
            u32 done = i < 3    ? TryResetAndWriteSlotSaveBlock(i, &gSaveCache)
                       : i == 3 ? TryResetAndWriteMarkedValueTable()
                                : TryResetAndWriteMarkedSlotIndex();
            if (done == 0) unwritable |= bit;
        } else if (result == 2) {
            broken |= bit;
        } else {
            unreadable |= bit;
        }
    }
    if (unreadable != 0) return 6;
    if (unwritable != 0) return 8;
    if (broken != 0) return broken | ((broken & 0x1000) != 0 ? 7 : 5);
    return 0;
}

// A new save memory gets its parts here when the game starts with the minigames.
extern "C" void start_make_save(void) {
    if (sActive) check_save();
}

// The first page of the minigames (one console or several) was already answered in the menu. 1 = go on to the list, 2 = the
// player came back from the list: the menu takes over, 0 = the page is shown as in the original.
extern "C" int start_minigames_page(void) {
    if (!sActive || sMinigames == 0) return 0;
    if (sMinigames++ == 1) return 1;
    leave();
    return 2;
}

static u32 sOptions;
void start_options(uint32_t pad_bits) {
    if ((pad_bits & 0x10000) != 0) sOptions = pad_bits;
}

extern "C" void start_options_apply(void) {  // the game's side, main/sound_requests.cpp. The same as its own pages do
    if (sOptions == 0) return;
    const u32 sound = sOptions >> 17 & 3, layout = sOptions >> 19 & 1;
    sOptions = 0;
    SlotIndexBlock *block = &gSaveCache.mSlotIndexBlock;
    if (sound > 2 || gLinkSessionKind != 0 || (block->mCaptureOutputLevel == sound && block->mButtonLayout == layout)) return;
    SetCaptureOutputLevel(sound);
    gButtonLayouts[0] = layout;
    block->mButtonLayout = layout;
    SetActionMasksByButtonLayout(layout, 0);
    TryWriteMarkedSlotIndexBlock(block);
}

// Called by the game before it creates a scene. FALSE: it creates none, the screens stay black.
BOOL start_may_create_scene(void) {
    if (!sActive || gRequestedKind != KIND_TITLE) {
        if (!sPending || gRequestedKind != KIND_SAVE_MESSAGE) return TRUE;
        // The settings part of the save memory was never written or is damaged: check_save decides.
        gIsEndFadeBitsActionEnabled = 1;
    }
    if (!sPending) {
        leave();
        return FALSE;
    }
    sPending = FALSE;
    SYSTEM_WORK_PTR->mUnk_020 = 0;
    SetStartupScreenValue(0);
    u32 message = check_save();
    if (message != 0) {  // the game's own message scene repairs the file and then leaves for the title
        gIsEndFadeBitsActionEnabled = 0;
        gRequestedKind = KIND_SAVE_MESSAGE;
        gRequestedKindParam = message;
        return TRUE;
    }
    gButtonLayouts[0] = gSaveCache.mSlotIndexBlock.mButtonLayout;
    SetCaptureOutputLevel(gSaveCache.mSlotIndexBlock.mCaptureOutputLevel);
    // What the title does when it is created
    gCurrentKind = KIND_TITLE;
    gLinkSessionKind = 0;
    gIsEndFadeBitsActionEnabled = 1;
    RegisterMessageScreenCallbacks();
    ShutDownConnection();
    // The random numbers come from the turns since the title. Here there were none, so every start would be the same.
    if (!hw_fixed_clock) {
        int clock[7];
        host_clock(clock);
        gByteExchangeSeed = (clock[5] * 60 + clock[6]) * 13;
        gParticleRandomState = gByteExchangeSeed * 0x10dcd + 1;
    }
    gZoom[0] = 0x1000;
    gViewLeft[0] = gViewTop[0] = 0;
    gViewWidth[0] = 0x100000;
    gViewHeight[0] = 0xc0000;
    // What its file menu does with the chosen file
    if (sNew) TryResetAndWriteSlotSaveBlock(sFile, &gSaveCache);
    gCharacterIndex = sCharacter;
    SetSoundCharacterIndex(sCharacter);
    if (TryReadSlotSaveBlockIntoCounters(sFile, 0, &gSaveCache) == 0) return TRUE;  // has asked for the message scene
    BOOL written = (gSaveCache.mWrittenBits & 1) != 0;
    gRequestedKind = KIND_MAP;
    gRequestedKindParam = written ? gSaveCache.mWorldIndex : 0;
    return TRUE;
}
