#include "card_rom_backup_access.h"
#include "registers.h"

// Waits for the card to be idle, then writes the 8 command bytes of a ROM operation, high byte first.
void CARDi_SetRomOp(u32 cmd1, u32 cmd2) {
    while (reg_MI_MCCNT1 & 0x80000000) {
    }
    reg_MI_MCCNT0_B1 = 0xc0;
    reg_MI_MCCMD0_B0 = cmd1 >> 24;
    reg_MI_MCCMD0_B1 = cmd1 >> 16;
    reg_MI_MCCMD0_B2 = cmd1 >> 8;
    reg_MI_MCCMD0_B3 = cmd1;
    reg_MI_MCCMD1_B0 = cmd2 >> 24;
    reg_MI_MCCMD1_B1 = cmd2 >> 16;
    reg_MI_MCCMD1_B2 = cmd2 >> 8;
    reg_MI_MCCMD1_B3 = cmd2;
}
