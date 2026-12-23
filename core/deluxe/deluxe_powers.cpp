#include "deluxe.h"
#include "ov010/slot_player.h"
#include "ov010/content_object.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "main/slot_players.h"
#include "main/remembered_game_state.h"
#include "main/common.h"
#include "main/sound_ids.h"
#include "main/sound_requests.h"
#include "autoload_2/process_kinds.h"

int deluxe_on;

enum {
    PIXEL = 0x1000,
    FROZEN_STEPS = 420,       // 7 seconds, it trembles in the last one
    FLY_SPEED = 0x3e00,       // about 8 blocks high
    FLOAT_FALL = -0x1400,     // propeller, jump held
    GLIDE_FALL = -0x1000,     // acorn, jump held
    ACORN_PUSH = 0x4400,
    THINGS = 24,
    SLOTS = 4,
};

static struct Extra {
    struct { s32 power, box, used, wore; } player[SLOTS];   // used: the push of this jump is gone
    struct { u32 id; s32 power; } item[THINGS];
    struct { ReactiveObject *thing; u32 id; s32 left; u32 seen; } frozen[THINGS];
    s32 next_item;
    u32 steps;
} s;

void deluxe_reset(int on) {
    s = Extra();
    deluxe_on = on;
}

int deluxe_power(int slot) { return deluxe_on && slot >= 0 && slot < SLOTS ? s.player[slot].power : EXTRA_NONE; }
int deluxe_box(int slot) { return deluxe_on && slot >= 0 && slot < SLOTS && GetSlotStoredPower(slot) == SLOT_PLAYER_STATE_POWER_PROJECTILE ? s.player[slot].box : EXTRA_NONE; }
int deluxe_throws(int slot) { return deluxe_power(slot) <= EXTRA_ICE; }

// ---------------------------------------------------------------- items
// A flower out of a block: which one depends only on the place, so a level is the same every time.
void deluxe_item_created(void *item, int from_box, int slot) {
    if (!deluxe_on) return;
    ContentObject *o = (ContentObject *) item;
    const u32 place = (u32) (o->mPos.x >> 16) + (u32) (o->mPos.y >> 16) * 3;
    s.item[s.next_item].id = o->mId;
    s.item[s.next_item].power = from_box ? s.player[slot & 3].box : (s32) (place % EXTRA_KINDS);
    s.next_item = (s.next_item + 1) % THINGS;
}

int deluxe_item(const void *item) { return deluxe_item_kind(((const ContentObject *) item)->mId); }

int deluxe_item_kind(uint32_t id) {
    if (!deluxe_on) return EXTRA_NONE;
    for (s32 i = 0; i < THINGS; i++)
        if (s.item[i].id == id && id != 0) return s.item[i].power;
    return EXTRA_NONE;
}

int deluxe_item_take(void *item, void *player) {
    if (!deluxe_on) return 0;
    SlotPlayer *p = (SlotPlayer *) player;
    const s32 power = deluxe_item(item), slot = p->mOwnerSlot;
    if (p->mPower != SLOT_PLAYER_STATE_POWER_PROJECTILE) {
        if (p->mPower == 0 || p->mPower == 1 || p->mPower == SLOT_PLAYER_STATE_POWER_TINY) s.player[slot].power = power;
        return 0;                       // the original does the rest: change of the suit, or the reserve box
    }
    if (s.player[slot].power == power) return 0;
    s.player[slot].power = power;       // from one suit to another at once
    StartSoundId(SE_PLY_CHANGE_BIG, &p->mPos);
    return 1;
}

void deluxe_item_stored(void *item, int slot) {
    if (deluxe_on) s.player[slot & 3].box = deluxe_item(item);
}

