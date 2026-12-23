#include "autoload_3/cartridge_rom_state.h"
#include "card_backup_identify_and_requests.h"

u32 gRomBaseOffset;
CARDRomStat rom_stat __attribute__((aligned(32)));
