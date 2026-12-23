// What the game shows, as lists: the level's tiles, objects, sprites, camera, windows, blending and screen changes.
// Reaches past the original 256 pixels on both sides. Drawing only: nothing here is ever read by the game.
//
//   Classic, wide or smooth   the lists plus wide_layer_pixels and wide_sprite_pixels give the DS picture at any width
//                             and at any moment between two frames. wide_compose() does exactly that on the CPU; it is
//                             the reference: with width 256, time 1 and smooth 0 it equals gfx2d_line pixel for pixel.
//   Deluxe                    the same lists say what everything IS (tile number, behaviour, object class, state), so
//                             it can be drawn as something else.
//
// Use: hw_step(), then wide_frame(). The result stays valid until the next hw_step().
//
// Numbers
//   Positions are whole numbers, 4096 = 1 DS pixel ("fx"). Level positions: x right, y DOWN, (0,0) = the level's corner.
//   An object of the game at mPos (y up) is at x = mPos.x, y = -mPos.y here.
//   Everything that moves has the value of this frame and prev_*, the value one frame earlier. For a moment t (0..1)
//   between the two: value = prev + (now - prev) * t. prev is already right for that: after a jump, a door, a new area
//   or for a new thing it is equal to the value of now, so nothing ever slides where it should not.
//
// Where a level position is on the picture (origin: wide_origin(), DS pixels from the left border of the wide picture)
//   px = (x - camera.x) / 4096 / zoom + origin        py = (y - camera.y) / 4096 / zoom
//   To keep pixel art still, round (camera - origin) once per picture to whole OUTPUT pixels and use that one number for
//   everything in the level; round an object's own position separately.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t wide_fx;  // 4096 = 1 DS pixel

enum {
    WIDE_MAX_EXTRA = 128,  // DS pixels on each side of the original picture
    WIDE_MAX_WIDTH = 256 + 2 * WIDE_MAX_EXTRA,
    WIDE_MAX_SCALE = 8,
    WIDE_W_16_10 = 308,    // 192 * 16 / 10, even
    WIDE_W_16_9 = 342,     // 192 * 16 / 9, even
    WIDE_W_21_9 = 448,     // 192 * 21 / 9
};

// Flags of a frame
enum {
    WIDE_LEVEL = 1,     // a level is shown: camera, tiles and level positions are filled
    WIDE_WIDEN = 2,     // there is something to show outside the original picture
    WIDE_CUT = 4,       // another place than one frame ago (also in every prev_*)
    WIDE_PLAIN = 8,     // no layers this time (picture from memory, blank): show the plain DS picture
    WIDE_FROZEN = 16,   // the game holds the action (pause, power-up, door)
    WIDE_WRAP = 32,     // the level is a ring sideways: the left end follows on the right end
    WIDE_EXACT = 64,    // layer positions have their fraction
};

// ---------------------------------------------------------------- camera
typedef struct WideCamera {
    wide_fx x, y, prev_x, prev_y;    // level position of the original picture's upper left corner, with fraction
    int32_t zoom, prev_zoom;         // 4096 = 1 level pixel per DS pixel, more = the camera is farther away
    // What may be shown: this part of the level (view zone and camera stops). Beyond it lie other rooms or secrets.
    wide_fx left, right, top, bottom;
    // The same as free room beside the original picture, DS pixels (0 or more). wide_origin() uses it.
    int16_t room_left, room_right;
    // The same with fraction, and one frame earlier. Blend these like x and y, else the view shakes at the end of a zone.
    wide_fx free_left, free_right, prev_free_left, prev_free_right;
    int16_t shake_x, shake_y;        // DS pixels, already inside x and y
} WideCamera;

// ---------------------------------------------------------------- tiles: 16 x 16 level pixels
enum {
    WIDE_TILE_BG = 1,     // drawn by the tile layer (layer[camera layer])
    WIDE_TILE_BLOCK = 2,  // drawn by the game as a 3D square: ? block, brick, coin ... `block` says which picture
    WIDE_TILE_CHANGED = 4,  // other tile than at the last frame
};
typedef struct WideTile {
    uint16_t tile;        // tile number in the level's set: 0x000.. common tiles, 0x100.. the tileset, 0x400.. its second part
    uint8_t block;        // picture number of a 3D square, 0 = none. Animated ones change from frame to frame
    uint8_t flags;        // WIDE_TILE_*
    uint32_t behaviour;   // the game's own collision and behaviour bits for this tile
} WideTile;

typedef struct WideTileChange {   // a hit block, a broken brick, a collected coin, a bridge that opens ...
    int16_t tx, ty;               // cell in the level (level pixels / 16)
    uint16_t from, to;            // tile numbers
} WideTileChange;

