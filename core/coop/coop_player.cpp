// The players of the campaign: coming back after a loss, going through pipes together, touching each other.
#include "coop.h"
#include "platform.h"
#include "types.h"
#include "ov010/slot_player_pch.h"
#include "main/slot_players.h"
#include "main/slot_input.h"
#include "ov010/slot_player.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "ov010/shoot_flight_launch_args.h"
#include "ov010/slot_player_value_tables.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/screen_transition.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/sound_ids.h"
#include "main/sound_requests.h"
#include "main/rect_records.h"
#include "main/course_entries.h"
#include "main/screen_transition_process.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/collider.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_tile_pairs.h"
#include "ov000/tile_contact_find.h"
#include "ov000/sub_screen_panel.h"
#include "main/frame_counter.h"
#include "ov010/content_object.h"
#include "ov010/content_block.h"
#include "ov010/content_object_value_tables.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/coin.h"
#include "ov010/cross_watcher.h"
#include "ov010/slot_zoom.h"
#include "ov010/transient.h"
#include "ov010/projectile.h"
#include "ov010/model_projectile.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_shakes.h"
#include "ov010/segment_chain.h"
#include "ov010/rotated_strip.h"
#include "ov010/load_idokan_nsbtx_wrapper.h"
#include "ov010/common.h"
#include "ov010/round_banner.h"
#include "ov010/path_progress_tracker.h"
#include "ov000/common.h"
#include "ov000/camera_process.h"
#include "ov011/slot_player_state.h"
#include "main/line_rider.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/input_repeat.h"
#include "autoload_3/scratch_matrix.h"
#include "ov010/growing_part_quad_bar.h"
#include "ov011/character_model.h"
#include "ov011/cap_model.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov012/yajirusi.h"
#include "ov054/common.h"
#include "ov054/tobira.h"
#include "registers.h"
#include "matrix_4x3_basic_2.h"
#include "heap_block_free_and_resize.h"
#include "fixed_vector_math_3.h"
#include "animation_object_calc.h"

enum {
    PIXEL = 0x1000,
    RETURN_MIN = 60,         // steps until the player may let go
    RETURN_MAX = 300,        // then he falls by himself
    RETURN_SAFE = 120,       // invulnerable steps after it
    AWAY_LIMIT = 45,         // steps outside the shared picture
    HELD_LIMIT = 1800,       // steps held still while the level runs: whatever held him is gone
    DROP_KEYS = 0xc03,       // A B X Y
    GRAB_REACH = 22 * PIXEL, // distance between the two when one picks up the other
    GRAB_LEVEL = 10 * PIXEL, // and how much higher or lower the other may stand
    GRAB_KEY = 8,            // steps a press of the run button counts
    GRAB_PAUSE = 30,         // steps before the same player can be picked up again
    THROW_X = 0x3000,
    THROW_Y = -0x3000,       // forwards and down: he slides along the ground like a shell and knocks out what he hits
    THROW_MOST = 0x3333,
    LIFT = 11,               // steps until he is over the head
    THROW_SHOWN = 40,
};

static struct {
    s32 held;
    s32 frames;
    s32 away;
    s32 grab_key;    // steps left of a press of the run button
    s32 no_grab;     // steps in which nobody can pick him up
    s32 lift;        // carrier: steps since he took hold
    s32 letting;     // carrier: steps since the throw began, 0 = none
    s32 from_x;      // where the other one stood
} sState[COOP_MAX_PLAYERS];

static SlotPlayer *partner_of(s32 slot) {
    for (s32 i = 0; i < coop_players; i++)
        if (i != slot && GetObjectBySlot(i) != NULL && coop_player_plays(GetObjectBySlot(i))) return GetObjectBySlot(i);
    return NULL;
}

// Is there room for him? The tiles at the feet, the middle and the head.
static BOOL is_free(SlotPlayer *p) {
    static const s32 kHeights[] = {2 * PIXEL, 12 * PIXEL, 24 * PIXEL};
    for (u32 i = 0; i < 3; i++)
        if (GetTileValueAtFixedPos(p->mPos.x, p->mPos.y + kHeights[i]) != 0) return FALSE;
    return TRUE;
}

// The boss's key was touched: the scene with it begins when this player next stands on the ground. Starting anew must not
// forget that, nobody else can take the key any more and the level would never end.
static void start_anew(SlotPlayer *p) {
    const u32 key = p->mStatusFlags & PLAYER_FLAG_START_BOSS_KEY_GET;
    p->ResetState();
    p->mStatusFlags |= key;
}

