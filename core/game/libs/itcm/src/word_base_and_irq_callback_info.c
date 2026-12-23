#include "interrupt_table_entry_nop.h"
#include "interrupt_control_4.h"
#include "interrupt_control_5.h"
#include "interrupt_control_6.h"
#include "interrupt_control_7.h"

void (*gWordBase[0x1000])(void) = {  // PORT: size, see the header
    NopInterruptTableEntry, NopInterruptTableEntry, NopInterruptTableEntry, OSi_IrqTimer0, OSi_IrqTimer1, OSi_IrqTimer2,
    OSi_IrqTimer3, NopInterruptTableEntry, OSi_IrqDma0,   OSi_IrqDma1,   OSi_IrqDma2,   OSi_IrqDma3,
    NopInterruptTableEntry, NopInterruptTableEntry, NopInterruptTableEntry, NopInterruptTableEntry, NopInterruptTableEntry, NopInterruptTableEntry,
    NopInterruptTableEntry, NopInterruptTableEntry, NopInterruptTableEntry, NopInterruptTableEntry,
};

#pragma explicit_zero_data on
OSIrqCallbackInfo OSi_IrqCallbackInfo[8] = {0};
#pragma explicit_zero_data off