// Any part of the level, not only the view. Cells outside the level get tile 0 and behaviour 0. Returns 0 when no level runs.
int wide_tiles(int tx, int ty, int cols, int rows, WideTile *out);

// ---------------------------------------------------------------- objects of the game
enum {
    WIDE_OBJ_VISIBLE = 1,     // the game draws it (or would draw it, if it were inside the DS picture)
    WIDE_OBJ_NEW = 2,         // did not exist one frame ago
    WIDE_OBJ_JUMP = 4,        // moved too far to be a movement: prev_* are equal to now
    WIDE_OBJ_PLAYER = 8,
    WIDE_OBJ_REACTIVE = 16,   // behaviour, power and size are filled
    WIDE_OBJ_DEFEATED = 32,
    WIDE_OBJ_MODEL = 64,      // model and anim_frame are filled (only with the optional hook wide_note_model)
    WIDE_OBJ_SPRITE = 128,    // draws with sprites
};
typedef struct WideObject {
    uint32_t id;              // the same number as long as this object lives, never used twice in one run
    uint16_t kind;            // class number (process kind of the decompilation, include/autoload_2/process_kinds.h)
    uint16_t order;           // place in the game's drawing order
    uint32_t param;           // what the level data says about it (colour, direction, content ...)
    uint32_t flags;           // WIDE_OBJ_*
    wide_fx x, y, z, prev_x, prev_y, prev_z;   // level position; z: larger = nearer to the viewer
    int32_t vx, vy;           // speed, fx per frame, y down
    int16_t rot_x, rot_y, rot_z;               // 65536 = full turn, as the game has it
    int16_t prev_rot_x, prev_rot_y, prev_rot_z;
    int32_t scale_x, scale_y, scale_z;         // 4096 = 1
    uint8_t facing;           // 0 right, 1 left
    uint8_t slot;             // player number, or the player it belongs to
    int16_t power;            // player: power-up state
    int32_t behaviour;        // enemy: behaviour state (stomped, carried, thrown ...); player: 0
    int32_t step;             // step inside the running action
    const void *action;       // the running action function. Compare only; hw_function_name() gives its name in tests
    int16_t half_w, half_h;   // size the game uses for "is it in view", DS pixels
    // Which 3D models it draws, with animation and frame: gfx3d_model in gfx3d.h with the same number in `object`.
    // Which picture a sprite shows: WideSprite.tile.
    const void *model;        // model resource drawn first by this object, NULL = unknown
    int32_t animation;        // player: animation number of the game. Others: -1
    wide_fx anim_frame;       // 4096 = one animation frame
    int16_t first_sprite, sprite_count;        // its entries in WideFrame.sprite, sprite_count 0 = none
} WideObject;

// ---------------------------------------------------------------- sprites
enum {
    WIDE_SPR_SCREEN = 1,      // belongs to the screen (counters, menus): x, y are DS pixels from the original corner
    WIDE_SPR_NEW = 2,
    WIDE_SPR_JUMP = 4,
    WIDE_SPR_AFFINE = 8,      // pa..pd are used, mirroring is inside them
    WIDE_SPR_HFLIP = 16,
    WIDE_SPR_VFLIP = 32,
    WIDE_SPR_BLEND = 64,      // see-through: eva parts of it, evb parts of what is behind (WideBand)
    WIDE_SPR_WINDOW = 128,    // not a picture but a mask for the sprite window
};
typedef struct WideSprite {
    uint32_t id;              // stable; 0 = unknown, then prev_* come from comparing the pictures of two frames
    uint32_t object;          // WideObject.id of the object that drew it, 0 = unknown
    uint16_t kind;            // its class number
    uint16_t part;            // which of its sprites
    uint32_t flags;           // WIDE_SPR_*
    wide_fx x, y, prev_x, prev_y;   // upper left corner of the box: level position, or screen position (WIDE_SPR_SCREEN)
    uint8_t w, h;             // picture, 8..64
    uint8_t box_w, box_h;     // drawn area
    uint8_t priority;         // 0 = front. In front of the layers with the same number
    uint8_t palette;
    uint8_t alpha;            // bitmap sprites: 1..15 -> weight (alpha + 1) / 16, else 0
    uint8_t slot;             // hardware entry
    uint16_t tile;            // picture number: first tile in the sprite sheet (stable inside a scene)
    uint16_t resized;         // 1: its box has another size than one frame ago (next animation picture)
    int16_t pa, pb, pc, pd, prev_pa, prev_pb, prev_pc, prev_pd;  // from the middle of the box, 256 = 1
    uint64_t picture;         // equal numbers = equal pixels, for a texture cache
} WideSprite;
// w x h pixels, 0xAABBGGRR, not mirrored.
void wide_sprite_pixels(int index, uint32_t *out, int pitch);

