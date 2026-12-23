// A number for the shared game, for two PCs that play together (state.h), and where everything is (ahead.cpp).
#include "ov010/slot_player.h"
#include "platform.h"
#include "types.h"
#include "state.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/save_blocks.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/slot_players.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "main/process_lists.h"
#include "main/wireless_connection_stages.h"
#include "ov000/course_scene.h"

extern "C" int snprintf(char *out, __SIZE_TYPE__ size, const char *format, ...);

enum { KIND_ROUND_BANNER = 18 };  // PROCESS_KIND_ROUND_BANNER

// Every value goes through here, in the same order for the number and for the text.
struct Values {
    u32 mHash;
    char *mText;
    s32 mRoom, mUsed;
};
static void put(Values *v, const char *name, u32 value) {
    v->mHash = (v->mHash ^ value) * 0x9e3779b1;
    v->mHash ^= v->mHash >> 15;
    if (v->mText != NULL && v->mUsed < v->mRoom - 1) v->mUsed += snprintf(v->mText + v->mUsed, v->mRoom - v->mUsed, "%s=%x ", name, value);
    if (v->mUsed >= v->mRoom) v->mUsed = v->mRoom - 1;
}
static void line(Values *v) {
    if (v->mText != NULL && v->mUsed > 0) v->mText[v->mUsed - 1] = '\n';
}

static void put_player(Values *v, u32 slot) {
    put(v, "player", slot);
    put(v, "score", GetScore(slot));
    put(v, "coins", GetCoinCount(slot));
    put(v, "lives", GetSlotLivesRemaining(slot));
    SlotPlayer *p = gCurrentKind == 3 ? GetObjectBySlot(slot) : NULL;
    put(v, "exists", p != NULL);
    if (p != NULL) {
        put(v, "x", p->mPos.x);
        put(v, "y", p->mPos.y);
        put(v, "vx", p->mVelocity.x);
        put(v, "vy", p->mVelocity.y);
        put(v, "speed", p->mMoveSpeed);
        put(v, "step", p->mCurrentFuncStep);
        put(v, "action_step", p->mActionFuncStep);
        put(v, "animation", p->mAnimationIndex);
        put(v, "motion", p->mMotionFlags);
        put(v, "action", p->mActionFlags);
        put(v, "status", p->mStatusFlags);
        put(v, "contact", p->mContactFlags);
        put(v, "power", p->mPower);
        put(v, "facing", p->mFacing);
        put(v, "jump", p->mJumpStage << 8 | p->mJumpKind);
        put(v, "invulnerable", p->mInvulnerableTimer);
    }
    line(v);
}

static u32 all_values(Values *v) {
    put(v, "turn", gElapsedFrames);
    put(v, "scene", gCurrentKind);
    put(v, "course_frames", gCourseFrames);
    put(v, "random", gByteExchangeRandomState.mStateWord);
    put(v, "time", gTimeRemaining);
    line(v);
    put_player(v, 0);
    put_player(v, 1);
    static StateObject objects[512];
    s32 n = state_objects(objects, 512);
    put(v, "objects", n);
    line(v);
    for (s32 i = 0; i < n; i++) {
        const StateObject *o = &objects[i];
        put(v, "id", o->id);
        put(v, "kind", o->kind);
        // The banner of a round shows the character of the shown view at the start, and "win" or "lose" in another place at
        // the end: another one on each PC.
        if (o->kind == KIND_ROUND_BANNER) {
            line(v);
            continue;
        }
        put(v, "param", o->param);
        put(v, "life", o->lifecycle);
        if (o->category == 2) {  // things in the level. The others have no place or speed, there may be addresses there
            put(v, "x", o->x);
            put(v, "y", o->y);
            put(v, "vx", o->vx);
            put(v, "vy", o->vy);
        }
        line(v);
    }
    return v->mHash;
}

extern "C" uint32_t state_checksum(void) {
    Values v = {0x811c9dc5, NULL, 0, 0};
    return all_values(&v);
}

extern "C" int state_describe(char *out, int size) {
    Values v = {0x811c9dc5, out, size, 0};
    if (size > 0) out[0] = 0;
    all_values(&v);
    return v.mUsed;
}

extern "C" int state_poses(uint32_t *out, int max) {
    if (gCurrentKind != 3 || max < 1) return 0;
    *out++ = 0xffffffff;
    *out++ = gViewLeft[0];
    *out++ = -gViewTop[0];
    *out++ = 0;
    s32 n = 1;
    for (ObjectLink *link = gExecuteList.mUnk_00; link != NULL && n < max; link = link->mNextLink) {
        const s32 *o = (const s32 *) link->mOwner;
        if (link->mOwner->mCategory != 2) continue;
        *out++ = link->mOwner->mId;
        *out++ = o[0x60 / 4];
        *out++ = o[0x64 / 4];
        *out++ = o[0x68 / 4];
        n++;
    }
    return n;
}
