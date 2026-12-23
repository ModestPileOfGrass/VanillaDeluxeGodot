#pragma dont_inline on

#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/system_init_and_sleep.h"
#include "ov001/common.h"
#include "types.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "registers.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/connection_callback_queue.h"
#include "vram_load_2d_graphics.h"
#include "wireless_system_commands.h"
#include "file_archive_access.h"

#pragma explicit_zero_data on
#pragma define_section ZERO_TEXT ".text"                                                                               \
                                 ".bss" abs32 RWX
#pragma section ZERO_TEXT begin

u8 gUnusedZeroTextBlock[0x14] = {0};

#pragma section ZERO_TEXT end
#pragma explicit_zero_data reset

Vector::Vector() {}

Rotation::Rotation() {}

BandPoint::BandPoint() {}

EmptyLinkList::EmptyLinkList() {
    mUnk_00 = 0;
    mLastLink = 0;
}

ObjectIdList::ObjectIdList() {}

// Not called. Its destructor calls make this file hold the copies of these destructors.
void DestroyEach(Rotation *rotation, Vector *vector, ScreenTransitionHolder *holder, TwoPointLine *twoPointLine,
                 PlaneVector *planeVector, AngleLine *angleLine, BandPoint *bandPoint) {
    bandPoint->BandPoint::~BandPoint();
    angleLine->AngleLine::~AngleLine();
    planeVector->PlaneVector::~PlaneVector();
    twoPointLine->TwoPointLine::~TwoPointLine();
    holder->ScreenTransitionHolder::~ScreenTransitionHolder();
    vector->Vector::~Vector();
    rotation->Rotation::~Rotation();
}

int main(void) {
    u32 mainFunctionIndex;
    u32 startupScreenValue;
    u32 startupUnreadValue;

    if (ConnectionMB_IsMultiBootChild() != 0) {
        if (DoesParentGgidMatchAnyInfo() != 0) {
            mainFunctionIndex = 0;
        } else {
            mainFunctionIndex = 1;
        }
        startupScreenValue = 0;
    } else {
        mainFunctionIndex = SYSTEM_WORK_PTR->mUnk_020 & 0xf;
        startupScreenValue = (SYSTEM_WORK_PTR->mUnk_020 & 0xf00) >> 8;
    }
    startupUnreadValue = (SYSTEM_WORK_PTR->mUnk_020 & 0xf0000) >> 16;
    SetMainFunctionIndex(mainFunctionIndex);
    SetStartupScreenValue(startupScreenValue);
    SetStartupUnreadValue(startupUnreadValue);
    while (1) {
        RunMainFunction();
    }
}
