// Game side of the wide picture (core/hw/wide.h). Built like the game.
//
// Before the game draws a frame, wide_draw_pass() lets it draw once more: with a wider "is it in view" test, into its own
// polygon list and sprite table, with all level columns filled in that the wide picture shows. Then every byte of the
// game's memory is put back, and the game draws as always. So the game cannot notice the wide picture, whatever its
// drawing code changes on the way.
#include "ov010/slot_player.h"
#include "platform.h"
#include "state.h"
#include "gfx3d.h"
#include "wide.h"
#include "types.h"
#include "coop.h"
#include "main/remembered_game_state.h"
#include "registers.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/bg_scroll_affine_state.h"
#include "background_pointer_getters.h"
#include "geometry_buffer_op_write.h"
#include "geometry_flush_and_node_opcodes.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/course_table.h"
#include "main/display_and_geometry_init.h"
#include "main/main_oam_entries.h"
#include "main/process_lists.h"
#include "ov000/world_object.h"
#include "main/save_blocks.h"
#include "main/screen_transition.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/slot_players.h"
#include "main/sub_oam_entries.h"
#include "main/view_bounds_checks.h"
#include "ov000/course_scene.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_map_view_display_layers.h"

#ifdef __wasm__
static inline unsigned long long profile_clock() { return 0; }  // profiling only
#else
#define profile_clock() __builtin_ia32_rdtsc()
#endif

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void *memcpy(void *dst, const void *src, __SIZE_TYPE__ size);
void *memset(void *dst, int value, __SIZE_TYPE__ size);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
extern u8 hw_main_arena[0x2afe20];
extern int level_tiles_now(int32_t *out, int room);     // sys_tiles.cpp
extern uint32_t hw_screen3d[192][256];  // sys_boot.cpp
// The variables of core/platform and of the sound (build.py puts them between these marks): clock, threads, interrupts,
// static objects. This file is one of them.
extern u8 hw_begin_data_own[], hw_end_data_own[], hw_begin_bss_own[], hw_end_bss_own[];

s32 wide_cull_left, wide_cull_right;  // fx, 0 outside the extra pass
}

enum { LEVEL_SCENE = 3, TITLE_SCENE = 4, MAP_SCENE = 9, COLS = 36, ROWS = 26, MAP_WORDS = 0x1000, AROUND = 2048 };

// ---------------------------------------------------------------- one prepared frame
struct Prepared {
    BOOL valid;
    u32 turn;
    WideSide side;
    u32 oam[0x100];
    s32 patches;
    u32 patch[MAP_WORDS];  // index << 16 | value: entries of the level's map that the DS has not filled
    WideTile tile[COLS * ROWS];
    s32 around;             // level_tiles of this picture
    int32_t aroundTile[AROUND];
};
struct SpriteCount {
    u32 object;
    s32 count;
};
// Everything that one step leaves for the next. The platform's save and restore (state.h) takes it along with the other
// variables of the sys_ files. The pass itself does not put it back.
static struct Kept {
    Prepared frame[4];
    u32 lastShown;           // turn + 1, 0 = none
    s32 room[2], lastCamX;
    BOOL hadLevel;
    u32 levelKey;
    SpriteCount count[256];  // sprites of each object in the last pass
    u16 pages[0x80][0x100];  // the level's tiles as they were
    BOOL pageKnown[0x80];
    u8 pageIndex[0x200];
    u32 oam[0x100];          // the game's own values while a picture is taken apart
    u16 map[MAP_WORDS];
} sKept;

// ---------------------------------------------------------------- the game's memory
struct Area {
    u8 *p;
    u32 size;
};
static Area sArea[2 * 160 + 24];
static s32 sAreas;
static u32 sTotal;
static u8 *sCopy;
static BOOL sTracked;  // the platform knows which pages are written
// Not part of the state: going back to a step before the first pass must not forget them.
extern "C" void wide_state_skip(void) {
    state_skip(sArea, sizeof sArea), state_skip(&sAreas, sizeof sAreas), state_skip(&sTotal, sizeof sTotal), state_skip(&sCopy, sizeof sCopy), state_skip(&sTracked, sizeof sTracked);
}

// Not put back: what the pass prepares, finished pictures, and video memory. If drawing writes to video memory at all, the
// game writes the same again a moment later. The one exception, new columns of the level's map, is taken back by hand.
struct Hole {
    u8 *p;
    u32 size;
};
static const Hole kHoles[] = {{(u8 *) &sKept, sizeof sKept}, {hw_vram, sizeof hw_vram}, {(u8 *) hw_screen, sizeof hw_screen}, {(u8 *) hw_screen3d, sizeof hw_screen3d}};

static void add_area(u8 *begin, u8 *end) {
    if (begin >= end) return;
    for (u32 i = 0; i < sizeof kHoles / sizeof kHoles[0]; i++) {
        u8 *p = kHoles[i].p, *after = p + kHoles[i].size;
        if (after <= begin || p >= end) continue;
        add_area(begin, p);
        add_area(after, end);
        return;
    }
    sArea[sAreas].p = begin;
    sArea[sAreas++].size = end - begin;
    sTotal += end - begin;
}