// A lost player floats beside the one who still plays and comes back with a jump button, or by himself after a while.
BOOL SlotPlayer::AdvanceCoopReturn(s32 unused) {
    s32 slot = mOwnerSlot;
    SlotPlayer *partner = partner_of(slot);
    switch (mActionFuncStep) {
        case -1:
            mActionFlags &= ~PLAYER_FLAG_HIDDEN;
            break;
        case 0: {
            BOOL lost = IsDeathStarted(slot);
            mActionFuncStep++;
            UnlinkObjectIfLinked();
            mLifeRemoved = 0;
            gDeathStartedForScroll[slot] = 0;
            s32 argument = 0;
            SetCurrentFunc(0, 0);
            SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &argument);
            if (lost) {
                mPower = 0;
                mPrevPower = mPower;
                mRequestedPower = mPower;
                mCharacterModel.MoveAnimationObjects(mModelIndex, gPowerTable[mRequestedPower].mModelIndex);
                StartTexturePatternAnimation(0);
            }
            start_anew(this);
            BlockActions();
            gIsSoundRequestSkippedForSlot[slot] = 0;
            mPos.x = partner ? partner->mPos.x : mPos.x;
            mPos.y = -gViewTop[slot] + 32 * PIXEL;
            mPos.z = 0x100000;
            sState[slot].frames = 0;
            StartAnm(PLAYER_ANIMATION_JUMPED, 1, 0, 0x1000, 0);
            break;
        }
        default: {
            s32 frame = ++sState[slot].frames;
            AdvanceAnimation();
            if (partner == NULL) break;  // the last one is gone, too: the level ends
            mContainingRectId = partner->mContainingRectId;
            Vector goal = partner->mPos;
            // Where the partner stands in a corner there may be no room behind him: then the other side, and at last his own place
            const s32 turn = frame <= RETURN_MAX + 30 ? 0 : (frame - RETURN_MAX - 30) / 60 % 3 + 1;
            goal.x += turn == 3 ? 0 : (partner->mFacing != 0) == (turn != 1) ? 20 * PIXEL : -20 * PIXEL;
            goal.y += (turn == 3 ? 0 : 48 * PIXEL) + FX_SinIdx((u16) (frame * 0x300)) * (turn == 3 ? 0 : 4);
            ApproachTargetValueByFraction(&mPos.x, goal.x, 0x180, 0x5000, 0x100);
            ApproachTargetValueByFraction(&mPos.y, goal.y, 0x180, 0x5000, 0x100);
            mFacing = partner->mFacing;
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            if (frame & 4) mActionFlags |= PLAYER_FLAG_HIDDEN;
            else mActionFlags &= ~PLAYER_FLAG_HIDDEN;
            BOOL wants = frame >= RETURN_MAX || (gParticipantInputBits[slot].mPressedBits & DROP_KEYS) != 0;
            if (frame < RETURN_MIN || !wants || !is_free(this) || partner->mActionsBlocked) break;
            mActionFlags &= ~PLAYER_FLAG_HIDDEN;
            start_anew(this);
            mPos.z = 0;
            StartDefaultActionAndFall();
            mInvulnerableTimer = RETURN_SAFE;
            break;
        }
    }
    return TRUE;
}

// ---------------------------------------------------------------- picking each other up
// The original can lift and throw another player with its rules for shells (TryCarryObject, group 1), but nothing in it
// moves the carried one. That half is here.
static SlotPlayer *carrier_of(SlotPlayer *p) {
    for (s32 i = 0; i < coop_players; i++) {
        SlotPlayer *q = GetObjectBySlot(i);
        if (q != NULL && q != p && q->mLinkedObject == (ColliderObject *) p) return q;
    }
    return NULL;
}

// The way of the hands when a player is lifted in the later games: down to the ground, up, a little too far, and still. In 1/256
// of the height at which they stay. The held one stands on them.
static BOOL is_ducking(SlotPlayer *p) { return p->mAnimationIndex == PLAYER_ANIMATION_STOOP || p->mAnimationIndex == PLAYER_ANIMATION_SQUAT_START; }

