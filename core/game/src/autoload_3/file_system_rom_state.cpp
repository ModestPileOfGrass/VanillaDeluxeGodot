#include "autoload_3/file_system_rom_state.h"
#include "sound_archive_stream.h"
#include "overlay_rom_loader.h"

u32 is_init;
u32 fsi_card_lock_id;
u32 fsi_default_dma_no;
Unk0206a7a8 fsi_ovt9;
Unk0206a7a8 fsi_ovt7;
FSArchive fsi_arc_rom;