// ---------------------------------------------------------------- moves
int deluxe_air_move(void *player) {
    SlotPlayer *p = (SlotPlayer *) player;
    auto &e = s.player[p->mOwnerSlot];
    if (p->mPower != SLOT_PLAYER_STATE_POWER_PROJECTILE || e.power < EXTRA_PROPELLER) return 0;
    if ((p->mContactFlags & (SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED | SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE)) != 0) {
        e.used = 0;
        return 0;
    }
    if (p->mLinkedObject != NULL || (p->mActionFlags & PLAYER_FLAG_CARRYING) != 0) return 0;
    const BOOL spins = (p->mMotionFlags & PLAYER_FLAG_SPIN_JUMP) != 0;
    if (!spins && p->mCurrentFunc != &SlotPlayer::AdvanceFall) return 0;
    if (e.power == EXTRA_PROPELLER) {
        if (!e.used && !spins && p->mVelocity.y < 0x2800 && p->IsJumpKeyPressed()) {
            e.used = 1;
            SpinJumpStartParams record;
            record.mJumpSpeed = FLY_SPEED;
            record.mSpinAnglePerCall = 0x1200;
            record.mWithSound = 1;
            p->mJumpStage = 0;
            StartSoundIdStacked(SE_PLY_JUMPDAI, &p->mPos);
            return TryEnterSpinJumpWithParams(p, &record);
        }
        if (spins && e.used && p->IsJumpKeyDown() && (p->mActionFlags & PLAYER_FLAG_SPIN_JUMP_DIVING) == 0 && p->mVelocity.y < FLOAT_FALL)
            p->mVelocity.y = FLOAT_FALL;
        return 0;
    }
    if (!e.used && p->mVelocity.y < 0x1000 && p->IsProjectileKeyPressed()) {
        e.used = 1;
        p->mVelocity.y = ACORN_PUSH;
        StartSoundIdStacked(SE_PLY_SWIM, &p->mPos);
    } else if (p->IsJumpKeyDown() && p->mVelocity.y < GLIDE_FALL) {
        p->mVelocity.y = GLIDE_FALL;
    }
    return 0;
}

// ---------------------------------------------------------------- ice
// Things that go down with one ball in the original. Bosses and big ones take an ice ball like a fire ball.
static BOOL can_freeze(u32 kind) {  // the last three: Goombas
    static const u16 kKinds[] = {PROCESS_KIND_PUKUPUKU, PROCESS_KIND_BOMBHEI, PROCESS_KIND_TOGEZO, PROCESS_KIND_THROWING_BROS, PROCESS_KIND_KOOPA_TROOPA,
        PROCESS_KIND_PARATROOPA, PROCESS_KIND_NET_NOKONOKO, PROCESS_KIND_SMALL_PAKKUN, PROCESS_KIND_KERONPA, PROCESS_KIND_CEILING_TOGEZO, PROCESS_KIND_GESSO,
        PROCESS_KIND_GESSO_CHILD, PROCESS_KIND_CROW, PROCESS_KIND_FIRE_BROS, PROCESS_KIND_BOOMERANG_BROS, 0x53, 0x54, 0x55};
    for (u32 i = 0; i < sizeof kKinds / sizeof *kKinds; i++)
        if (kKinds[i] == kind) return TRUE;
    return FALSE;
}

int deluxe_freeze(void *thing) {
    ReactiveObject *o = (ReactiveObject *) thing;
    if (deluxe_power(o->mOwnerSlot) != EXTRA_ICE || o->mDefeated || !can_freeze(o->mKindNumber)) return 0;
    s32 place = 0;                                      // a free place, else the one that was not seen for the longest time
    for (s32 i = 0; i < THINGS; i++)
        if (s.frozen[i].left == 0) { place = i; break; }
        else if (s.frozen[i].seen < s.frozen[place].seen) place = i;
    s.frozen[place].thing = o;
    s.frozen[place].id = o->mId;
    s.frozen[place].left = FROZEN_STEPS;
    s.frozen[place].seen = s.steps;
    o->mCollider.mDisabledBits |= COLLIDER_DISABLED_ACTIONS_BLOCKED;
    StartSoundId(SE_PLY_ICE_SLIP, &o->mPos);
    return 1;
}

static void free_thing(s32 i) {
    s.frozen[i].thing->mCollider.mDisabledBits &= ~COLLIDER_DISABLED_ACTIONS_BLOCKED;
    s.frozen[i].left = 0;
}

