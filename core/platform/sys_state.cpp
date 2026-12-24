// Reads the game's own variables for the host (docs/CORE_INTERFACE.md) and for the test program's trace.
#include "deluxe.h"
#include "ov010/slot_player.h"
#include "platform.h"
#include "types.h"
#include "ov127/common.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/object_lists.h"
#include "heap_block_free_and_resize.h"
#include "autoload_2/process_create_delete.h"
#include "main/process_lists.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "autoload_3/root_list_and_random_state.h"
#include "main/display_and_geometry_init.h"
#include "main/random_init_from_ticks.h"
#include "main/save_blocks.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/slot_players.h"
#include "main/wireless_connection_stages.h"
#include "ov000/camera_process.h"
#include "ov000/course_scene.h"
#include "ov000/tile_contact_find.h"
#include "ov000/sub_screen_panel.h"
#include "ov000/sub_screen.h"
#include "ov000/tile_map_view_display_layers.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/common.h"
#include "main/remembered_game_state.h"
#include "main/line_rider.h"
#include "ov011/slot_player_state.h"
#include "autoload_2/process_kinds.h"
#include "ov010/content_object.h"

extern "C" int snprintf(char *out, __SIZE_TYPE__ size, const char *format, ...);

static SlotPlayer *player_of(u32 slot) {
    if (gCurrentKind != 3) return NULL;
    return GetObjectBySlot(slot);
}

extern "C" {

int hw_level_override[5] = {-1, 0, 0, -1, -1};

int state_scene(void) { return gCurrentKind; }
int state_turn(void) { return gElapsedFrames; }
void state_set_turn(int turn) { gElapsedFrames = turn; }

void state_set_level_random(uint32_t shared, uint32_t particle) {
    gByteExchangeRandomState.mStateWord = shared;
    gParticleRandomState = particle;
}

// For tests: goes to another scene like the game does.
void state_request_scene(int kind, uint32_t param) { RequestObjectAndFadeOut(kind, param); }

// All five states, in the order of the columns below. For tests of scenes whose numbers come from the clock.
const s32 *hw_test_seq;
void state_set_randoms(const uint32_t *v) {
    gCountedRandomState.mStateWord = v[0];
    gCountedRandomAdvanceCount = v[1];
    gByteExchangeRandomState.mStateWord = v[2];
    gTickSeededRandomState.mStateWord = v[3];
    gParticleRandomState = v[4];
}

// Same columns as the reference traces of the original game, without the vertical blank count.
const StateColumn state_columns[] = {
    {"elapsed_frames", STATE_DEC, 0}, {"scene_kind", STATE_DEC, 0},     {"course_frames", STATE_DEC, 0},
    {"random", STATE_HEX8, 0},        {"random_count", STATE_DEC, 0},   {"random_shared", STATE_HEX8, 0},
    {"random_tick", STATE_HEX8, 0},   {"random_particle", STATE_HEX8, 0}, {"score", STATE_DEC, 0},
    {"coins", STATE_DEC, 0},          {"lives", STATE_DEC, 0},          {"time", STATE_DEC, 0},
    {"zoom", STATE_HEX, 0},           {"view_left", STATE_DEC, 0},      {"view_top", STATE_DEC, 0},
    {"view_width", STATE_DEC, 0},     {"view_height", STATE_DEC, 0},    {"area", STATE_DEC, 0},
    {"x", STATE_DEC, 1},              {"y", STATE_DEC, 1},              {"z", STATE_DEC, 1},
    {"vx", STATE_DEC, 1},             {"vy", STATE_DEC, 1},             {"move_speed", STATE_DEC, 1},
    {"target_speed", STATE_DEC, 1},   {"vert_accel", STATE_DEC, 1},     {"extra_vx", STATE_DEC, 1},
    {"extra_vy", STATE_DEC, 1},       {"rot_y", STATE_DEC, 1},          {"state_func", STATE_FUNC, 1},
    {"state_step", STATE_DEC, 1},     {"action_func", STATE_FUNC, 1},   {"action_step", STATE_DEC, 1},
    {"animation", STATE_DEC, 1},      {"motion_flags", STATE_HEX8, 1},  {"action_flags", STATE_HEX8, 1},
    {"status_flags", STATE_HEX8, 1},  {"extra_flags", STATE_HEX8, 1},   {"contact_flags", STATE_HEX8, 1},
    {"surface_flags", STATE_HEX8, 1}, {"power", STATE_DEC, 1},          {"facing", STATE_DEC, 1},
    {"jump_stage", STATE_DEC, 1},     {"jump_kind", STATE_DEC, 1},      {"invulnerable", STATE_DEC, 1},
};
const int state_column_count = sizeof state_columns / sizeof state_columns[0];

int state_read(int *v) {
    *v++ = gElapsedFrames;
    *v++ = gCurrentKind;
    *v++ = gCourseFrames;
    *v++ = gCountedRandomState.mStateWord;
    *v++ = gCountedRandomAdvanceCount;
    *v++ = gByteExchangeRandomState.mStateWord;
    *v++ = gTickSeededRandomState.mStateWord;
    *v++ = gParticleRandomState;
    *v++ = GetScore(0);
    *v++ = GetCoinCount(0);
    *v++ = GetSlotLivesRemaining(0);
    *v++ = gTimeRemaining;
    *v++ = gCameraZoom;
    *v++ = gViewLeft[0];
    *v++ = gViewTop[0];
    *v++ = gViewWidth[0];
    *v++ = gViewHeight[0];
    *v++ = gCurrentSubgroup;
    SlotPlayer *p = player_of(0);
    if (p == NULL) return 0;
    *v++ = p->mPos.x;
    *v++ = p->mPos.y;
    *v++ = p->mPos.z;
    *v++ = p->mVelocity.x;
    *v++ = p->mVelocity.y;
    *v++ = p->mMoveSpeed;
    *v++ = p->mTargetSpeed;
    *v++ = p->mVerticalAcceleration;
    *v++ = p->mExtraVelocity.x;
    *v++ = p->mExtraVelocity.y;
    *v++ = p->mRotation.mAngleY;
    *v++ = *(s32 *) &p->mCurrentFunc;
    *v++ = p->mCurrentFuncStep;
    *v++ = *(s32 *) &p->mActionFunc;
    *v++ = p->mActionFuncStep;
    *v++ = p->mAnimationIndex;
    *v++ = p->mMotionFlags;
    *v++ = p->mActionFlags;
    *v++ = p->mStatusFlags;
    *v++ = p->mExtraFlags;
    *v++ = p->mContactFlags;
    *v++ = p->mSurfaceFlags;
    *v++ = p->mPower;
    *v++ = p->mFacing;
    *v++ = p->mJumpStage;
    *v++ = p->mJumpKind;
    *v++ = p->mInvulnerableTimer;
    return 1;
}

}  // extern "C"