static void hold_above(SlotPlayer *p, SlotPlayer *carrier) {
    static const s16 kHands[LIFT + 1] = {0, 0, 10, 68, 128, 192, 232, 256, 263, 261, 258, 256};
    auto &s = sState[carrier->mOwnerSlot];
    const s32 step = s.lift < LIFT ? s.lift : LIFT;
    s32 top = carrier->mPower == 0 ? 20 * PIXEL : 32 * PIXEL;  // small and big: on the hands, just over the cap
    if (is_ducking(carrier)) top = top * 5 / 8;
    s32 x = carrier->mPos.x;
    if (step < 4) x += (s.from_x - x) / 4 * (4 - step);
    p->mPos.x = x;
    p->mPos.y = carrier->mPos.y + top / 256 * kHands[step];
    p->mPos.z = carrier->mPos.z;  // the same depth, as in the later games
    p->mFacing = carrier->mFacing;
    p->mContainingRectId = carrier->mContainingRectId;
    p->mVelocity.x = 0;
    p->mVelocity.y = 0;
    p->mMoveSpeed = 0;
    p->mTargetSpeed = 0;
}

// Out of the hands to a place with room: where he is, else where the carrier stands, which is free for sure.
static void leave_hands(SlotPlayer *p, SlotPlayer *carrier) {
    if (carrier != NULL && !is_free(p)) {
        p->mPos.x = carrier->mPos.x;
        p->mPos.y = carrier->mPos.y;
    }
    const s32 z = carrier != NULL ? carrier->mPos.z : 0;
    p->mActionFlags &= ~PLAYER_FLAG_HIDDEN;
    start_anew(p);
    p->StartDefaultActionAndFall();
    p->mPos.z = z;
    sState[p->mOwnerSlot].no_grab = GRAB_PAUSE;
}

BOOL SlotPlayer::AdvanceCoopCarried(s32 unused) {
    s32 slot = mOwnerSlot;
    SlotPlayer *carrier = carrier_of(this);
    if (mActionFuncStep == -1) {  // anything else takes over: a pipe, a loss, the goal
        if (carrier != NULL) TryUnlinkObject(carrier, (ColliderObject *) this);
        mStatusFlags &= ~PLAYER_FLAG_NO_SLOT_CONTACT;
        mCollider.mDisabledBits &= ~COLLIDER_DISABLED_ACTIONS_BLOCKED;
        return TRUE;
    }
    if (mActionFuncStep == 0) {
        mActionFuncStep++;
        UnlinkObjectIfLinked();
        s32 argument = 0;
        SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &argument);
        UnblockActions();  // the level's clock goes on
        mCollider.mDisabledBits |= COLLIDER_DISABLED_ACTIONS_BLOCKED;
        mStatusFlags |= PLAYER_FLAG_NO_SLOT_CONTACT;
        StartAnm(PLAYER_ANIMATION_WAIT, 1, 0, 0x1000, 0);  // he stands on the hands
        sState[slot].frames = 0;
    }
    if (carrier == NULL) {  // let go, see coop_after_player for the throw
        leave_hands(this, NULL);
        return TRUE;
    }
    sState[slot].frames++;
    mSecondInvulnerableTimer = 2;  // what hits the pair hits the carrier
    hold_above(this, carrier);
    mRotation.mAngleY = ComputeFacingAngle(mFacing);
    if (is_ducking(carrier) != (mAnimationIndex == PLAYER_ANIMATION_STOOP))
        StartAnm(is_ducking(carrier) ? PLAYER_ANIMATION_STOOP : PLAYER_ANIMATION_WAIT, 1, 0, 0x1000, 0);
    AdvanceAnimation();
    BOOL jump = IsJumpKeyPressed();
    if (!coop_player_plays(carrier) || carrier->mActionsBlocked || (gCourseEndFlags & COURSE_END_SLOT_BITS) != 0 ||
        (jump && sState[slot].frames > LIFT)) {
        TryUnlinkObject(carrier, (ColliderObject *) this);
        leave_hands(this, carrier);
        if (jump) StartJumpAfterContact(NULL);  // he wriggles free
    }
    return TRUE;
}