// Called before the thing would move. Whoever touches it breaks it: it goes down as from a ball.
int deluxe_frozen(void *thing) {
    if (!deluxe_on) return 0;
    ReactiveObject *o = (ReactiveObject *) thing;
    for (s32 i = 0; i < THINGS; i++) {
        if (s.frozen[i].left == 0 || s.frozen[i].id != o->mId) continue;
        s.frozen[i].seen = s.steps;
        const Collider &c = o->mCollider;
        for (s32 slot = 0; slot < 2; slot++) {
            SlotPlayer *p = GetObjectBySlot(slot);
            if (p == NULL || p->mActionsBlocked) continue;
            const s32 dx = p->mPos.x - (o->mPos.x + c.mParams.mOffsetX), dy = p->mPos.y + 12 * PIXEL - (o->mPos.y + c.mParams.mOffsetY);
            const s32 wide = c.mParams.mHalfWidth + 9 * PIXEL, high = c.mParams.mHalfHeight + 14 * PIXEL;
            if (dx < -wide || dx > wide || dy < -high || dy > high) continue;
            free_thing(i);
            o->mContactSide = dx > 0;
            o->SetOwnerSlot(slot);
            if (dy > c.mParams.mHalfHeight && p->mVelocity.y < 0) p->mVelocity.y = 0x3000;  // a small hop off the ice
            StartSoundId(SE_OBJ_BLOCK_BREAK, &o->mPos);  // the ice breaks
            o->ReactToProjectile();
            return 0;
        }
        if (--s.frozen[i].left == 0) {
            free_thing(i);
            return 0;
        }
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------- every step
void deluxe_step(int slot) {
    if (!deluxe_on) return;
    if (slot == 0) s.steps++;
    if (SlotPlayer *p = GetObjectBySlot(slot)) {
        auto &e = s.player[slot];
        const BOOL wears = p->mPower == SLOT_PLAYER_STATE_POWER_PROJECTILE || p->mRequestedPower == SLOT_PLAYER_STATE_POWER_PROJECTILE;
        if (!wears) {
            if (e.wore) e.power = EXTRA_NONE;
            e.used = 0;
        } else if ((p->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
            e.used = 0;
        }
        e.wore = wears;
    }
}

int deluxe_ball_colour(int slot) { return deluxe_power(slot) == EXTRA_ICE ? 3 : 0; }

void deluxe_wear(int slot, int power) {
    SlotPlayer *p = GetObjectBySlot(slot);
    if (!deluxe_on || p == NULL || p->mActionsBlocked) return;
    if (p->mPower == SLOT_PLAYER_STATE_POWER_PROJECTILE || p->TryRequestAllowedPower(SLOT_PLAYER_STATE_POWER_PROJECTILE)) s.player[slot].power = power;
}

void deluxe_drop(int slot, int power) {
    SlotPlayer *p = GetObjectBySlot(slot);
    if (!deluxe_on || p == NULL) return;
    Vector at = p->mPos;
    const s32 row = s.next_item;
    CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, power < 0 ? 0x1089 : 0x89, &at, NULL, NULL, NULL);
    if (power >= 0) s.item[row].power = power;
}

void deluxe_hurt(int slot) {
    if (SlotPlayer *p = GetObjectBySlot(slot)) p->TryRequestPower(1);
}

static u32 half_way(u32 a, u32 b) {  // of two RGB colours with 5 bits each: the face must stay a face
    return ((a & 0x7bde) >> 1) + ((b & 0x7bde) >> 1);
}

uint32_t deluxe_tint(int slot, int worn, int shade, uint32_t colour) {
    static const u16 kColours[2][EXTRA_KINDS] = {{0, 0x7f2c, 0x121f, 0x1e15}, {0, 0x45a7, 0x090f, 0x0d0b}};  // blue ice, orange, brown: in the light, in the shade
    const int power = deluxe_power(slot);
    return power == EXTRA_NONE || worn != SLOT_PLAYER_STATE_POWER_PROJECTILE ? colour : half_way(colour, kColours[shade][power]);
}

int deluxe_list(int32_t *out, int max) {
    int n = 0;
    if (!deluxe_on) return 0;
    auto row = [&](s32 what, s32 id, s32 value) {
        if (n < max) out[n * 3] = what, out[n * 3 + 1] = id, out[n * 3 + 2] = value, n++;
    };
    for (s32 slot = 0; slot < 2; slot++)
        if (SlotPlayer *p = GetObjectBySlot(slot)) row(0, (s32) p->mId, p->mPower == SLOT_PLAYER_STATE_POWER_PROJECTILE ? s.player[slot].power : 0);
    for (s32 i = 0; i < THINGS; i++)
        if (s.item[i].id != 0) row(1, (s32) s.item[i].id, s.item[i].power);
    for (s32 i = 0; i < THINGS; i++)
        if (s.frozen[i].left != 0 && s.frozen[i].seen + 4 >= s.steps) row(2, (s32) s.frozen[i].id, s.frozen[i].left);
    return n;
}