// ---------------------------------------------------------------- backgrounds
typedef struct WideLayer {
    uint8_t shown;
    uint8_t kind;             // GFX2D_BG_* of gfx2d.h. GFX2D_BG_3D: the 3D picture
    uint8_t priority;         // 0 = front; same number: lower layer number in front
    uint8_t wrap;             // repeats
    uint8_t is_level;         // the level's own tiles: WideFrame.tile has their meaning
    uint8_t by_line;          // the position differs from line to line: use line_x, line_y
    uint8_t scroll_only;      // matrix is 1:1
    uint8_t mosaic;           // block size, 1 = off
    int16_t w, h;             // picture size
    int16_t art;              // which background picture of the game this is, -1 = unknown
    int16_t art_palette;
    int32_t follow;           // moves this much when the camera moves by 1 sideways, 4096 = 1 (0: fixed, far away)
    // Picture position at the original picture's upper left corner. x and y repeat with w and h when wrap is set.
    wide_fx x, y, prev_x, prev_y;
    int16_t pa, pb, pc, pd, prev_pa, prev_pb, prev_pc, prev_pd;  // 256 = 1
    const wide_fx *line_x, *line_y, *line_prev_x, *line_prev_y;  // 192 values
    uint32_t version;         // changes when its pixels change (animated tiles, new columns)
} WideLayer;
// Any part of the layer's picture, 0xAABBGGRR, A = 0 where it is transparent. Only until the next hw_step().
void wide_layer_pixels(int layer, int x, int y, int w, int h, uint32_t *out, int pitch);

// ---------------------------------------------------------------- windows, blending, brightness
// Lines with the same settings. Most frames have one band.
typedef struct WideBand {
    int16_t y0, y1;           // DS lines y0 .. y1-1
    uint8_t shown;            // bit 0..3 layers, 4 sprites
    uint8_t windows;          // bit 0: window 0, 1: window 1, 2: sprite window. 0 = no windows: everything is allowed
    uint8_t in0, in1, objwin, out;   // what is allowed where: bits 0..3 layers, 4 sprites, 5 colour effects
    int16_t win[2][4];        // window n: pixels [0]..[1]-1 and [2]..[3]-1. 0 and 256 reach to the wide picture's border
    uint8_t effect;           // 0 none, 1 blend, 2 brighter, 3 darker
    uint8_t first, second;    // which layers: bits 0..3 layers, 4 sprites, 5 backdrop
    uint8_t eva, evb, evy;    // 0..16
    int8_t master;            // -16 (black) .. 16 (white)
} WideBand;

// ---------------------------------------------------------------- screen changes
typedef struct WideWipe {
    uint8_t active;
    uint8_t closing;          // 1 the picture goes away, 0 it comes back
    uint8_t mode;             // 0 brightness, 1 window, 2 shape
    uint8_t shape;            // mode 2: 0..9, number of the game's shape model (Mario, Luigi, wave ...)
    uint8_t character;        // player character, for a shape of his own
    int32_t level, prev_level;  // 0 = everything visible .. 4096 = everything covered
    wide_fx x, y;             // middle of the shape on the original picture, DS pixels
} WideWipe;

// ---------------------------------------------------------------- one frame
typedef struct WideFrame {
    uint32_t turn;            // game frames since power-on
    uint32_t flags;           // WIDE_*
    int16_t scene;            // process kind of the scene: 3 level, 4 title, 9 map ...
    int16_t world, level, area;
    int16_t zone;             // view zone inside the area
    int16_t tileset;          // number of the level's tileset
    uint32_t backdrop;        // 0xAABBGGRR
    WideCamera camera;
    WideLayer layer[4];       // main engine BG0..BG3
    // The level around the view, WIDE_MAX_EXTRA pixels more than the DS picture on both sides, row by row.
    int16_t tile_x, tile_y;   // cell of tile[0]
    int16_t tile_cols, tile_rows;
    const WideTile *tile;
    int change_count;         // changes anywhere in the level since the last frame; -1 = too many, read everything again
    WideTileChange change[64];
    int object_count;
    WideObject object[256];
    int sprite_count;         // front to back
    WideSprite sprite[128];
    int band_count;
    WideBand band[192];
    WideWipe wipe;
} WideFrame;
const WideFrame *wide_frame(void);  // NULL before the first frame