extern "C" u8 hw_main_arena[0x2afe20];

static const char *scene_name(void) {
    switch (gCurrentKind) {
        case 3: return "level";
        case 4: return "title";
        case 7:
        case 8:
        case 9: return "map";
        case 12: return "ending";
    }
    return gCurrentKind >= 0x140 && gCurrentKind < 0x160 ? "minigame" : "other";
}

static s32 abs_of(s32 v) { return v < 0 ? -v : v; }

// What the original's lower screen shows, see docs/ONE_SCREEN.md.
static const char *sub_name(void) {
    BOOL menu = gSelectionScreenState >= 1 && gSelectionScreenState <= 10;
    switch (gCurrentKind) {
        case 3: return menu ? "menu" : "panel";
        case 4: return "menu";
        case 7:
        case 8:
        case 9: return menu ? "menu" : "map";
        case 12: return "touch";
    }
    return gCurrentKind >= 0x140 && gCurrentKind < 0x160 ? "touch" : "none";
}

// The player whose view this is. Two in the campaign share one view, and the display knows whose PC it is.
static u32 own_slot(void) { return gLinkSessionKind != 0 ? gCurrentSlot & 1 : 0; }

// A touch would use the stored item now. IsBoxActive uses nothing of its object, so any address will do.
static BOOL box_ready(u32 slot) {
    SlotPlayer *p = player_of(slot);
    return p != NULL && ((SubScreenPanel *) hw_main_arena)->IsBoxActive(slot) != 0 && p->SlotPlayerState::AreActionsOpenForKind() != 0;
}  // the exact function: between two areas the object of a player can be gone already, and with it the way to a virtual one

extern "C" u16 hw_star_size[3];
u16 hw_star_size[3] = {0x1000, 0x1000, 0x1000};  // 4096 = at rest, 0 = the coin is not there yet