static void find_areas(void) {
    for (s32 i = 0; i < hw_group_count; i++) {
        add_area(hw_groups[i].data_begin, hw_groups[i].data_end);
        add_area(hw_groups[i].bss_begin, hw_groups[i].bss_end);
    }
    add_area(hw_begin_data_own, hw_end_data_own);
    add_area(hw_begin_bss_own, hw_end_bss_own);
    // The DS memory blocks, in case they lie somewhere else
    u8 *const blocks[] = {hw_main_arena, hw_io, hw_shared, hw_pal, hw_oam};
    const u32 sizes[] = {sizeof hw_main_arena, sizeof hw_io, sizeof hw_shared, sizeof hw_pal, sizeof hw_oam};
    for (s32 k = 0; k < 5; k++) {
        BOOL known = FALSE;
        for (s32 i = 0; i < sAreas; i++) known |= blocks[k] >= sArea[i].p && blocks[k] < sArea[i].p + sArea[i].size;
        if (!known) add_area(blocks[k], blocks[k] + sizes[k]);
    }
    for (s32 i = 1; i < sAreas; i++) {  // by address
        const Area a = sArea[i];
        s32 k = i;
        for (; k > 0 && sArea[k - 1].p > a.p; k--) sArea[k] = sArea[k - 1];
        sArea[k] = a;
    }
    sCopy = (u8 *) malloc(sTotal);
    hw_log("wide: %u KB of game memory in %d pieces", sTotal >> 10, sAreas);
}

static void save_memory(void) {
    sTracked = state_try_begin();
    if (sTracked) return;
    u8 *to = sCopy;
    for (s32 i = 0; i < sAreas; i++) wide_copy_changed(to, sArea[i].p, sArea[i].size), to += sArea[i].size;
}

// Writes only blocks that the pass has changed. The platform protects pages that stay the same (state.h): writing equal
// bytes over them would wake them all.
static void restore_memory(void) {
    if (sTracked) {
        const StateTry *list;
        const s32 count = state_try_pages(&list);
        for (s32 i = 0; i < count; i++) {
            const u32 page = list[i].address;
            s32 lo = 0, hi = sAreas;  // the first area that ends behind the start of the page
            while (lo < hi) {
                const s32 mid = (lo + hi) / 2;
                if ((u32) sArea[mid].p + sArea[mid].size <= page) lo = mid + 1;
                else hi = mid;
            }
            for (; lo < sAreas && (u32) sArea[lo].p < page + 4096; lo++) {
                const u32 a = (u32) sArea[lo].p, from = a > page ? a - page : 0, end = a + sArea[lo].size - page;
                wide_copy_changed((u8 *) page + from, list[i].before + from, (end < 4096 ? end : 4096) - from);
            }
        }
        return;
    }
    const u8 *from = sCopy;
    for (s32 i = 0; i < sAreas; i++) wide_copy_changed(sArea[i].p, from, sArea[i].size), from += sArea[i].size;
}

// ---------------------------------------------------------------- sprites: who draws what
struct EntryOwner {
    u32 object;
    u16 kind, part;
    BOOL level, pool;
};
static EntryOwner sOwner[128];
static BOOL sPass, sOpen;
static u16 sFirst, sSecond;  // pool positions where the running group of level sprites began

static void own_entry(EntryOwner *o, const Process *owner, u16 part, BOOL pool) {
    o->object = owner->mId, o->kind = owner->mKindNumber, o->part = part, o->pool = pool;
}

static void close_group(void) {
    if (!sOpen) return;
    sOpen = FALSE;
    for (u32 i = sFirst; i < gMainFirstNextIndex && i < 128; i++) sOwner[i].level = TRUE;
    for (s32 i = sSecond; i > (s16) gMainSecondNextIndex && i >= 0; i--) sOwner[i].level = TRUE;
}

extern "C" void wide_level_sprites(int begin) {  // hook: sprites placed in the level follow (1), or on the screen (0)
    if (!sPass) return;
    close_group();
    if (!begin) return;
    sOpen = TRUE;
    sFirst = gMainFirstNextIndex, sSecond = gMainSecondNextIndex;
}

static SpriteCount sCountBefore[256];

// The same order as BuildAndUploadOam
static void build_oam(Prepared *f) {
    WideSide *side = &f->side;
    s32 start = 0;
    for (u32 list = 0; list < 8; list++) {
        for (s32 half = 0; half < 2; half++) {
            s32 count = half ? gMainEntryLists[list].mUnk_06 : gMainEntryLists[list].mEntryCount;
            u32 from = half ? gMainEntryLists[list].mUnk_02 : gMainEntryLists[list].mFirstListHead;
            s32 to = half ? start : start + count - 1;
            for (s32 i = 0; i < count; i++) {
                gMainOamRecords[to].mPositionAndFlags = gMainEntryPool[from].mUnk_00;
                gMainOamRecords[to].mTileBits = gMainEntryPool[from].mTileBits;
                const EntryOwner *o = &sOwner[from];
                side->spr_object[to] = o->object;
                side->spr_kind[to] = o->kind;
                side->spr_part[to] = o->part;
                side->spr_screen[to] = !o->level;
                // From a pool of points and coins the numbering says nothing: let the pictures decide
                side->spr_id[to] = o->object == 0 || (o->pool && o->level) ? 0 : o->object << 8 | (o->part & 0xff);
                from = gMainEntryPool[from].mUnk_06;
                to += half ? 1 : -1;
            }
            start += count;
        }
    }
    memcpy(f->oam, gMainOamRecords, 0x400);
    // When an object draws more or fewer sprites than before, its numbering has moved: let the pictures decide.
    for (s32 i = 0; i < start; i++) {
        const u32 object = side->spr_object[i];
        s32 now = 0, before = 0;
        for (s32 k = 0; k < 256 && sKept.count[k].object != 0; k++)
            if (sKept.count[k].object == object) now = sKept.count[k].count;
        for (s32 k = 0; k < 256 && sCountBefore[k].object != 0; k++)
            if (sCountBefore[k].object == object) before = sCountBefore[k].count;
        if (now != before && before != 0) side->spr_id[i] = 0;
    }
}