// ---------------------------------------------------------------- width and time
enum { WIDE_SIDES_BLACK, WIDE_SIDES_MIRROR };                 // where there is nothing to show
enum { WIDE_HUD_KEEP, WIDE_HUD_EDGES, WIDE_HUD_HIDE };        // counters: middle, moved to the borders, left out

typedef struct WideView {
    int width;      // DS pixels, even, 256..WIDE_MAX_WIDTH
    int scale;      // output pixels per DS pixel, 1..WIDE_MAX_SCALE
    float time;     // 0 = the last frame, 1 = this frame
    int smooth;     // 1: use the fractions of positions (for more than 60 pictures per second). 0: whole DS pixels
    int sides;      // WIDE_SIDES_*
    int hud;        // WIDE_HUD_*
    int stride;     // output pixels from one line to the next, 0 = width * scale
} WideView;

// How many DS pixels the original picture is moved to the right inside the wide one at this moment. Half of the extra
// width, except near the end of a zone: there the wide view stops first. bar_left, bar_right (may be NULL): columns of
// DS pixels at the borders that show nothing, for rooms smaller than the view.
float wide_origin(const WideView *view, int *bar_left, int *bar_right);

// Reference picture, width * scale x 192 * scale pixels, 0xAABBGGRR.
void wide_compose(uint32_t *out, const WideView *view);

// 1 when every time value gives the same picture (nothing moved, or a cut): the host can skip drawing.
int wide_is_still(void);

// ---------------------------------------------------------------- between core/platform and wide.cpp
// The host does not need anything below.

// Width in DS pixels that the game side prepares, 0 = off (then the game runs without any extra work).
extern int wide_wanted;
// 1: the picture of the next step will not be shown, so nothing is prepared for it (steps that only run ahead).
// hw_step(k) prepares what hw_step(k + 1) shows. Without it a shown picture is only 256 wide and has no objects.
extern int wide_skip_pass;
// 0: this step is not shown, it only comes before one that is. Its lists have no pixels and no picture numbers (faster).
extern int wide_shown;
// Tests: wide_check = 1 compares every tile column beside the DS picture with the level (cells, wrong ones, columns that
// had to be filled). wide_clocks: processor clocks for saving, drawing, putting back, and the number of passes.
extern int wide_check, wide_check_cells, wide_check_bad, wide_check_filled;
extern uint64_t wide_clocks[4];

// What the registers do not tell, by the game side (core/platform/sys_wide.cpp). NULL: only the registers are used.
typedef struct WideSide {
    uint32_t flags;           // WIDE_LEVEL, WIDE_WIDEN, WIDE_CUT, WIDE_FROZEN, WIDE_WRAP, WIDE_EXACT
    uint32_t turn;
    int16_t scene, world, level, area, zone, tileset;
    WideCamera camera;        // without prev_*
    wide_fx bg_x[4], bg_y[4]; // exact layer positions, before the game cuts off the fraction
    int32_t follow[4];
    int16_t art[4], art_palette[4];
    // by hardware sprite entry
    uint32_t spr_id[128], spr_object[128];
    uint16_t spr_kind[128], spr_part[128];
    uint8_t spr_screen[128];
    int tile_x, tile_y, tile_cols, tile_rows;
    const WideTile *tile;
    int change_count;
    WideTileChange change[64];
    int object_count;
    WideObject object[256];   // without prev_*
    WideWipe wipe;            // without prev_level
} WideSide;
// Call after line 191 of the frame, where gfx2d_layers is allowed. plain: the finished 256 x 192 picture, or NULL.
void wide_capture(int engine, const WideSide *side, const uint32_t *plain);
void wide_reset(void);  // forgets the last frame: new game

// Save and restore between two hw_step(), for core/platform/state.h. slot: 0..31. After a load the next frame links to
// the loaded one, and wide_frame() is the loaded one. Nothing is copied: a slot holds on to finished frames.
void wide_state_save(int slot);
void wide_state_load(int slot);
void wide_state_drop(int slot);

// Copies only the 256 byte blocks that differ (no write where nothing changed). Returns how many did.
int wide_copy_changed(void *to, const void *from, uint32_t size);

// 3D picture for wide_compose. Default: gfx3d_render_view. Tests put a recorded picture here.
// Draws (256 + 2 * extra) * scale x 192 * scale pixels. blend as in gfx3d.h.
// still_x, still_y: how far things that stand still in the level moved on the screen since the last frame (DS pixels).
// This motion is left out of the blending and shift_x, shift_y (output pixels) is added instead, so standing things lie
// on the same output pixels as the background.
typedef void (*Wide3d)(uint32_t *out, int scale, int extra, float blend, float still_x, float still_y, int shift_x, int shift_y);
extern Wide3d wide_3d;

#ifdef __cplusplus
}
#endif
