#include "autoload_3/thread_and_vram_state.h"
#include "thread_scheduler_2.h"

u32 sSubBGExtPltt;
u32 OSi_IsThreadInitialized;
OSThread **OSi_CurrentThreadPtr;
void (*OSi_SystemCallbackInSwitchThread)(OSThread *, OSThread *);
u32 OSi_ThreadIdCount;
u32 OSi_RescheduleCount;
u8 *OSi_StackForDestructor;
u32 gLockInitialized;
s32 gIrqStackCheckOffset;
u32 sTexLCDCBlk2;
u32 sTex;
u32 gTextureLoadBankMask;
u32 gTexturePaletteLoadBankMask;
u32 sTexPltt;
u32 sTexLCDCBlk1;
u32 sBGExtPltt;
u32 gBgExtPaletteLoadBase;
u32 gBgExtPaletteLoadBaseOffset;
u32 sOBJExtPltt;
u32 gObjExtPaletteLoadBase;
OSThreadInfo OSi_ThreadInfo;
OSThread OSi_IdleThread;