// ---------------------------------------------------------------- objects
static s32 sNoted;            // objects in the list
static const void *sModel;
static s32 sAnimation, sAnimationFrame;

extern "C" void wide_note_model(const void *model, int animation, int frame) {  // hook, optional: first model of an object
    if (!sPass || sModel != NULL) return;
    sModel = model, sAnimation = animation, sAnimationFrame = frame;
}

static void note_object(WideSide *side, Process *owner, BOOL visible) {
    if (owner->mCategory != 2 || sNoted >= 256) return;  // 2: made with a position in the level
    WorldObject *w = (WorldObject *) owner;
    WideObject *o = &side->object[sNoted];
    memset(o, 0, sizeof *o);
    o->id = owner->mId;
    o->kind = owner->mKindNumber;
    o->order = sNoted++;
    o->param = owner->mCreationParam;
    o->flags = visible ? WIDE_OBJ_VISIBLE : 0;
    o->x = w->mPos.x, o->y = -w->mPos.y, o->z = w->mPos.z;
    o->vx = w->mVelocity.x, o->vy = -w->mVelocity.y;
    o->rot_x = w->mRotation.mAngleX, o->rot_y = w->mRotation.mAngleY, o->rot_z = w->mRotation.mAngleZ;
    o->scale_x = w->mScale.x, o->scale_y = w->mScale.y, o->scale_z = w->mScale.z;
    o->slot = w->mOwnerSlot;
    o->animation = -1;
    if (w->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        ReactiveObject *r = (ReactiveObject *) owner;
        o->flags |= WIDE_OBJ_REACTIVE | (r->mDefeated ? WIDE_OBJ_DEFEATED : 0);
        o->facing = r->mFacing;
        o->behaviour = r->mBehaviorState;
        o->step = r->mCurrentFuncStep;
        o->half_w = r->mViewBoundsSize.mX / 2, o->half_h = r->mViewBoundsSize.mY / 2;
    } else if (owner->mKindNumber == PROCESS_KIND_SLOT_PLAYER) {
        SlotPlayer *p = (SlotPlayer *) owner;
        o->flags |= WIDE_OBJ_PLAYER;
        o->facing = p->mFacing;
        o->power = p->mPower;
        o->step = p->mCurrentFuncStep;
        o->action = *(const void **) &p->mCurrentFunc;
        o->animation = p->mAnimationIndex;
    }
}

static void end_object(WideSide *side, s32 index) {
    if (index >= sNoted || sModel == NULL) return;
    WideObject *o = &side->object[index];
    o->flags |= WIDE_OBJ_MODEL;
    o->model = sModel;
    if (!(o->flags & WIDE_OBJ_PLAYER)) o->animation = sAnimation;
    o->anim_frame = sAnimationFrame;
}

// ---------------------------------------------------------------- tiles
static BOOL has_level(void) { return gCurrentKind == LEVEL_SCENE && gTileMapView != NULL && gTilePages[0] != NULL && GetObjectBySlot(gCurrentSlot) != NULL; }

static s32 level_tile(s32 px, s32 py) {
    if (px < 0 || py < 0 || px >= 0x2000 || py >= 0x1000) return -1;
    const u16 *page = gTilePages[gTileMapView->GetTilePageIndex(px, py)];
    return page == NULL ? -1 : page[((px & 0xf0) >> 4) + (py & 0xf0)];
}

static void read_tile(s32 tx, s32 ty, WideTile *t) {
    const s32 value = level_tile(tx * 16, ty * 16);
    t->tile = 0, t->block = 0, t->flags = 0, t->behaviour = 0;
    if (value < 0) return;
    // The game's own functions note things while they answer: put those back
    TileMapView *view = gTileMapView;
    const u32 cell = ((ty * 16 & 0x100) << 1) + (tx * 16 & 0x100) + (ty * 16 & 0xf0) + (tx & 15);
    const u8 kept = gQuadGridCellValues[cell];
    const s32 flagX = gSFlagPosX, flagY = gSFlagPosY, tileFlags = view->mTileFlags;
    t->tile = value;
    const u16 shown = view->StoreQuadGridValueAndGetTile(value, tx * 16, ty * 16);
    t->block = gQuadGridCellValues[cell];
    if (t->block >= 0x5a && t->block <= 0x61) t->block = (t->block >= 0x5e ? 0x5e : 0x5a) + (u8) view->mTileCycleIndex;
    view->RefreshTileFlags(value);
    t->behaviour = view->mTileFlags;
    t->flags = (shown != gTileValueTable[0] ? WIDE_TILE_BG : 0) | (t->block ? WIDE_TILE_BLOCK : 0);
    gQuadGridCellValues[cell] = kept;
    gSFlagPosX = flagX, gSFlagPosY = flagY, view->mTileFlags = tileFlags;
}

