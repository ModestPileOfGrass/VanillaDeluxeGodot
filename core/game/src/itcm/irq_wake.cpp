#include "itcm/irq_wake.h"
#include "interrupt_control_4.h"
#include "autoload_2/approach_target_values.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_kinds.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "main/second_startup_screen.h"
#include "main/plane_vector.h"
#include "main/file_slot.h"
#include "ov009/common.h"
#include "autoload_3/irq_wait_and_sub_bg_scroll_state.h"
#include "main/common.h"
#include "thread_scheduler.h"

void IrqWakeThreads(void) {
    u32 *words;

    OS_WakeupThread(&gIrqCountThreadQueue);
    OS_WakeupThread(&gNextIrqThreadQueue);
    words = (u32 *) gWordBase + 0xc00;
    words[0x3fe] |= 1;
}

void IrqWakeThreadsAndStopOrResetDma(void) {
    u32 *words;

    OS_WakeupThread(&gIrqCountThreadQueue);
    OS_WakeupThread(&gNextIrqThreadQueue);
    words = (u32 *) gWordBase + 0xc00;
    words[0x3fe] |= 1;
    gTileMapView->StopOrResetDmaChannels();
}

void IrqWakeThreadsAndWriteScroll(void) {
    u32 *words;

    OS_WakeupThread(&gIrqCountThreadQueue);
    OS_WakeupThread(&gNextIrqThreadQueue);
    words = (u32 *) gWordBase + 0xc00;
    words[0x3fe] |= 1;
    gIrqTitleSequence->mScrollingBackground.WriteScrollAndTileData();
}

void NopBeforeResetDisplayRegisters(void) {}
