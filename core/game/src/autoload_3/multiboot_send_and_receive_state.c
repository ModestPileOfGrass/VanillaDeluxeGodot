#include "autoload_3/multiboot_send_and_receive_state.h"
#include "multiboot_parent_callback_and_block_info.h"
#include "multiboot_beacon_and_game_info.h"
#include "game_info_block_types.h"

u8 gNextSeqNoFixed;
GameInfoBlock *brecvBuffp;
void (*sUnlockFunc)(void);
void (*sSendVolatCallback)(u32);
void (*sLockFunc)(void *a);
Unk02097edc *mbrsp;
u32 sSendVolatCallbackTimming;
Unk02097ee8 mbss;
GameInfoBlock gGameInfoBlock __attribute__((aligned(32)));
WMBssDesc bssDescbuf __attribute__((aligned(32)));