extern "C" int wide_tiles(int tx, int ty, int cols, int rows, WideTile *out) {
    if (!has_level()) return 0;
    for (s32 y = 0; y < rows; y++)
        for (s32 x = 0; x < cols; x++) read_tile(tx + x, ty + y, out++);
    return 1;
}

static void find_changes(WideSide *side, BOOL again) {
    const TileMapView *view = gTileMapView;
    side->change_count = 0;
    if (again || memcmp(sKept.pageIndex, view->mTilePageIndices, 0x200) != 0) {
        memcpy(sKept.pageIndex, view->mTilePageIndices, 0x200);
        memset(sKept.pageKnown, 0, sizeof sKept.pageKnown);
        side->change_count = -1;
    }
    for (s32 p = 0; p < 0x80; p++) {
        if (gTilePages[p] == NULL) {
            sKept.pageKnown[p] = FALSE;
            continue;
        }
        if (sKept.pageKnown[p] && memcmp(sKept.pages[p], gTilePages[p], 0x200) == 0) continue;
        if (sKept.pageKnown[p] && side->change_count >= 0)
            for (s32 k = 0; k < 0x200 && side->change_count >= 0; k++) {
                if (sKept.pageIndex[k] != p) continue;
                for (s32 i = 0; i < 0x100; i++) {
                    if (sKept.pages[p][i] == gTilePages[p][i]) continue;
                    if (side->change_count >= 64) {
                        side->change_count = -1;
                        break;
                    }
                    WideTileChange *c = &side->change[side->change_count++];
                    c->tx = (k & 31) * 16 + (i & 15), c->ty = (k >> 5) * 16 + (i >> 4);
                    c->from = sKept.pages[p][i], c->to = gTilePages[p][i];
                }
            }
        memcpy(sKept.pages[p], gTilePages[p], 0x200);
        sKept.pageKnown[p] = TRUE;
    }
}

// ---------------------------------------------------------------- camera
static s32 imin(s32 a, s32 b) { return a < b ? a : b; }
static s32 imax(s32 a, s32 b) { return a > b ? a : b; }

// Moves toward the target like the game moves its own camera limits: 4 pixels per frame plus the camera's speed.
static s32 ease(s32 value, s32 target, s32 step) {
    return value < target ? imin(value + step, target) : imax(value - step, target);
}

static void read_camera(WideSide *side) {
    const s32 slot = gCurrentSlot;
    WideCamera *c = &side->camera;
    TileMapView *view = gTileMapView;
    const s32 zoom = gZoom[slot];
    c->zoom = zoom;
    // The level layer's own position has the fraction; the view position is the same number with whole pixels.
    c->x = zoom == 0x1000 ? gBgScrollBaseX[2] + gBgScrollExtraX[2] : gViewLeft[slot];
    c->y = zoom == 0x1000 ? gBgScrollBaseY[2] + gBgScrollExtraY[2] : gViewTop[slot];
    c->left = gSlotRectLeftRightFixed[slot][0], c->right = gSlotRectLeftRightFixed[slot][1];
    c->top = -gSlotRectTopBottomNegatedFixed[slot][0], c->bottom = -gSlotRectTopBottomNegatedFixed[slot][1];
    c->shake_x = gSlotShakeOffsetsX[slot] >> 12, c->shake_y = gSlotShakeOffsetsY[slot] >> 12;

    const u32 key = gCurrentFlatItemIndex << 16 | view->mRegionIndex[slot] | (gRegionPartNumber[slot] << 8);
    BOOL fresh = !sKept.hadLevel || key != sKept.levelKey || gRegionMovePending[slot] != 0 || gMirrorTransitionState >= 4;
    if (fresh) side->flags |= WIDE_CUT;
    sKept.hadLevel = TRUE, sKept.levelKey = key;

    s32 room[2];
    if (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) {
        side->flags |= WIDE_WRAP;
        // A ring: nothing ends, but it must not show the same place twice
        const s32 width = view->mWrapMask + 1;
        room[0] = room[1] = imax(0, imin(128, (width - 256) / 2)) << 12;
    } else {
        // Zone borders, and camera stops where the game has set one
        c->left = imax(c->left, imin(gSlotLeftBounds[slot], gViewLeft[slot]));
        c->right = imin(c->right, imax(gSlotRightBounds[slot], gViewLeft[slot] + gViewWidth[slot]));
        const s32 inverse = 0x1000000 / zoom;
        room[0] = imax(0, MUL_FIXED12_ROUNDED(c->x - c->left, inverse)), room[1] = imax(0, MUL_FIXED12_ROUNDED(c->right - c->x - gViewWidth[slot], inverse));
    }
    // The level's map is a ring of 512 pixels: when the camera goes back (up to 1.5 times) the wide view has to stop there
    const s32 most = imax(0, 496 * 0x1000 / zoom - 256) << 12;
    if (room[0] + room[1] > most) {
        s32 l = most / 2;
        if (l < most - room[1]) l = most - room[1];
        if (l > room[0]) l = room[0];
        room[0] = l, room[1] = most - l;
    }
    s32 speed = c->x - sKept.lastCamX;
    sKept.lastCamX = c->x;
    speed = 0x4000 + imin(0x10000, speed < 0 ? -speed : speed);
    for (s32 i = 0; i < 2; i++) sKept.room[i] = fresh ? imin(room[i], 256 << 12) : ease(sKept.room[i], imin(room[i], 256 << 12), speed);
    c->free_left = sKept.room[0], c->free_right = sKept.room[1];
    c->room_left = sKept.room[0] >> 12, c->room_right = sKept.room[1] >> 12;
}