// Values for that screen. The conditions are those of the game's own drawing (ov000/sub_screen_panel.cpp).
static s32 write_panel(char *out, u32 size) {
    BOOL level = gCurrentKind == 3;
    u32 coins = 0;
    for (u32 i = 0; i < 3; i++)
        if ((gPendingCourseLowBits & 1 << i) != 0 || GetCurrentCourseLowBit(i) != 0) coins |= 1 << i;
#define YES(x) ((x) ? "true" : "false")
    s32 n = snprintf(out, size,
                     "\"sub\":\"%s\",\"node\":%d,\"bonus\":%s,\"star_coins\":[%s,%s,%s],\"star_total\":%d,\"worlds\":[",
                     sub_name(), gNodeKind, YES((gSceneStateFlags & 0x20) != 0), YES(coins & 1), YES(coins & 2),
                     YES(coins & 4), ComputeTotalsDifference());
    for (u32 i = 0; i < 8; i++)
        n += snprintf(out + n, size - n, "%s%s", i != 0 ? "," : "",
                      YES((gSaveCache.mWorldFlags.mWords[i] & WORLD_FLAG_MAP_ENTERED) != 0));
    s32 progress = level && gSlotProgress[0] >= 0 ? gSlotProgress[0] * 10000 / 4096 : -10000;
    s32 flag = IsRememberedCourseCurrent() ? (s32) gRememberedProgress * 10000 / 4096 : -10000;
    BOOL ready = box_ready(own_slot());
    n += snprintf(out + n, size - n,
                  "],\"progress\":%s%d.%04d,\"checkpoint\":%s%d.%04d,\"reserve_ready\":%s,\"wallpaper\":%u,"
                  "\"challenge\":%s,\"paused\":%s,",
                  progress < 0 ? "-" : "", abs_of(progress) / 10000, abs_of(progress) % 10000, flag < 0 ? "-" : "",
                  abs_of(flag) / 10000, abs_of(flag) % 10000, YES(ready), gSaveCache.mUnk_38, YES(gStuckWatchMode != 0),
                  YES(level && gMenuOpen != 0));
    // How the game draws the Star Coins and the stored item at this moment: size (4096 = 1), turn (65536 = a full one), DS pixels
    if (level) {
        const s32 own = own_slot();
        n += snprintf(out + n, size - n, "\"panel\":[%u,%u,%u,%d,%u,%d],", hw_star_size[0], hw_star_size[1], hw_star_size[2], gBoxScales[own].mX, gBoxAngles[own], (s32) gBoxYOffsets[own]);
    }
#undef YES
    return n;
}

// Super Mushrooms in the level, feet, DS pixels * 4096 from the corner of the DS picture. Only read, for the picture.
static s32 write_mushrooms(char *out, u32 size) {
    s32 n = 0, count = 0;
    const s32 own = own_slot();
    for (ObjectLink *link = gExecuteList.mUnk_00; link != NULL && count < 12; link = link->mNextLink) {
        Process *p = link->mOwner;
        if (p->mKindNumber != PROCESS_KIND_CONTENT_OBJECT) continue;
        const ContentObject *o = (const ContentObject *) p;
        if (o->mMode != CONTENT_MUSHROOM) continue;
        n += snprintf(out + n, size - n, "%s%d,%d", count++ != 0 ? "," : "\"mushrooms\":[", o->mPos.x - gViewLeft[own], -o->mPos.y - gViewTop[own]);
    }
    if (count != 0) n += snprintf(out + n, size - n, "],");
    return n;
}

extern "C" const char *hw_state_json(void) {
    static char text[3072];
    const s32 own = own_slot();
    s32 n = snprintf(text, sizeof text,
                     "{\"scene\":\"%s\",\"kind\":%d,\"frame\":%u,\"turn\":%d,\"world\":%u,\"level\":%u,\"lives\":%d,"
                     "\"coins\":%u,\"score\":%u,\"time\":%d,\"left\":%d,\"character\":%u,",
                     scene_name(), gCurrentKind, hw_frame, gElapsedFrames, gSaveCache.mWorldIndex,
                     gSaveCache.mCourseIndex, GetSlotLivesRemaining(own), GetCoinCount(own), GetScore(own), gTimeRemaining, core_left(), gCharacterIndex);
    n += snprintf(text + n, sizeof text - n, "\"ds_sound\":%u,\"ds_buttons\":%u,", gSaveCache.mSlotIndexBlock.mCaptureOutputLevel, gSaveCache.mSlotIndexBlock.mButtonLayout);
    if (gCurrentKind == 385 && gMicState.mIsSampling != 0) n += snprintf(text + n, sizeof text - n, "\"blow\":true,");  // a minigame listens to the microphone
    n += write_panel(text + n, sizeof text - n);
    if (gLinkSessionKind != 0 && gCurrentKind == 3)  // Mario vs. Luigi: own Big Stars, those of the other one, how many win
        n += snprintf(text + n, sizeof text - n, "\"battle\":[%d,%d,%d],", (s32) GetCollectedCoinCount(own), (s32) GetCollectedCoinCount(1 - own), GetGoalCount());
    if (gCurrentKind == 3) n += write_mushrooms(text + n, sizeof text - n);
    n += snprintf(text + n, sizeof text - n, "\"players\":[");
    for (u32 k = 0; k < 2; k++) {  // the own one first
        const u32 i = k ^ own;
        SlotPlayer *p = player_of(i);
        if (p == NULL) continue;
        n += snprintf(text + n, sizeof text - n, "%s{\"slot\":%u,\"x\":%d,\"y\":%d,\"power\":%d,\"reserve\":%u,\"character\":%u,\"box_kind\":%d,\"ready\":%s}",
                      text[n - 1] == '[' ? "" : ",", i, p->mPos.x, p->mPos.y, p->mPower,
                      GetSlotStoredPower(i), gLinkSessionKind != 0 ? gParticipantCharacterIndices[i] : gCharacterIndex ^ i, deluxe_box(i), box_ready(i) ? "true" : "false");
    }
    snprintf(text + n, sizeof text - n, "]}");
    return text;
}

