// The level's tiles around the view, for scenery that is not made of tiles (host_lists.cpp, scripts/core/hd/render).
// level_tiles: those of the picture that is shown, noted by sys_wide.cpp when it was prepared. So a hit block changes in the
// same picture in which it jumps, and a preview that is taken back takes its tiles along. Without wide lists: as they are now.
#include "ov010/slot_player.h"
#include "platform.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/display_and_geometry_init.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/slot_players.h"
#include "ov000/course_scene.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_display_layers.h"
#include "ov000/tile_map_view_ov000.h"

enum { LEVEL = 3, MORE = 256 };   // pixels more than the DS picture on each side: enough for a 21:9 window and one screen ahead

// out: x and y of the first cell, columns, rows, then one tile number per cell, row by row (0 = nothing there or outside).
// Returns how many numbers there are, 0 without a level or when they do not fit.
extern "C" int wide_level_tiles(int32_t *out, int room);  // sys_wide.cpp, -1 = no lists
extern "C" int level_tiles_now(int32_t *out, int room) {
    if (gCurrentKind != LEVEL || gTileMapView == NULL || gTilePages[0] == NULL || GetObjectBySlot(gCurrentSlot) == NULL) return 0;
    const s32 slot = gCurrentSlot;
    const s32 left = ((gViewLeft[slot] >> 12) - MORE) >> 4, top = ((gViewTop[slot] >> 12) >> 4) - 1;
    const s32 cols = ((gViewWidth[slot] >> 12) + 2 * MORE) / 16 + 2, rows = (gViewHeight[slot] >> 12) / 16 + 3;
    if (cols <= 0 || rows <= 0 || 4 + cols * rows > room) return 0;
    out[0] = left, out[1] = top, out[2] = cols, out[3] = rows;
    int32_t *o = out + 4;
    for (s32 y = top; y < top + rows; y++)
        for (s32 x = left; x < left + cols; x++) {
            s32 value = 0;
            if (x >= 0 && y >= 0 && x < 0x200 && y < 0x100) {
                const u16 *page = gTilePages[gTileMapView->GetTilePageIndex(x * 16, y * 16)];
                if (page != NULL) value = page[(x & 15) + ((y & 15) << 4)];
            }
            *o++ = value;
        }
    return 4 + cols * rows;
}

extern "C" int level_tiles(int32_t *out, int room) {
    const int n = wide_level_tiles(out, room);
    return n >= 0 ? n : level_tiles_now(out, room);
}