// The part of the level that the wide picture shows, DS pixels beside the original one
static void visible_extra(const WideCamera *c, s32 *left, s32 *right) {
    const s32 total = imax(0, wide_wanted - 256), l = c->room_left, r = c->room_right;  // the same rule as in wide_origin
    if (l + r <= total) {
        *left = l, *right = r;
        return;
    }
    s32 origin = total / 2;
    if (origin < total - r) origin = total - r;
    if (origin > l) origin = l;
    *left = origin, *right = total - origin;
}

// Fills the columns of the level's map that the wide picture shows and the DS has not filled (it keeps about 112 pixels
// on both sides, but only 16 on one side while the player looks ahead with L or R).
static void fill_columns(s32 left, s32 right) {
    TileMapView *view = gTileMapView;
    const s32 slot = gCurrentSlot;
    if (gMirrorTransitionState != 0 || view->mBg2Screens[slot].mScreenIndex == BG2_SCREEN_INDEX_MIRRORED) return;
    const BOOL ring = (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) != 0;
    const s32 first = ((gViewLeft[slot] >> 12) - left - 24) & ~15, last = (gViewLeft[slot] >> 12) + (gViewWidth[slot] >> 12) + right + 24;
    s32 filledLeft = (s16) view->mFilledLeft + 16, filledRight = (s16) view->mFilledRight;
    s32 partMax = 0;
    if (gRegionPartNumber[slot] != 0)
        partMax = (view->mRegionRecords[view->mRegionIndex[slot]].mParts[(u8) (gRegionPartNumber[slot] - 1)].mBounds.mHorizontalMax >> 12) & 0xfff0;
    for (s32 x = first; x < last; x += 16) {
        if (x >= filledLeft && x < filledRight) continue;
        if (last - first > 512) continue;  // farther out than the map is wide: cannot be shown
        s32 from = 0, to = x;
        if (ring) to &= view->mWrapMask;
        else if (view->mRightFillSourceColumn != 0 && x > partMax) from = view->mRightFillSourceColumn + (x - partMax);
        else if (view->mLeftFillSourceColumn != 0 && x < partMax) from = view->mLeftFillSourceColumn - (partMax - x);
        if (to < 0 || to >= 0x2000) continue;
        view->CopyColumnToBg2Screen(to, view->mFilledTop, from);
        wide_check_filled++;
    }
}

// Compares the level's map with the level's tiles for everything beside the DS picture.
static void check_columns(s32 left, s32 right) {
    const s32 slot = gCurrentSlot, x0 = gViewLeft[slot] >> 12, y0 = gViewTop[slot] >> 12;
    TileMapView *view = gTileMapView;
    if (gRegionPartNumber[slot] != 0 || gMirrorTransitionState != 0) return;
    const u16 *map = (const u16 *) G2_GetBG2ScrPtr();
    for (s32 y = (y0 + 15) & ~15; y + 16 <= y0 + (gViewHeight[slot] >> 12); y += 16)
        for (s32 x = (x0 - left + 15) & ~15; x + 16 <= x0 + (gViewWidth[slot] >> 12) + right; x += 16) {
            if (x > x0 - 16 && x < x0 + 256) continue;
            const s32 value = level_tile(x, y);
            if (value < 0) continue;
            const s32 fx = gSFlagPosX, fy = gSFlagPosY;
            const u16 shown = view->StoreQuadGridValueAndGetTile(value, x, y);
            gSFlagPosX = fx, gSFlagPosY = fy;
            const u16 want = gBg2ScreenEntryTable[shown << 2], got = map[((y & 0x1f8) << 3) + ((x & 0x1f8) >> 3)];
            wide_check_cells++;
            if (want != got && wide_check_bad++ < 12) hw_log("turn %d: cell %d,%d tile %x: map has %x, should be %x", gElapsedFrames, x / 16, y / 16, value, got, want);
        }
}