static BOOL can_carry(SlotPlayer *p) {
    return coop_player_plays(p) && !p->mActionsBlocked && p->mLinkedObject == NULL && p->mActionFunc == &SlotPlayer::AdvanceDefaultAction &&
           (p->mActionFlags & PLAYER_FLAG_CARRYING) == 0 && (p->mStatusFlags & PLAYER_FLAG_START_BOSS_KEY_GET) == 0 && (p->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 &&
           (p->mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0;
}

static void try_grab(SlotPlayer *p) {
    s32 slot = p->mOwnerSlot;
    if (sState[slot].grab_key == 0 || !can_carry(p)) return;
    for (s32 i = 0; i < coop_players; i++) {
        SlotPlayer *q = GetObjectBySlot(i);
        if (i == slot || q == NULL || !can_carry(q) || sState[i].no_grab != 0) continue;
        if (q->mPower == SLOT_PLAYER_STATE_POWER_GIANT || q->mInvulnerableTimer != 0) continue;
        s32 dx = q->mPos.x - p->mPos.x, dy = q->mPos.y - p->mPos.y;
        if (dx < -GRAB_REACH || dx > GRAB_REACH || dy < -GRAB_LEVEL || dy > GRAB_LEVEL) continue;
        s32 side = p->mFacing ? -dx : dx;  // facing 0 = right
        if (side < -4 * PIXEL) continue;
        const s32 speed = p->mMoveSpeed;
        p->mMoveSpeed = 0;  // he stops to lift
        if (!p->TryCarryObject((ColliderObject *) q)) {
            p->mMoveSpeed = speed;
            continue;
        }
        p->mTargetSpeed = 0;
        p->mVelocity.x = 0;
        sState[slot].grab_key = 0;
        sState[slot].lift = 0;
        sState[slot].letting = 0;
        sState[slot].from_x = q->mPos.x;
        q->SetActionFunc(&SlotPlayer::AdvanceCoopCarried, 0);
        StartSoundIdStacked(SE_PLY_QUAT, &p->mPos);  // he bends down. The throw has its voice in AdvanceCarryThrow
        return;
    }
}

// The carrier has let go this step: thrown forwards, or put down when he ducks or stands still with Down held.
static void let_go(SlotPlayer *p, SlotPlayer *carrier) {
    BOOL gentle = (gParticipantInputBits[carrier->mOwnerSlot].mDownBits & 0x80) != 0;
    s32 slot = p->mOwnerSlot, dir = carrier->mFacing ? -1 : 1;
    leave_hands(p, carrier);
    p->mFacing = carrier->mFacing;
    if (gentle) {
        Vector before = p->mPos;
        p->mPos.x += dir * 14 * PIXEL;
        p->mPos.y = carrier->mPos.y + 4 * PIXEL;
        if (!is_free(p)) p->mPos = before;
        return;
    }
    s32 speed = THROW_X;
    if (carrier->mMoveSpeed * dir > 0) speed += carrier->mMoveSpeed * dir * 7 / 20;
    if (speed > THROW_MOST) speed = THROW_MOST;
    p->SetCurrentFunc(&SlotPlayer::AdvanceSlip, 0);
    p->mMoveSpeed = dir * speed;
    p->mVelocity.x = p->mMoveSpeed;
    p->mVelocity.y = THROW_Y;
    StartSoundId(SE_EMY_KAME_KERU, &p->mPos);  // he flies off like a kicked shell
}

static void carry_after_player(SlotPlayer *p) {
    s32 slot = p->mOwnerSlot;
    if (coop_rules.no_carry) return;
    if (sState[slot].no_grab > 0) sState[slot].no_grab--;
    if (sState[slot].grab_key > 0) sState[slot].grab_key--;
    if ((gSlotPressedBits[slot] & gSlotActionMasks[slot].mRunMask) != 0) sState[slot].grab_key = GRAB_KEY;
    const BOOL holds = p->mLinkedObject != NULL && p->mLinkedObject->mGroup == 1;
    if (holds && sState[slot].lift < 0x10000) sState[slot].lift++;
    if (holds && sState[slot].letting == 0 && p->mAnimationIndex == PLAYER_ANIMATION_CARRY_THROW) sState[slot].letting = 1;
    else if (sState[slot].letting != 0 && ++sState[slot].letting > THROW_SHOWN) sState[slot].letting = 0;
    // Held by this one: moves with him in the same step. Let go in this step: starts to fly.
    for (s32 i = 0; i < coop_players; i++) {
        SlotPlayer *q = GetObjectBySlot(i);
        if (i == slot || q == NULL || q->mActionFunc != &SlotPlayer::AdvanceCoopCarried) continue;
        if (q == (SlotPlayer *) p->mLinkedObject) hold_above(q, p);
        else if (carrier_of(q) == NULL) let_go(q, p);
    }
    if (p->mActionFunc != &SlotPlayer::AdvanceCoopCarried) try_grab(p);
}

extern "C" {

int coop_player_plays(void *player) {
    SlotPlayer *p = (SlotPlayer *) player;
    return p != NULL && !IsDeathStarted(p->mOwnerSlot) && !p->mLifeRemoved && p->mActionFunc != &SlotPlayer::AdvanceCoopReturn;
}

int coop_player_carried(void *player) { return ((SlotPlayer *) player)->mActionFunc == &SlotPlayer::AdvanceCoopCarried; }

static BOOL in_scene(SlotPlayer *p) {
    return p->mActionFunc == &SlotPlayer::AdvanceGoalJumpFacingZero || p->mActionFunc == &SlotPlayer::AdvanceGoalJumpThenSurprise ||
           p->mActionFunc == &SlotPlayer::AdvanceGoalJumpFacingAim;
}

void *coop_scene_player(void *player) {
    SlotPlayer *p = (SlotPlayer *) player;
    if (!coop_campaign() || p == NULL) return player;
    for (s32 i = 0; i < coop_players; i++)
        if (GetObjectBySlot(i) != NULL && coop_player_plays(GetObjectBySlot(i)) && in_scene(GetObjectBySlot(i))) return GetObjectBySlot(i);
    if (coop_player_plays(p)) return p;
    SlotPlayer *other = partner_of(p->mOwnerSlot);
    return other != NULL ? other : p;
}

void *coop_near_player(void) { return GetObjectBySlot(coop_campaign() ? gCurrentSlot : 0); }

int coop_scene_over(void *player) {
    if (!coop_campaign()) return 0;
    for (s32 i = 0; i < coop_players; i++) {
        SlotPlayer *p = GetObjectBySlot(i);
        if (p == NULL || !coop_player_plays(p) || (p != player && !in_scene(p))) continue;
        s32 funcArgument = 1;
        p->SetCurrentFunc(0, 0);
        p->SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &funcArgument);
        p->SetActionFunc(&SlotPlayer::AdvanceDefaultAction, 0);
    }
    return 1;
}

// Things that swallow or hold a player keep him still until they are done with him. With two players the other one can take
// them away before that.
void coop_let_out(int slot) {
    SlotPlayer *p = GetObjectBySlot(slot);
    if (!coop_campaign() || p == NULL || !coop_player_plays(p) || !p->mActionsBlocked) return;
    p->mActionFlags &= ~PLAYER_FLAG_HIDDEN;
    start_anew(p);
    p->StartDefaultActionAndFall();
    p->mInvulnerableTimer = RETURN_SAFE;
}

int coop_arms_up(void *player) {
    SlotPlayer *p = (SlotPlayer *) player;
    if (!coop_campaign() || p->mLinkedObject == NULL || p->mLinkedObject->mGroup != 1) return 0;
    return sState[p->mOwnerSlot].lift >= 4 && p->mAnimationIndex != PLAYER_ANIMATION_CARRY_THROW;
}

void *coop_player_object(int slot) { return gCurrentKind == 3 ? GetObjectBySlot(slot) : NULL; }

int coop_carry_list(int32_t *out) {
    if (!coop_campaign() || gCurrentKind != 3) return 0;
    BOOL any = FALSE;
    for (s32 i = 0; i < coop_players; i++, out += COOP_CARRY_NUMBERS) {
        SlotPlayer *p = GetObjectBySlot(i);
        for (s32 k = 0; k < COOP_CARRY_NUMBERS; k++) out[k] = 0;
        out[2] = -1;
        if (p == NULL) continue;
        const auto &s = sState[i];
        const BOOL holds = p->mLinkedObject != NULL && p->mLinkedObject->mGroup == 1;
        out[0] = holds || s.letting != 0 ? 1 : coop_player_carried(p) ? 2 : 0;
        out[1] = s.lift;
        out[2] = s.letting != 0 ? s.letting : -1;
        out[3] = (p->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0;
        out[4] = p->mMoveSpeed;
        out[5] = is_ducking(p);
        any |= out[0] != 0;
    }
    return any ? coop_players : 0;
}

int coop_player_returns(void *player) { return ((SlotPlayer *) player)->mActionFunc == &SlotPlayer::AdvanceCoopReturn; }

// After a player's turn. Shared camera: one who stays outside the picture floats back to the others.
void coop_after_player(void *player) {
    SlotPlayer *p = (SlotPlayer *) player;
    if (!coop_campaign()) return;
    carry_after_player(p);
    s32 slot = p->mOwnerSlot;
    // Nobody may be stuck for ever. No scene of the game, pipe or enemy holds a player this long.
    sState[slot].held = coop_player_plays(p) && p->mActionsBlocked ? sState[slot].held + 1 : 0;
    if (sState[slot].held > HELD_LIMIT) {
        sState[slot].held = 0;
        if ((gCourseEndFlags & COURSE_END_SLOT_BITS) == 0) coop_let_out(slot);
        else if (in_scene(p)) p->mStatusFlags |= PLAYER_FLAG_START_BOSS_KEY_GET;  // the boss is gone and nobody came for him
    }
    if (coop_rules.camera != COOP_CAMERA_SHARED || !coop_player_plays(p) || !coop_others_play(slot) || p->mActionsBlocked ||
        (gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        sState[slot].away = 0;
        return;
    }
    s32 x = p->mPos.x - gViewLeft[slot];
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) != 0) x &= gWrapMask;
    s32 y = -p->mPos.y - gViewTop[slot];
    BOOL out = x < -8 * PIXEL || x > gViewWidth[slot] + 8 * PIXEL || y < -48 * PIXEL || y > gViewHeight[slot] + 24 * PIXEL;
    sState[slot].away = out ? sState[slot].away + 1 : 0;
    if (sState[slot].away < AWAY_LIMIT) return;
    sState[slot].away = 0;
    p->SetActionFunc(&SlotPlayer::AdvanceCoopReturn, 0);
}

// Below the picture is a loss only at the bottom of the level. Higher up the others have just climbed.
int coop_falls_free(void *player) {
    SlotPlayer *p = (SlotPlayer *) player;
    s32 slot = p->mOwnerSlot;
    if (!coop_campaign() || coop_rules.camera != COOP_CAMERA_SHARED || !coop_others_play(slot)) return 0;
    if (gViewTop[slot] + gViewHeight[slot] >= gTileMapView->mBottomBound[slot] - 16 * PIXEL) return 0;
    p->SetActionFunc(&SlotPlayer::AdvanceCoopReturn, 0);
    return 1;
}

// One picture: everyone goes through the pipe or door that one player took.
void coop_travel(void *player) {
    SlotPlayer *p = (SlotPlayer *) player;
    if (!coop_campaign() || coop_rules.camera != COOP_CAMERA_SHARED) return;
    s32 from = p->mOwnerSlot;
    for (s32 i = 0; i < coop_players; i++) {
        SlotPlayer *q = GetObjectBySlot(i);
        if (i == from || q == NULL || (!coop_player_plays(q) && !coop_player_returns(q))) continue;
        if (q->mActionFunc == &SlotPlayer::AdvancePlaceAtEntrance) continue;
        gSlotEntryIds[i] = gSlotEntryIds[from];
        gSlotEntries[i] = gSlotEntries[from];
        gSlotFlags[i] = gSlotFlags[from];
        q->UnlinkObjectIfLinked();
        s32 argument = 0;
        q->SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &argument);
        q->mMoveSpeed = 0;
        q->mTargetSpeed = 0;
        q->mVelocity.x = 0;
        q->mVelocity.y = 0;
        q->SetActionFunc(&SlotPlayer::AdvancePlaceAtEntrance, 0);
    }
}

// Returns 1 when the original's rules for two players shall go on. They can hurt, so the campaign has its own.
int coop_contact(void *first, void *second) {
    if (!coop_campaign()) return 1;
    SlotPlayer *a = (SlotPlayer *) first, *b = (SlotPlayer *) second;
    if (coop_rules.contact == COOP_CONTACT_NONE || a->mActionsBlocked || b->mActionsBlocked) return 0;
    if (a->mPos.y < b->mPos.y) a = b, b = (SlotPlayer *) first;  // a is above
    s32 height = b->mPowerRecord->mHeight;
    if (a->mPos.y - b->mPos.y > height / 2 && a->mVelocity.y < 0 && a->mVelocity.y < b->mVelocity.y) {
        a->StartJumpAfterContact(NULL);
        if (b->mVelocity.y > 0) b->mVelocity.y = 0;
        return 0;
    }
    if (coop_rules.contact != COOP_CONTACT_FULL) return 0;
    BOOL left = a->mPos.x < b->mPos.x || (a->mPos.x == b->mPos.x && a->mOwnerSlot < b->mOwnerSlot);
    if (a->mMoveSpeed == b->mMoveSpeed && a->mPos.x != b->mPos.x) return 0;
    a->mPos.x += left ? -PIXEL : PIXEL;
    b->mPos.x += left ? PIXEL : -PIXEL;
    return 0;
}
}