// Walks the block lists of the game's heaps. Returns NULL when they are intact. For finding stray writes.
#include "heap_block_free_and_resize.h"
#include "heap_expanded_allocator.h"
#include "main/file_slot.h"
static const char *check_heap(const char *name, Heap *heap) {
    static char text[200];
    if (heap == NULL || heap->mHandle == NULL) return NULL;
    NNSiFndHeapHead *h = (NNSiFndHeapHead *) heap->mHandle;
    if (h->mSignature != 0x45585048) return NULL;  // "EXPH"
    NNSiFndExpHeapHead *body = EXP_HEAP_BODY(h);
    for (s32 used = 0; used < 2; used++) {
        NNSiFndExpHeapMBlockHead *prev = NULL;
        for (NNSiFndExpHeapMBlockHead *b = used ? body->mMbUsedList.mHead : body->mMbFreeList.mHead; b != NULL;
             prev = b, b = b->mMBHeadNext) {
            if ((u8 *) b < h->mHeapStart || (u8 *) (b + 1) > h->mHeapEnd || b->mSignature != (used ? 0x5544 : 0x4652) ||
                b->mMBHeadPrev != prev || (u8 *) (b + 1) + b->mBlockSize > h->mHeapEnd) {
                snprintf(text, sizeof text, "%s heap: %s block %p is damaged, the one before it is %p (0x%x bytes)", name,
                         used ? "used" : "free", b, prev, prev ? prev->mBlockSize : 0);
                return text;
            }
        }
    }
    return NULL;
}

extern "C" const char *state_check_heaps(void) {
    const char *error = check_heap("main", gMainHeap);
    return error ? error : check_heap("process", gProcessHeap);
}

extern "C" int state_objects(StateObject *out, int max) {
    int n = 0;
    for (ObjectLink *link = gExecuteList.mUnk_00; link != NULL && n < max; link = link->mNextLink) {
        const s32 *o = (const s32 *) link->mOwner;
        Process *p = link->mOwner;
        StateObject *r = &out[n++];
        r->id = p->mId;
        r->kind = p->mKindNumber;
        r->param = p->mCreationParam;
        r->category = p->mCategory;
        r->lifecycle = p->mLifecycleState;
        r->x = o[0x60 / 4];
        r->y = o[0x64 / 4];
        r->z = o[0x68 / 4];
        r->vx = o[0xd0 / 4];
        r->vy = o[0xd4 / 4];
        r->behavior = o[0x340 / 4];
        r->address = p;
    }
    return n;
}

extern "C" const void *state_player_memory(int slot, unsigned *size) {
    *size = sizeof(SlotPlayer);
    return player_of(slot);
}

extern "C" u8 hw_main_arena[0x2afe20];
extern "C" uint32_t state_ds_address(uint32_t pc) {
    const struct {
        const u8 *base;
        u32 size, ds;
    } blocks[] = {{hw_main_arena, sizeof hw_main_arena, 0x021901e0}, {hw_shared, sizeof hw_shared, 0x027ff000},
                  {hw_io, sizeof hw_io, 0x04000000},   {hw_pal, sizeof hw_pal, 0x05000000},
                  {hw_vram, sizeof hw_vram, 0x06000000}, {hw_oam, sizeof hw_oam, 0x07000000}};
    for (u32 i = 0; i < sizeof blocks / sizeof blocks[0]; i++)
        if (pc - (u32) blocks[i].base < blocks[i].size) {
            // The heap of the objects is 128 KB longer than on the DS and gives out its memory from the end
            bool behind = i == 0 && gProcessHeap != NULL && pc >= (u32) gProcessHeap + 0x20000;
            return pc - (u32) blocks[i].base + blocks[i].ds - (behind ? 0x20000 : 0);
        }
    return 0;
}
