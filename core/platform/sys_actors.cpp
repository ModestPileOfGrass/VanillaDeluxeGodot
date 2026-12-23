// What the display of an online game needs to know about every object after a step, see partner_view.h.
#include "ov010/slot_player.h"
#include "platform.h"
#include "types.h"
#include "partner_view.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/process_lists.h"
#include "main/save_blocks.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/slot_players.h"
#include "main/wireless_connection_stages.h"
#include "ov000/course_scene.h"
#include "ov000/tile_contact.h"

extern "C" int actors_read(ActorStep *out) {
    out->count = 0;
    for (u32 i = 0; i < 2; i++) {
        ActorResult *r = &out->result[i];
        r->lives = GetSlotLivesRemaining(i);
        r->coins = GetCoinCount(i);
        r->score = GetScore(i);
        r->stars = GetCollectedCoinCount(i);
        r->power = r->hurt = 0;
    }
    if (gCurrentKind != 3) return 0;
    SlotPlayer *players[2] = {GetObjectBySlot(0), GetObjectBySlot(1)};
    for (u32 i = 0; i < 2; i++)
        if (players[i] != NULL) {
            out->result[i].power = players[i]->mPower;
            out->result[i].hurt = players[i]->mInvulnerableTimer != 0;
        }
    for (ObjectLink *link = gExecuteList.mUnk_00; link != NULL && out->count < ACTOR_MAX; link = link->mNextLink) {
        Process *p = link->mOwner;
        if (p->mCategory != 2) continue;
        const s32 *o = (const s32 *) p;
        ActorRecord *a = &out->actor[out->count++];
        a->id = p->mId;
        a->kind = p->mKindNumber;
        a->life = p->mLifecycleState;
        a->x = o[0x60 / 4];
        a->y = o[0x64 / 4];
        a->z = o[0x68 / 4];
        a->rot_x = a->rot_y = 0;
        a->animation = 0;
        a->slot = a->power = a->facing = 0;
        a->state = 0;
        for (u32 i = 0; i < 2; i++) {
            if ((void *) p != (void *) players[i]) continue;
            SlotPlayer *q = players[i];
            a->slot = i + 1;
            a->rot_x = q->mRotation.mAngleX;
            a->rot_y = q->mRotation.mAngleY;
            a->animation = q->mAnimationIndex;
            a->power = q->mPower;
            a->facing = q->mFacing;
            a->state = *(u32 *) &q->mCurrentFunc ^ *(u32 *) &q->mActionFunc * 31;
        }
    }
    return out->count;
}

// Tests: is there solid ground at this place of the level (1/4096 pixel, y up)?
extern "C" int actors_solid(int32_t x, int32_t y) { return gCurrentKind == 3 && IsSolidAtWrappedPosition(x, y); }