// ---------------------------------------------------------------- the extra pass
// Two things are drawn as strips from the view's left border: the 3D squares of the level (coins, blocks that turn), at
// most 28 columns at once, and water, lava and poison, 448 pixels long. They get another left border for the time they draw.
static void draw_wider(Process *owner, ProcessS32NoArgFn draw, s32 left, s32 right) {
    const s32 slot = gCurrentSlot, viewLeft = gViewLeft[slot], viewWidth = gViewWidth[slot], zoom = gZoom[slot];
    const u16 kind = owner->mKindNumber;
    if (left + right == 0) {
        (owner->*draw)();
    } else if (kind == PROCESS_KIND_TILE_MAP_VIEW_PROCESS) {
        s32 at = viewLeft - left * zoom;
        const s32 end = viewLeft + viewWidth + right * zoom;
        while (at < end) {
            const s32 stop = imin(end, (at & ~0xffff) + (26 << 16));
            gViewLeft[slot] = at, gViewWidth[slot] = stop - at;
            (owner->*draw)();
            at = stop;
        }
    } else if (kind >= PROCESS_KIND_WATER_SURFACE && kind <= PROCESS_KIND_POISON_SURFACE) {
        gViewLeft[slot] = viewLeft - left * zoom;
        (owner->*draw)();
    } else {
        (owner->*draw)();
    }
    gViewLeft[slot] = viewLeft, gViewWidth[slot] = viewWidth;
}

static void set_scene(WideSide *side) {
    side->turn = gElapsedFrames;
    side->scene = gCurrentKind;
    side->world = gCurrentGroup;             // the three numbers of the level's file, for example 0, 2, 1 = A02_2
    side->level = gCurrentSubgroup + 1;
    side->area = gCurrentKind == 3 ? gCurrentFlatItemIndex - (s32) ComputeFlatItemIndex(gCurrentGroup, gCurrentSubgroup, 0) : 0;
    side->zone = -1;
    side->tileset = -1;
    for (s32 n = 0; n < 4; n++) side->follow[n] = 0x1000, side->art[n] = side->art_palette[n] = -1;
}

static void set_wipe(WideSide *side) {
    if (gScreenTransition == NULL) return;
    const ScreenTransition *t = gScreenTransition;
    const u8 flags = t->mLevelFlags[0];
    WideWipe *w = &side->wipe;
    w->active = (flags & SCREEN_TRANSITION_FLAGS_BUSY_OR_ENDED) != 0;
    w->closing = (flags & (SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY | SCREEN_TRANSITION_FLAG_FADE_OUT_ENDED)) != 0;
    w->mode = t->mMode;
    w->shape = t->mShapeIndex[0];
    w->character = GetSlotCharacter(0);
    w->level = t->mLevel[0];
    w->x = 128 << 12, w->y = 96 << 12;
    if (gCurrentKind == LEVEL_SCENE && t->mPlacementKind != TRANSITION_PLACEMENT_CAMERA_CENTERED && GetObjectBySlot(0) != NULL) {
        w->x = GetObjectBySlot(0)->mPos.x - gViewLeft[0];
        w->y = -GetObjectBySlot(0)->mPos.y - gViewTop[0];
    }
}

// The console creates an enemy when its place comes within 48 pixels of the picture. Near the ends of a zone the wide picture
// shows more than that on one side, so an enemy would appear in plain sight. The pass creates such enemies itself, lets them
// live for one step and draws them where they will stand. Then they are taken back like everything else in the pass, and the
// game creates the real ones when it always does.
#define EARLY 12
#define EARLY_ID 0x40000000

static void create_early(s32 left, s32 right) {
    const s32 slot = gCurrentSlot;
    if (gIsEntryObjectsSkipped != 0 || (gCourseSetupFlags & 3) != 0 || coop_mode != 0 || GetSlotCount() != 1 || (gExecuteBlockedMask & 4) != 0) return;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) || gZoom[slot] != 0x1000 || gZoom[slot] != gPrevZoom[slot]) return;
    const s32 viewX = gViewLeft[slot] >> 12, viewY = gViewTop[slot] >> 12, width = gViewWidth[slot] >> 12, height = gViewHeight[slot] >> 12;
    const s32 scanLeft = (viewX - 32) >> 4, scanRight = (width + 48 + viewX) >> 4;  // as in CreateEntryObjectsForSlotView
    const s32 top = (viewY - 16) >> 4, bottom = (height + 32 + viewY) >> 4;
    const s32 seenLeft = (viewX - left - 8) >> 4, seenRight = (viewX + width + right + 8) >> 4;
    if (seenLeft >= scanLeft && seenRight <= scanRight) return;
    const u8 rect = GetObjectBySlot(slot)->mContainingRectId;
    const u32 count = gRectEntryCount[rect];
    if (count == 0) return;
    const s32 first = gRectFirstEntryIndex[rect];
    const s32 camera[4] = {gViewLeft[slot], gViewTop[slot], gViewWidth[slot], gViewHeight[slot]};
    const s32 loop = gLoopProcNumber;
    ObjectLink *current = gCurrentObject;
    ObjectEntry *entry = gRectFirstEntry[rect];
    s32 early = 0;
    for (u32 i = 0; i < count && early < EARLY; i++, entry++) {
        u8 *flags = gEntryFlagTable + first + i;
        if ((*flags & 1) != 0 || entry->mKindIndex < OBJECT_KIND_INDEX_FIRST_WITH_ROW_DATA) continue;
        ObjectKindRow *row = &gKindIndexRows[entry->mKindIndex];
        const s32 x0 = entry->mTileX + row->mRectOffsetX, y0 = entry->mTileY + row->mRectOffsetY;
        const s32 x1 = x0 + row->mEndBoundsSizeX, y1 = y0 + row->mEndBoundsSizeY;
        if (bottom < y0 || top > y1) continue;
        if (!(x0 > scanRight && x0 <= seenRight) && !(x1 < scanLeft && x1 >= seenLeft)) continue;
        gLoopProcNumber = 5;  // outside the game's step for all objects: it goes into the lists at once
        Process *made = CreateObjectFromEntry(entry, row, flags, gEntryTimerTable + first + i, rect, slot);
        if (made == NULL || made->mLifecycleState != PROCESS_LIFECYCLE_STATE_IN_EXECUTE_LIST) continue;
        if (made->mCategory != 2 || ((WorldObject *) made)->mGroup != WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
            gDrawList.Remove(&made->mLinks.mSecondPriorityLink);
            continue;
        }
        early++;
        gLoopProcNumber = 3;
        made->mId = EARLY_ID + first + i;
        ProcessS32NoArgFn step = gExecuteList.mHandlerFunc;
        gCurrentObject = &made->mLinks.mFirstPriorityLink;
        (made->*step)();
        gViewLeft[slot] = camera[0], gViewTop[slot] = camera[1], gViewWidth[slot] = camera[2], gViewHeight[slot] = camera[3];
        if (made->mEndRequested != 0 && made->mLifecycleState == PROCESS_LIFECYCLE_STATE_IN_EXECUTE_LIST) gDrawList.Remove(&made->mLinks.mSecondPriorityLink);
    }
    gLoopProcNumber = loop;
    gCurrentObject = current;
}

