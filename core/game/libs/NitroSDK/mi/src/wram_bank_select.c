#include "wram_bank_select.h"

// Writes bank to the WRAM bank control byte at 0x4000247.
void MI_SetWramBank(u32 bank) {
    *(u8 *) HW_PTR(0x04000247) = bank;
}
