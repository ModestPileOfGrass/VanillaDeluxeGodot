#include "itcm/irq_wake.h"

#pragma define_section ITCM ".text" ".bss" abs32 RWX
#pragma section ITCM begin

// PORT: pointers to virtual methods. On ARM: table offset, then 1. On x86: table offset + 1, then 0.
u32 gTryPassExecuteGateMethod[2] = {0x1c + 1, 0};
u32 gAdvanceOnExecuteMethod[2] = {0x18 + 1, 0};
u32 gTryPassDrawGateMethod[2] = {0x28 + 1, 0};
u32 gDrawObjectMethod[2] = {0x24 + 1, 0};
u32 gProcessExecuteResultMethod[2] = {0x20 + 1, 0};
u32 gProcessDrawResultMethod[2] = {0x2c + 1, 0};