extern "C" void wide_draw_pass(void) {  // hook: right before the game draws
    if (wide_wanted < 256 || wide_skip_pass) return;
    if (sAreas == 0) find_areas();
    const u64 t0 = profile_clock();
    Prepared *f = &sKept.frame[gElapsedFrames & 3];
    WideSide *side = &f->side;
    f->valid = FALSE;
    f->turn = gElapsedFrames;
    f->patches = 0;
    f->around = level_tiles_now(f->aroundTile, AROUND);
    memset(side, 0, sizeof *side);
    save_memory();
    const u64 t1 = profile_clock();
    gfx3d_twin_begin();
    sPass = TRUE, sOpen = FALSE;
    memset(sOwner, 0, sizeof sOwner);
    set_scene(side);
    set_wipe(side);
    if (gExecuteBlockedMask & 4) side->flags |= WIDE_FROZEN;

    static u16 mapBefore[MAP_WORDS];
    u16 *map = NULL;
    const BOOL level = has_level();
    s32 left = 0, right = 0;
    if (level) {
        side->flags |= WIDE_LEVEL | WIDE_WIDEN | WIDE_EXACT;
        TileMapView *view = gTileMapView;
        const s32 slot = gCurrentSlot;
        read_camera(side);
        side->zone = view->mRegionIndex[slot];
        side->tileset = gFileAndHandlerTableIndex;
        for (s32 n = 1; n < 4; n++) side->bg_x[n] = gBgScrollBaseX[n] + gBgScrollExtraX[n], side->bg_y[n] = gBgScrollBaseY[n] + gBgScrollExtraY[n];
        const BgLayer *behind[2] = {&view->mBg1Layers[slot], &view->mBg3Layers[slot]};
        for (s32 i = 0; i < 2; i++) {
            side->follow[1 + i * 2] = behind[i]->mHorizontalMode == BG_LAYER_MODE_NONE ? 0 : gParallaxFactors[behind[i]->mHorizontalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
            side->art[1 + i * 2] = behind[i]->mScreenIndex;
        }
        visible_extra(&side->camera, &left, &right);
        const s32 zoom = gZoom[slot];
        find_changes(side, (side->flags & WIDE_CUT) != 0);
        map = (u16 *) G2_GetBG2ScrPtr();
        memcpy(mapBefore, map, sizeof mapBefore);
        fill_columns((left * zoom) >> 12, (right * zoom) >> 12);
        if (wide_check) check_columns((left * zoom) >> 12, (right * zoom) >> 12);
        for (s32 i = 0; i < MAP_WORDS; i++)
            if (map[i] != mapBefore[i]) f->patch[f->patches++] = i << 16 | map[i];
        wide_cull_left = (left + 8) * zoom, wide_cull_right = (right + 8) * zoom;
        // Tiles around the view
        side->tile_x = ((gViewLeft[slot] >> 12) - 128) >> 4, side->tile_y = (gViewTop[slot] >> 12) >> 4;
        side->tile_cols = imin(COLS, ((gViewWidth[slot] >> 12) + 256) / 16 + 2), side->tile_rows = imin(ROWS, (gViewHeight[slot] >> 12) / 16 + 2);
        wide_tiles(side->tile_x, side->tile_y, side->tile_cols, side->tile_rows, f->tile);
        for (s32 i = 0; i < side->change_count; i++) {
            const s32 x = side->change[i].tx - side->tile_x, y = side->change[i].ty - side->tile_y;
            if (x >= 0 && y >= 0 && x < side->tile_cols && y < side->tile_rows) f->tile[y * side->tile_cols + x].flags |= WIDE_TILE_CHANGED;
        }
        side->tile = f->tile;
    } else {
        sKept.hadLevel = FALSE;
        if (gCurrentKind == TITLE_SCENE || gCurrentKind == MAP_SCENE) side->flags |= WIDE_WIDEN, side->camera.room_left = side->camera.room_right = 128;
    }

    sNoted = 0;
    memcpy(sCountBefore, sKept.count, sizeof sKept.count);
    memset(sKept.count, 0, sizeof sKept.count);
    s32 counts = 0;
    ProcessS32NoArgFn draw = gDrawList.mHandlerFunc;
    if (level && left + right != 0) create_early(left, right);
    for (ObjectLink *link = gDrawList.mUnk_00; link != NULL;) {
        ObjectLink *next = link->mNextLink;
        Process *owner = link->mOwner;
        gCurrentObject = link;
        const u16 first = gMainFirstNextIndex, second = gMainSecondNextIndex;
        const s32 index = sNoted;
        sModel = NULL, sAnimation = -1, sAnimationFrame = 0;
        note_object(side, owner, owner->TryPassDrawGate() != 0);
        draw_wider(owner, draw, left, right);
        wide_level_sprites(0);
        end_object(side, index);
        u16 part = 0;
        // An object without a place of its own draws things from a pool
        const BOOL pool = index >= sNoted || (side->object[index].x == 0 && side->object[index].y == 0);
        for (s32 i = first; i < gMainFirstNextIndex && i < 128; i++) own_entry(&sOwner[i], owner, part++, pool);
        for (s32 i = second; i > (s16) gMainSecondNextIndex && i >= 0; i--) own_entry(&sOwner[i], owner, part++, pool);
        if (part != 0 && counts < 255) sKept.count[counts].object = owner->mId, sKept.count[counts++].count = part;
        link = next;
    }
    side->object_count = sNoted;
    NNS_G3dGeFlushBuffer();
    build_oam(f);

    wide_cull_left = wide_cull_right = 0;
    sPass = FALSE;
    gfx3d_twin_end();
    if (map != NULL)
        for (s32 i = 0; i < f->patches; i++) map[f->patch[i] >> 16] = mapBefore[f->patch[i] >> 16];
    const u64 t2 = profile_clock();
    restore_memory();
    wide_clocks[0] += t1 - t0, wide_clocks[1] += t2 - t1, wide_clocks[2] += profile_clock() - t2, wide_clocks[3]++;
    f->valid = TRUE;
}

// After the 192 lines of a picture. It shows the turn before the last one: the game has already worked on the next.
extern "C" int wide_level_tiles(int32_t *out, int room) {
    if (wide_wanted < 256 || sKept.lastShown == 0) return -1;
    const Prepared *f = &sKept.frame[(sKept.lastShown - 1) & 3];
    if (!f->valid || f->turn != sKept.lastShown - 1) return -1;
    if (f->around > room) return 0;
    memcpy(out, f->aroundTile, f->around * sizeof *out);
    return f->around;
}

extern "C" void wide_frame_done(int pictures) {
    if (wide_wanted < 256) {
        if (sKept.lastShown != 0) wide_reset();
        sKept.lastShown = 0;
        return;
    }
    const u32 turn = gElapsedFrames - 2;
    Prepared *f = &sKept.frame[turn & 3];
    const uint32_t *plain = pictures ? &hw_screen[0][0][0] : NULL;
    if (!f->valid || f->turn != turn) {
        if (!wide_skip_pass) wide_capture(0, NULL, plain), sKept.lastShown = 0;
        return;
    }
    u32 cut = turn == sKept.lastShown || turn + 1 == sKept.lastShown ? 0 : WIDE_CUT;
    f->side.flags |= cut;
    sKept.lastShown = turn + 1;
    u16 *map = (u16 *) G2_GetBG2ScrPtr();
    memcpy(sKept.oam, hw_oam, sizeof sKept.oam);
    memcpy(hw_oam, f->oam, sizeof sKept.oam);
    for (s32 i = 0; i < f->patches; i++) sKept.map[i] = map[f->patch[i] >> 16], map[f->patch[i] >> 16] = f->patch[i];
    wide_capture(0, &f->side, plain);
    for (s32 i = 0; i < f->patches; i++) map[f->patch[i] >> 16] = sKept.map[i];
    memcpy(hw_oam, sKept.oam, sizeof sKept.oam);
}

// For tests: writes all of the game's memory to a buffer. Returns its size.
extern "C" uint32_t wide_memory_dump(uint8_t *out) {
    if (sAreas == 0) find_areas();
    if (out == NULL) return sTotal + sizeof hw_vram;
    for (s32 i = 0; i < sAreas; i++) memcpy(out, sArea[i].p, sArea[i].size), out += sArea[i].size;
    memcpy(out, hw_vram, sizeof hw_vram);
    return sTotal + sizeof hw_vram;
}
extern "C" uint32_t wide_memory_address(uint32_t offset) {
    if (sAreas == 0) find_areas();
    for (s32 i = 0; i < sAreas; i++) {
        if (offset < sArea[i].size) return (uint32_t) sArea[i].p + offset;
        offset -= sArea[i].size;
    }
    return (uint32_t) hw_vram + offset;
}
