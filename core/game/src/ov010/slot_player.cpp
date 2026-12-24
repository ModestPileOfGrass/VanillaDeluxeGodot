#include "coop.h"  // PORT: coop
#include "ov010/slot_player_pch.h"
#include "main/slot_players.h"

#include "ov010/slot_player.h"
#include "deluxe.h"  // PORT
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
    HANDLER_ADVANCE_GROUND_MOVE,
    HANDLER_ADVANCE_GROUND_MOVE2,
    HANDLER_ADVANCE_GROUND_MOVE3,
    HANDLER_ADVANCE_CARRY_START,
    HANDLER_ADVANCE_DEATH_AT_FIXED_DEPTH,
    HANDLER_ADVANCE_FALL,
    HANDLER_ADVANCE_KNOCK_BACK_LIGHT,
    HANDLER_ADVANCE_PLACE_AT_ENTRANCE,
    HANDLER_ADVANCE_SQUAT_STOOP_THEN_RISE,
    HANDLER_ADVANCE_KNOCK_BACK,
    HANDLER_ADVANCE_FALL2,
    HANDLER_ADVANCE_GROUND_MOVE4,
    HANDLER_ADVANCE_GROUND_MOVE5,
    HANDLER_ADVANCE_GOAL_JUMP_THEN_SURPRISE,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION,
    HANDLER_ADVANCE_ENTRANCE_RISE,
    HANDLER_ADVANCE_FALL3,
    HANDLER_ADVANCE_FALL4,
    HANDLER_ADVANCE_FALL5,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE,
    HANDLER_ADVANCE_GUIDED_THEN_SPIN_JUMP,
    HANDLER_ADVANCE_GOAL_JUMP_FACING_AIM,
    HANDLER_ADVANCE_GROUND_MOVE6,
    HANDLER_ADVANCE_EXIT_PIPE_DOWN,
    HANDLER_ADVANCE_SLOPE_ROTATION,
    HANDLER_ADVANCE_GROUND_MOVE7,
    HANDLER_ADVANCE_SWIM,
    HANDLER_ADVANCE_SQUAT,
    HANDLER_ADVANCE_FALL6,
    HANDLER_ADVANCE_MONKEY,
    HANDLER_ADVANCE_GROUND_MOVE8,
    HANDLER_ADVANCE_ADD_PROJECTILE,
    HANDLER_ADVANCE_EXIT_PIPE_UP,
    HANDLER_ADVANCE_GROUND_MOVE9,
};

enum {
    HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO,
    HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO2,
    HANDLER_START_EXIT_FIRST_DOOR,
    HANDLER_START_EXIT_PIPE_UP,
    HANDLER_START_EXIT_PIPE_DOWN,
    HANDLER_START_EXIT_PIPE_LEFT,
    HANDLER_START_EXIT_PIPE_RIGHT,
    HANDLER_START_DEFAULT_ACTION_AND_JUMP,
    HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO3,
    HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO4,
    HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO5,
};

enum {
    HANDLER_START_EXIT_PIPE_UP_SHORT,
    HANDLER_START_EXIT_PIPE_DOWN_SHORT,
    HANDLER_START_EXIT_PIPE_LEFT_SHORT,
    HANDLER_START_EXIT_PIPE_RIGHT_SHORT,
    HANDLER_START_ENTRANCE_RISE,
    HANDLER_START_PEA_PLANT_ENTRANCE,
};

enum {
    HANDLER_SETUP_EXIT_FIRST_DOOR,
    HANDLER_SETUP_EXIT_PIPE_UP,
    HANDLER_SETUP_EXIT_PIPE_DOWN,
    HANDLER_SETUP_EXIT_PIPE_LEFT,
    HANDLER_SETUP_EXIT_PIPE_RIGHT,
    HANDLER_STOP_AND_PLACE_BEHIND_LAYER,
    HANDLER_SETUP_EXIT_WITHOUT_DOOR,
    HANDLER_SETUP_EXIT_SECOND_DOOR,
    HANDLER_SETUP_EXIT_PIPE_UP2,
    HANDLER_SETUP_EXIT_PIPE_DOWN2,
    HANDLER_SETUP_EXIT_PIPE_LEFT2,
    HANDLER_SETUP_EXIT_PIPE_RIGHT2,
    HANDLER_SETUP_ENTRANCE_RISE,
    HANDLER_SETUP_PEA_PLANT_ENTRANCE,
};

enum {
    HANDLER_ADVANCE_SQUAT2,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE2,
    HANDLER_ADVANCE_KNOCK_BACK_LIGHT2,
    HANDLER_ADVANCE_GROUND_MOVE10,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE3,
    HANDLER_ADVANCE_GROUND_MOVE11,
    HANDLER_ADVANCE_SQUAT3,
};

enum {
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE4,
    HANDLER_ADVANCE_HANG,
    HANDLER_ADVANCE_FALL7,
    HANDLER_ADVANCE_SWIM2,
    HANDLER_ADVANCE_SQUAT4,
    HANDLER_ADVANCE_FALL8,
    HANDLER_ADVANCE_WALL_WALK,
    HANDLER_ADVANCE_SWIM3,
    HANDLER_ADVANCE_GROUND_MOVE12,
    HANDLER_ADVANCE_GROUND_MOVE13,
};

enum {
    HANDLER_ADVANCE_PUSH,
    HANDLER_ADVANCE_E_SHOCK_THEN_TINY,
    HANDLER_ADVANCE_FALL9,
    HANDLER_ADVANCE_GROUND_MOVE14,
    HANDLER_ADVANCE_SWIM4,
    HANDLER_ADVANCE_E_SHOCK_UNTIL_FLAG_CLEAR,
    HANDLER_ADVANCE_GROUND_POUND,
    HANDLER_ADVANCE_GROUND_MOVE15,
    HANDLER_ADVANCE_FACING_REVERSAL,
    HANDLER_ADVANCE_FACING_REVERSAL2,
    HANDLER_ADVANCE_GROUND_MOVE16,
    HANDLER_ADVANCE_GROUND_MOVE17,
    HANDLER_ADVANCE_MONKEY2,
    HANDLER_ADVANCE_FACING_REVERSAL3,
    HANDLER_ADVANCE_PUSH2,
    HANDLER_ADVANCE_FALL10,
    HANDLER_ADVANCE_WALL_WALK2,
    HANDLER_ADVANCE_WALL_JUMP,
    HANDLER_ADVANCE_MONKEY_START_AND_WAIT_RIGHT,
};

enum {
    HANDLER_CREATE_TRACKED_EMITTERS_BY_POWER,
    HANDLER_CREATE_TRACKED_EMITTERS_BY_POWER2,
};

enum {
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE5,
    HANDLER_ADVANCE_SLIP,
    HANDLER_ADVANCE_FALL11,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE6,
    HANDLER_ADVANCE_GROUND_MOVE18,
    HANDLER_ADVANCE_SLIP2,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE7,
    HANDLER_ADVANCE_TREE_OR_ROPE_CLIMB,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE8,
    HANDLER_ADVANCE_GROUND_MOVE19,
    HANDLER_ADVANCE_GROUND_MOVE20,
    HANDLER_ADVANCE_FALL12,
    HANDLER_ADVANCE_EXIT_DOOR,
    HANDLER_ADVANCE_WALL_WALK3,
    HANDLER_ADVANCE_ADD_PROJECTILE2,
    HANDLER_ADVANCE_FALL13,
    HANDLER_ADVANCE_FALL14,
    HANDLER_ADVANCE_SQUAT5,
    HANDLER_ADVANCE_SLIP3,
    HANDLER_ADVANCE_GROUND_MOVE21,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE9,
    HANDLER_ADVANCE_EXIT_PIPE_DOWN2,
    HANDLER_ADVANCE_GROUND_MOVE22,
    HANDLER_ADVANCE_GROUND_MOVE23,
    HANDLER_ADVANCE_PUSH3,
};

enum {
    HANDLER_ADVANCE_HANG2,
    HANDLER_ADVANCE_FALL15,
    HANDLER_ADVANCE_WALL_JUMP2,
    HANDLER_ADVANCE_DEATH_RISE_WITH_SOUND,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE10,
    HANDLER_ADVANCE_GROUND_MOVE24,
    HANDLER_ADVANCE_SPIN_JUMP,
    HANDLER_ADVANCE_E_SHOCK_THEN_DAMAGE,
    HANDLER_ADVANCE_DEATH,
    HANDLER_ADVANCE_GROUND_MOVE25,
    HANDLER_ADVANCE_GROUND_MOVE26,
    HANDLER_ADVANCE_GROUND_MOVE27,
    HANDLER_ADVANCE_GROUND_MOVE28,
    HANDLER_ADVANCE_GROUND_MOVE29,
    HANDLER_ADVANCE_GROUND_MOVE30,
    HANDLER_ADVANCE_GROUND_MOVE31,
    HANDLER_ADVANCE_FACING_REVERSAL4,
    HANDLER_ADVANCE_FACING_REVERSAL5,
    HANDLER_ADVANCE_GROUND_MOVE32,
    HANDLER_ADVANCE_ANIMATION_ZERO_AND_SKIP_MOVEMENT,
    HANDLER_ADVANCE_SQUAT6,
    HANDLER_ADVANCE_SWIM5,
    HANDLER_ADVANCE_FALL16,
    HANDLER_ADVANCE_SWIM6,
    HANDLER_ADVANCE_SPIN_JUMP2,
    HANDLER_ADVANCE_GROUND_MOVE33,
    HANDLER_ADVANCE_TIME_UP,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE,
    HANDLER_ADVANCE_GROUND_MOVE34,
    HANDLER_ADVANCE_CARRY_THROW,
    HANDLER_ADVANCE_SWIM7,
    HANDLER_ADVANCE_KNOCK_BACK_LIGHT3,
    HANDLER_ADVANCE_FALL17,
    HANDLER_ADVANCE_FALL18,
    HANDLER_ADVANCE_FALL19,
    HANDLER_ADVANCE_GROUND_MOVE35,
    HANDLER_ADVANCE_GROUND_MOVE36,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION2,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION3,
    HANDLER_ADVANCE_FALL20,
    HANDLER_ADVANCE_SPIN_JUMP3,
    HANDLER_ADVANCE_DEFAULT_ACTION,
    HANDLER_ADVANCE_SWIM8,
    HANDLER_ADVANCE_SLIP4,
    HANDLER_ADVANCE_FALL21,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION4,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE2,
    HANDLER_ADVANCE_GROUND_MOVE37,
    HANDLER_ADVANCE_NET_ATTACK,
    HANDLER_ADVANCE_FACING_REVERSAL6,
    HANDLER_ADVANCE_GROUND_MOVE38,
    HANDLER_ADVANCE_NET_ATTACK2,
    HANDLER_ADVANCE_GROUND_MOVE39,
    HANDLER_ADVANCE_FALL22,
    HANDLER_ADVANCE_FALL23,
    HANDLER_ADVANCE_GROUND_MOVE40,
    HANDLER_ADVANCE_SQUAT7,
    HANDLER_ADVANCE_FALL24,
};

enum {
    HANDLER_START_EXIT_FIRST_DOOR2,
    HANDLER_START_EXIT_WITHOUT_DOOR,
    HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO6,
    HANDLER_START_ENTRANCE_BEHIND_LAYER,
    HANDLER_START_EXIT_SECOND_DOOR,
};

enum {
    HANDLER_ADVANCE_PLACE_AT_ENTRANCE2,
    HANDLER_ADVANCE_WALL_WALK4,
    HANDLER_ADVANCE_GROUND_POUND2,
    HANDLER_ADVANCE_GROUND_MOVE41,
    HANDLER_ADVANCE_SLIP5,
    HANDLER_ADVANCE_SQUAT8,
    HANDLER_ADVANCE_GROUND_MOVE42,
    HANDLER_ADVANCE_FACING_REVERSAL7,
    HANDLER_ADVANCE_FACING_REVERSAL8,
    HANDLER_ADVANCE_FACING_REVERSAL9,
    HANDLER_ADVANCE_SQUAT9,
    HANDLER_ADVANCE_GROUND_MOVE43,
    HANDLER_ADVANCE_SLIP6,
    HANDLER_ADVANCE_SQUAT10,
    HANDLER_ADVANCE_GROUND_POUND3,
    HANDLER_ADVANCE_GROUND_MOVE44,
    HANDLER_ADVANCE_SPIN_JUMP4,
    HANDLER_ADVANCE_APPROACH_TARGET_POS_AND_FLAG,
    HANDLER_ADVANCE_SWIM9,
    HANDLER_ADVANCE_SWIM10,
    HANDLER_ADVANCE_SPIN_JUMP5,
    HANDLER_ADVANCE_GROUND_MOVE45,
    HANDLER_ADVANCE_SQUAT11,
    HANDLER_ADVANCE_ENTER_PIPE_DOWN,
    HANDLER_ADVANCE_APPROACH_TARGET_VERTICAL_ONLY,
    HANDLER_ADVANCE_SLIP7,
    HANDLER_ADVANCE_HANG3,
    HANDLER_ADVANCE_ANIMATION_ZERO_AND_SKIP_MOVEMENT2,
    HANDLER_ADVANCE_FALL25,
    HANDLER_ADVANCE_FALL26,
    HANDLER_ADVANCE_HANG4,
    HANDLER_ADVANCE_FALL27,
    HANDLER_ADVANCE_SHOOT_FLIGHT,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE11,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE12,
    HANDLER_ADVANCE_SHOOT_POSE,
    HANDLER_ADVANCE_SHOOT_POSE2,
    HANDLER_ADVANCE_SQUAT12,
    HANDLER_ADVANCE_PEA_PLANT_ENTRANCE,
    HANDLER_ADVANCE_GROUND_MOVE46,
    HANDLER_ADVANCE_SPIN_JUMP6,
    HANDLER_ADVANCE_FALL28,
    HANDLER_ADVANCE_EXIT_DOOR2,
    HANDLER_ADVANCE_EXIT_PIPE_RIGHT,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE13,
    HANDLER_ADVANCE_EXIT_PIPE_UP2,
    HANDLER_ADVANCE_GROUND_MOVE47,
    HANDLER_ADVANCE_EXIT_DOOR3,
    HANDLER_ADVANCE_EXIT_PIPE_LEFT,
    HANDLER_ADVANCE_DEATH_AFTER_POWER_CHANGE,
    HANDLER_ADVANCE_DEATH2,
    HANDLER_ADVANCE_DEATH_AT_FIXED_DEPTH2,
    HANDLER_ADVANCE_DEATH3,
    HANDLER_ADVANCE_BURIED,
    HANDLER_ADVANCE_BURIED_DAMAGE,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION5,
    HANDLER_ADVANCE_TREE_CLIMB,
    HANDLER_ADVANCE_GROUND_MOVE48,
    HANDLER_ADVANCE_PADDLE_CARRY,
    HANDLER_ADVANCE_KNOCK_BACK_HEAVY,
    HANDLER_ADVANCE_KNOCK_BACK_HEAVY2,
    HANDLER_ADVANCE_KNOCK_BACK_LIGHT4,
    HANDLER_ADVANCE_SWIM11,
    HANDLER_ADVANCE_KNOCK_BACK_LIGHT5,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE3,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION6,
    HANDLER_ADVANCE_GROUND_MOVE49,
    HANDLER_ADVANCE_ADD_PROJECTILE3,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION7,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION8,
    HANDLER_ADVANCE_SLIP8,
    HANDLER_ADVANCE_FALL29,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE4,
    HANDLER_ADVANCE_TREE_OR_ROPE_CLIMB2,
};

enum {
    HANDLER_ADVANCE_GROUND_MOVE50,
    HANDLER_ADVANCE_PLACE_AT_ENTRANCE3,
    HANDLER_ADVANCE_SWIM12,
    HANDLER_ADVANCE_FALL30,
    HANDLER_ADVANCE_GROUND_MOVE51,
    HANDLER_ADVANCE_DEATH4,
    HANDLER_ADVANCE_STOP_THEN_ENTRANCE_OR_END_LEVEL,
    HANDLER_ADVANCE_ENTER_DOOR,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE14,
    HANDLER_ADVANCE_GROUND_POUND4,
    HANDLER_ADVANCE_SLIP9,
    HANDLER_ADVANCE_SLIP10,
};

enum {
    HANDLER_ADVANCE_ANIMATION_ZERO_AND_SKIP_MOVEMENT3,
    HANDLER_ADVANCE_GROUND_POUND5,
    HANDLER_ADVANCE_FALL32,
    HANDLER_ADVANCE_MONKEY_START_AND_WAIT_RIGHT2,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE15,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE16,
    HANDLER_ADVANCE_BLUE_SHELL_SLIDE17,
    HANDLER_ADVANCE_BURIED2,
    HANDLER_ADVANCE_GROUND_MOVE52,
    HANDLER_ADVANCE_GOAL_JUMP_FACING_ZERO,
    HANDLER_ADVANCE_WALL_SLIDE,
    HANDLER_ADVANCE_GROUND_MOVE53,
    HANDLER_ADVANCE_GROUND_MOVE54,
    HANDLER_ADVANCE_EXIT_PIPE_LEFT2,
    HANDLER_ADVANCE_GROUND_MOVE55,
    HANDLER_ADVANCE_WALL_JUMP3,
    HANDLER_ADVANCE_WALL_JUMP4,
    HANDLER_ADVANCE_WALL_WALK5,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE5,
    HANDLER_ADVANCE_FACING_REVERSAL10,
    HANDLER_ADVANCE_TREE_CLIMB2,
    HANDLER_ADVANCE_SWIM13,
    HANDLER_ADVANCE_SLIP11,
    HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE6,
    HANDLER_ADVANCE_PLACE_AT_ENTRANCE4,
};

enum {
    HANDLER_ADVANCE_SLIP12,
    HANDLER_ADVANCE_SWIM14,
    HANDLER_ADVANCE_GROUND_MOVE56,
    HANDLER_ADVANCE_FALL33,
    HANDLER_ADVANCE_SWIM15,
    HANDLER_ADVANCE_FALL34,
    HANDLER_ADVANCE_SQUAT13,
    HANDLER_ADVANCE_GROUND_MOVE57,
    HANDLER_ADVANCE_SWIM16,
    HANDLER_ADVANCE_GROUND_MOVE58,
    HANDLER_ADVANCE_SWIM17,
    HANDLER_ADVANCE_GROUND_MOVE59,
    HANDLER_ADVANCE_SWIM18,
    HANDLER_ADVANCE_GROUND_MOVE60,
    HANDLER_ADVANCE_GUIDED_THEN_PREV_FUNC,
    HANDLER_ADVANCE_GROUND_MOVE61,
    HANDLER_ADVANCE_GROUND_MOVE62,
};

static inline BOOL HasContactOnBothSides(u32 contactFlags) {
    if ((contactFlags & TILE_CONTACT_SIDE_LEFT_MASK) != 0) {
        if ((contactFlags & TILE_CONTACT_SIDE_RIGHT_MASK) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

const s32 gHangAnimationSpeeds[32] = {
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1200, 0x1400, 0x1600, 0x1800,
    0x1a00, 0x1c00, 0x1e00, 0x2000, 0x2200, 0x2400, 0x2600, 0x2800, 0x2a00, 0x2c00, 0x2e00,
    0x3000, 0x3200, 0x3400, 0x3600, 0x3800, 0x3a00, 0x3c00, 0x3e00, 0x4000, 0x4200,
};
const BurstCircle gTimerDigitBurstCircles5[5] = {
    {0x3d000, -0x28000, 0x12}, {0xb1000, -0x3d000, 0xc},  {0xd8000, -0x20000, 0xa},
    {0x64000, -0x3d000, 0x12}, {0x8a000, -0x28000, 0x12},
};
BOOL GrowingPartQuadBar::AdvanceTimerBlinkAndRequestEnd(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    switch (step) {
        case -1:
            break;
        case 0:
            mCurrentFuncStep = step + 1;
            mTimer = 0xb4;
            break;
        default:
            if (DecrementWordUnlessZero((u32 *) &mTimer) == 0) {
                this->RequestEnd();
            }
            if (mTimer < 60) {
                if ((mTimer & 2) != 0) {
                    mVisible = 0;
                } else {
                    mVisible = 1;
                }
            }
            break;
    }
    return TRUE;
}

Process *CreateSlotPlayer(void) {
    return new SlotPlayer();
}

void SlotPlayer::StartAnm(s32 animationIndex, s32 blendFlag, s32 startFrameKind, s32 speed, u16 givenFrame) {
    mAnimationIndex = animationIndex;
    mAnimationStartFrameKind = startFrameKind;
    mAnimationBlendFlag = blendFlag;
    mAnimationSpeed = speed;
    StartAnimationRow *row = &gStartAnimationTable[mAnimationIndex];
    // PORT: AdvanceWallJump passes 0x40000000 as startFrameKind, so no case sets startFrame. The original then uses what
    // register r6 holds: 0xfb08 in every recorded wall jump, which shows the last frame of the animation at once.
    u16 startFrame = 0xfb08;
    switch (startFrameKind) {
        case 2:
            startFrame = givenFrame;
            break;
        case 1:
            startFrame = mCharacterModel.GetAnimationFrameIndex();
            break;
        case 0:
            if (mAnimationSpeed >= 0) {
                startFrame = 0;
            } else {
                startFrame = (u16) (mCharacterModel.GetAnimationFrameCount() - 1);
            }
            break;
    }
    s32 blendFrames = blendFlag == 1 ? row->mBlendFrameCount : 0;
    u8 tableSetIndex = mTableSetIndex;
    u32 fileId = row->mFileId;
    u32 entryIndex;
    switch (mAnimationIndex) {
        case PLAYER_ANIMATION_WAIT:
            entryIndex = gWaitAnimationFileEntries[tableSetIndex][0];
            fileId = gWaitAnimationFileEntries[tableSetIndex][1];
            break;
        case PLAYER_ANIMATION_WALK:
            switch (mPower) {
                case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                    entryIndex = 0x21;
                    fileId = 0x6e0;
                    break;
                default:
                    entryIndex = gWalkAnimationFileEntries[tableSetIndex][0];
                    fileId = gWalkAnimationFileEntries[tableSetIndex][1];
                    break;
            }
            break;
        case PLAYER_ANIMATION_RUN:
            switch (mPower) {
                case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                    entryIndex = 0x20;
                    fileId = 0x6e0;
                    break;
                default:
                    entryIndex = gRunAnimationFileEntries[tableSetIndex][0];
                    fileId = gRunAnimationFileEntries[tableSetIndex][1];
                    break;
            }
            break;
        case PLAYER_ANIMATION_B_DASH:
            switch (mPower) {
                case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                    entryIndex = 0x23;
                    fileId = 0x6e0;
                    break;
                default:
                    entryIndex = row->mEntryIndex;
                    break;
            }
            break;
        case PLAYER_ANIMATION_B_DASH_TWO:
            switch (mPower) {
                case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                    entryIndex = 0x22;
                    fileId = 0x6e0;
                    break;
                default:
                    entryIndex = row->mEntryIndex;
                    break;
            }
            break;
        case PLAYER_ANIMATION_JUMPED:
            if (mModelIndex == 1) {
                entryIndex = gJumpedAnimationFileEntries[tableSetIndex][0];
                fileId = gJumpedAnimationFileEntries[tableSetIndex][1];
            } else {
                entryIndex = row->mEntryIndex;
            }
            break;
        case PLAYER_ANIMATION_GOAL_PUTON_CAP:
            switch (mPower) {
                case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                    entryIndex = 0x24;
                    fileId = 0x6e0;
                    break;
                default:
                    entryIndex = row->mEntryIndex;
                    break;
            }
            break;
        default:
            entryIndex = row->mEntryIndex;
            break;
    }
    NNSG3dResFileHeader *file = FindSlotFileData(fileId);
    if (file != NULL) {
        void *entry = GetFileEntryByIndex(file, entryIndex);
        if (entry != NULL) {
            mCharacterModel.StartBodyAnimation((AnimationResource *) entry, blendFrames, row->mClampBits,
                                               mAnimationSpeed, startFrame);
        }
    }
    StartTexturePatternAnimation(row->mTexturePatternIndex);
    RefreshExtraModelKindByAnimation();
}

void SlotPlayer::RefreshExtraModelKindByAnimation() {
    switch (mAnimationIndex) {
        case PLAYER_ANIMATION_GOAL_PUTON_CAP:
            mCharacterModel.mDrawFlags |= CHARACTER_MODEL_DRAW_FLAG_CAP;
            mCharacterModel.mCapModel.StartKindAnimation(CAP_MODEL_KIND_GOAL_PUTON_CAP, mModelIndex, mPower);
            break;
        case PLAYER_ANIMATION_M_KISS:
            mCharacterModel.mDrawFlags |= CHARACTER_MODEL_DRAW_FLAG_CAP;
            mCharacterModel.mCapModel.StartKindAnimation(CAP_MODEL_KIND_KISS, mModelIndex, mPower);
            break;
        case PLAYER_ANIMATION_M_SHY:
            mCharacterModel.mDrawFlags |= CHARACTER_MODEL_DRAW_FLAG_CAP;
            mCharacterModel.mCapModel.StartKindAnimation(CAP_MODEL_KIND_SHY, mModelIndex, mPower);
            break;
        case PLAYER_ANIMATION_M_ESCORT:
            mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_CAP;
            mCharacterModel.mCapModel.StartKindAnimation(CAP_MODEL_KIND_ESCORT, mModelIndex, mPower);
            break;
        default:
            mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_CAP;
            break;
    }
}

void SlotPlayer::StartSecondAnimation(s32 tableIndex) {
    const SecondAnimationRow *row = &gSecondAnimationTable[tableIndex];
    SecondAnimationRow armsUp;  // PORT: coop, both arms straight up: those of a player who hangs from an edge
    if (tableIndex == 2) {
        armsUp.mFileId = gStartAnimationTable[PLAYER_ANIMATION_HANG_WAIT].mFileId;
        armsUp.mEntryIndex = gStartAnimationTable[PLAYER_ANIMATION_HANG_WAIT].mEntryIndex;
        armsUp.mClampBits = 0;
        row = &armsUp;
    }
    NNSG3dResFileHeader *file = FindSlotFileData(row->mFileId);
    if (file == NULL) {
        return;
    }
    void *entry = GetFileEntryByIndex(file, row->mEntryIndex);
    if (entry == NULL) {
        return;
    }
    mCharacterModel.StartOverlayAnimation((AnimationResource *) entry, row->mClampBits, 0, 0);
}

void SlotPlayer::AdvanceAnimation() {
    mCharacterModel.UpdateAnimations();
}

BOOL SlotPlayer::IsAnimationAtEnd() {
    return mCharacterModel.IsAnimationAtEnd();
}

void SlotPlayer::SetAnimationFrame(u16 frame) {
    mCharacterModel.SetAnimationFrameIndex(frame);
}

s32 SlotPlayer::GetAnimationFrame() {
    return mCharacterModel.GetAnimationFrameIndex();
}

void SlotPlayer::SetAnimationSpeed(s32 speed) {
    mAnimationSpeed = speed;
    mCharacterModel.SetAnimationSpeed(speed);
}

s32 SlotPlayer::GetAnimationSpeed() {
    return mCharacterModel.GetAnimationSpeed();
}

BOOL SlotPlayer::DoesAnimationReachFrame(s32 frame) {
    return mCharacterModel.DoesAnimationStepPassFrame(frame);
}

void SlotPlayer::StartTexturePatternAnimation(s32 animationIndex) {
    u8 tableSetIndex = mTableSetIndex;
    if (mTexturePatternAnimationIndex == animationIndex) {
        return;
    }
    mTexturePatternAnimationIndex = animationIndex;
    const TexturePatternRow *row = gTexturePatternRowsByCharacter[tableSetIndex] + mTexturePatternAnimationIndex;
    NNSG3dResFileHeader *file = FindSlotFileData(gTexturePatternFileIdByCharacter[tableSetIndex]);
    if (file == NULL) {
        return;
    }
    void *entry = GetFileEntryByIndex(file, row->mAnimationIndex);
    if (entry == NULL) {
        return;
    }
    mCharacterModel.StartPartAnimation((AnimationResource *) entry, row->mCounterFlags, row->mSpeedPerCall,
                                       row->mStartFrame);
}

void SlotPlayer::StartPowerChangeSound() {
    u32 soundId;
    if (mPowerChangeSoundOverride != 0) {
        mPowerChangeSoundOverride = 0;
        soundId = 0x166;
    } else if (mRequestedPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        soundId = gGiantPowerSoundIdByCharacter[mTableSetIndex];
    } else if (mRequestedPower == SLOT_PLAYER_STATE_POWER_TINY) {
        return;
    } else if (mRequestedPower == 0) {
        soundId = 0x16a;
    } else if (mRequestedPower == 1) {
        if (mPrevPower == 0 || mPrevPower == SLOT_PLAYER_STATE_POWER_TINY) {
            soundId = 0x163;
        } else {
            soundId = 0x16a;
        }
    } else {
        soundId = 0x163;
    }
    StartSoundStacked(soundId, &mPos);
}

void SlotPlayer::TransferAnimationToPowerModel() {
    TransferAnimationBetweenModels(mModelIndex, gPowerTable[mRequestedPower].mModelIndex);
}

void SlotPlayer::TransferAnimationBetweenModels(s32 fromModel, s32 toModel) {
    if (fromModel == toModel) {
        return;
    }
    mCharacterModel.MoveAnimationObjects(fromModel, toModel);
}

void SlotPlayer::FinishPowerChange() {
    mPowerChangeState = 0;
    RequestResumeOtherSlotObjects();
    mStatusFlags &= ~PLAYER_FLAG_DAMAGE_POWER_CHANGE;
    mExtraFlags &= ~PLAYER_FLAG_POWER_SCALING;
    RefreshCollidersByAnimation(2);
    RefreshSlopeFollowAndContactFlags(1);
}

void SlotPlayer::SkipEmitterAdvanceUnlessPowerChange() {
    if ((mStatusFlags & PLAYER_FLAG_DAMAGE_POWER_CHANGE) != 0) {
        return;
    }
    SkipNextEmitterAdvance();
}

BOOL SlotPlayer::StartPowerChange() {
    mUnk_ba8 = 7;
    mPrevPower = mPower;
    if (mRequestedPower != 7) {
        mPower = mRequestedPower;
    }
    StartPowerChangeSound();
    if (mRequestedPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        SaveAnimationAndStartPowerGrow();
        return TRUE;
    }
    if (mRequestedPower == 7) {
        mPowerChangeState = SLOT_PLAYER_POWER_CHANGE_STATE_TIMER;
        mRequestedPower = mPower;
        mPowerChangeTimer = SLOT_PLAYER_POWER_CHANGE_FRAMES;
        AddTransientForSlotToPool(17, &mPos, mOwnerSlot);
    } else if (mPrevPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        StartPowerScale();
    } else if (mPrevPower == SLOT_PLAYER_STATE_POWER_BLUE_SHELL) {
        if ((mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
            SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_GROUND_MOVE6), 0);
        }
        StartPowerModelChange();
    } else {
        StartPowerModelChange();
    }
    if (mRequestedPower == SLOT_PLAYER_STATE_POWER_TINY) {
        s32 verticalVelocityLimit = ComputeJumpSpeed();
        if (mVelocity.y > verticalVelocityLimit) {
            mVelocity.y = verticalVelocityLimit;
        }
        UnlinkObjectIfLinked();
        gSaveCache.mUnk_3c = 1;
    }
    return (gCourseSetupFlags & 0x10) != 0;
}

void SlotPlayer::StartPowerScale() {
    const PowerRow *powerRow;
    mPowerChangeState = SLOT_PLAYER_POWER_CHANGE_STATE_SCALE;
    SkipEmitterAdvanceUnlessPowerChange();
    mExtraFlags |= PLAYER_FLAG_POWER_SCALING;
    TransferAnimationToPowerModel();
    powerRow = &gPowerTable[mRequestedPower];
    powerRow = gPowerTable;
    powerRow += mRequestedPower;
    s32 scaleDistance = powerRow->mRecord->mScale - mPowerScale;
    mPowerScalePerCall = scaleDistance / 60;
    mPowerRecord = gPowerTable[mPower].mRecord;
    mPowerChangeTimer = SLOT_PLAYER_POWER_CHANGE_FRAMES;
}

void SlotPlayer::FinishPowerScale() {
    mPowerChangeState = mPowerChangeState + 1;
    mExtraFlags &= ~PLAYER_FLAG_POWER_SCALING;
    RefreshFromPowerTable();
    RefreshCollidersByAnimation(0);
    RefreshSlopeFollowAndContactFlags(1);
}

BOOL SlotPlayer::AdvancePowerScale() {
    if (mPowerChangeTimer != 0) {
        mPowerChangeTimer = mPowerChangeTimer - 1;
    }
    mPowerScale = mPowerScale + mPowerScalePerCall;
    if (mPowerScalePerCall < 0) {
        s32 lowerEnd = gPowerTable[mRequestedPower].mRecord->mScale;
        if (mPowerScale < lowerEnd) {
            mPowerScale = lowerEnd;
            FinishPowerScale();
        }
    } else if (mPowerScalePerCall > 0) {
        s32 upperEnd = gPowerTable[mRequestedPower].mRecord->mScale;
        if (mPowerScale > upperEnd) {
            mPowerScale = upperEnd;
            FinishPowerScale();
        }
    } else {
        FinishPowerScale();
    }
    s32 scaleValue = MUL_FIXED12_ROUNDED(mPowerScale, SLOT_PLAYER_MODEL_SCALE_FACTOR);
    mScale.x = scaleValue;
    mScale.y = scaleValue;
    mScale.z = scaleValue;
    RefreshCollidersByAnimation(0);
    RefreshSlopeFollowAndContactFlags(1);
    return TRUE;
}

BOOL SlotPlayer::AdvancePowerChangeTimer() {
    if (mPowerChangeTimer != 0) {
        mPowerChangeTimer = mPowerChangeTimer - 1;
    } else {
        FinishPowerChange();
        mSecondInvulnerableTimer = SLOT_PLAYER_POWER_CHANGE_SECOND_TIMER;
    }
    return TRUE;
}

void SlotPlayer::SaveAnimationAndStartPowerGrow() {
    mSavedAnimationIndex = mAnimationIndex;
    mSavedAnimationSpeed = GetAnimationSpeed();
    mSavedAnimationFrame = GetAnimationFrame();
    if ((mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) != 0 ||
        HasContactOnBothSides(mMainTileContact.mContactFlags) != 0) {
        StartPowerRevert(0);
        return;
    }
    mPowerChangeState = SLOT_PLAYER_POWER_CHANGE_STATE_GROW;
    mShellModelShown = 0;
    UnlinkObject();
    RefreshFromPowerTable();
    StartAnm(PLAYER_ANIMATION_SCALE_UP, 0, 0, 0x1000, 0);
    RefreshPosZFromRotationAngle();
    mMoveSpeed = 0;
    mTargetSpeed = 0;
    mRotation.mAngleX = 0;
    mVelocity.y = 0;
    mPowerChangeTimer = 0;
    mPowerScaleTarget = gPowerTable[mRequestedPower].mRecord->mScale;
    mPowerScalePerCall = (mPowerScaleTarget - mPowerScale) / 68;
    CreateManyEmittersAtBody();
    SetGaugeValue(mOwnerSlot, 0);
    gInvincibleTimers[mOwnerSlot] = 0;
    ClearInvincibleDrawFlag();
}

BOOL SlotPlayer::AdvancePowerGrow() {
    if ((mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) != 0 ||
        HasContactOnBothSides(mMainTileContact.mContactFlags) != 0) {
        StartPowerRevert(mCharacterModel.GetAnimationFrameIndexFixed());
        return TRUE;
    }
    mPowerScale = mPowerScale + mPowerScalePerCall;
    if (mPowerScale > mPowerScaleTarget) {
        mPowerScale = mPowerScaleTarget;
    }
    s32 scaleValue = MUL_FIXED12_ROUNDED(mPowerScale, SLOT_PLAYER_MODEL_SCALE_FACTOR);
    mScale.x = scaleValue;
    mScale.y = scaleValue;
    mScale.z = scaleValue;
    if (IsAnimationAtEnd() != 0) {
        RefreshCollidersByAnimation(2);
        gIsTileProbeBitsMasked = 1;
        mMainTileContact.RefreshPlayerContacts(this);
        gIsTileProbeBitsMasked = 0;
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) != 0 ||
            HasContactOnBothSides(mMainTileContact.mContactFlags) != 0) {
            StartPowerRevert(mCharacterModel.GetAnimationFrameIndexFixed());
            return TRUE;
        }
        AddScoreAboveSlotPlayer(4, mOwnerSlot);
        SetColorTimer(mOwnerSlot, 0x348);
        RequestSoundForCurrentSlot(3);
        FinishPowerChange();
        s32 funcArgument = 1;
        SetCurrentFunc(0, 0);
        SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_GROUND_MOVE2), (s32) &funcArgument);
        mSecondCollider.mParams.mHalfWidth = 0x12000;
        mSecondCollider.mParams.mHalfHeight = 0x34800;
        mSecondCollider.mParams.mOffsetX = 0;
        mSecondCollider.mParams.mOffsetY = 0x34800;
        mSecondCollider.ProbeTilesInRect(0x6502800, mFacing, mOwnerSlot, mGroup);
    } else {
        AdvanceAnimation();
    }
    return TRUE;
}

s32 SlotPlayer::RefreshPowerChangeScale() {
    s32 stepIndex;
    if (mPowerChangeTimer < 6) {
        stepIndex = 6;
    } else if (mPowerChangeTimer < 12) {
        stepIndex = 5;
    } else if (mPowerChangeTimer < 18) {
        stepIndex = 4;
    } else if (mPowerChangeTimer < 24) {
        stepIndex = 3;
    } else if (mPowerChangeTimer < 30) {
        stepIndex = 2;
    } else if (mPowerChangeTimer < 36) {
        stepIndex = 1;
    } else {
        stepIndex = 0;
    }
    s32 widthValue;
    if (mPower == 0 || mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        widthValue = 0x1000;
    } else {
        widthValue = 0x2000;
    }
    mPowerScale = 0x1000;
    s32 heightValue = gPowerChangeScaleRows[mPowerChangeKind][stepIndex];
    s32 widthScale = MUL_FIXED12_ROUNDED(widthValue, SLOT_PLAYER_MODEL_SCALE_FACTOR);
    s32 heightScale = MUL_FIXED12_ROUNDED(heightValue, SLOT_PLAYER_MODEL_SCALE_FACTOR);
    mScale.x = widthScale;
    mScale.y = heightScale;
    mScale.z = widthScale;
    if ((mActionFlags & PLAYER_FLAG_IN_MONKEY) != 0) {
        mModelVerticalOffset = gPowerChangeOffsetRows[mPowerChangeKind][stepIndex];
    } else {
        mModelVerticalOffset = 0;
    }
    return stepIndex;
}

void SlotPlayer::StartPowerModelChange() {
    mPowerChangeState = SLOT_PLAYER_POWER_CHANGE_STATE_MODEL;
    SkipEmitterAdvanceUnlessPowerChange();
    mPowerChangeTimer = SLOT_PLAYER_POWER_MODEL_CHANGE_FRAMES;
    TransferAnimationToPowerModel();
    RefreshFromPowerTable();
    StartPowerTimerByPower();
    if ((mActionFlags & PLAYER_FLAG_IN_MONKEY) != 0) {
        switch (mPower) {
            case SLOT_PLAYER_STATE_POWER_TINY:
                switch (mPrevPower) {
                    case 1:
                    case SLOT_PLAYER_STATE_POWER_PROJECTILE:
                    case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                        mPos.y += 0x15000;
                        break;
                    case 0:
                        mPos.y += 0xa000;
                        break;
                }
                break;
            case 0:
                switch (mPrevPower) {
                    case 1:
                    case SLOT_PLAYER_STATE_POWER_PROJECTILE:
                    case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                        mPos.y += 0xb000;
                        break;
                    case SLOT_PLAYER_STATE_POWER_TINY:
                        mPos.y -= 0xa000;
                        break;
                }
                break;
            case 1:
            case SLOT_PLAYER_STATE_POWER_PROJECTILE:
            case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                switch (mPrevPower) {
                    case SLOT_PLAYER_STATE_POWER_TINY:
                        mPos.y -= 0x15000;
                        break;
                    case 0:
                        mPos.y -= 0xb000;
                        break;
                }
                break;
        }
    }
    if (mPower == 0 || mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        TransferAnimationBetweenModels(mModelIndex, 1);
        mModelIndex = 1;
    } else {
        TransferAnimationBetweenModels(mModelIndex, 0);
        mModelIndex = 0;
    }
    mCharacterModel.mBodyIndex = mModelIndex;
    mDrawScaleYFactor = 0x1000;
    mDrawScaleXZFactor = mDrawScaleYFactor;
    switch (mPower) {
        case 0:
            mPowerChangeKind = mPrevPower == SLOT_PLAYER_STATE_POWER_TINY ? 2 : 1;
            break;
        case SLOT_PLAYER_STATE_POWER_TINY:
            mPowerChangeKind = mPrevPower == 0 ? 3 : 5;
            break;
        case 1:
        case SLOT_PLAYER_STATE_POWER_PROJECTILE:
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
            switch (mPrevPower) {
                case SLOT_PLAYER_STATE_POWER_TINY:
                    mPowerChangeKind = 4;
                    break;
                case 0:
                    mPowerChangeKind = 0;
                    break;
                default:
                    mPowerChangeKind = 6;
                    break;
            }
            break;
    }
    RefreshPowerChangeScale();
    mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_PLAYER_Y;
}

BOOL SlotPlayer::AdvancePowerModelChange() {
    if (mPowerChangeTimer == 0) {
        mShellModelShown = mPower == SLOT_PLAYER_STATE_POWER_BLUE_SHELL;
        const PowerRow *powerRow = &gPowerTable[mPower];
        TransferAnimationBetweenModels(mModelIndex, powerRow->mModelIndex);
        mModelIndex = powerRow->mModelIndex;
        mCharacterModel.mBodyIndex = mModelIndex;
        mPaletteRow = powerRow->mPaletteRow;
        mPowerScale = powerRow->mRecord->mScale;
        mModelVerticalOffset = 0;
        mPowerChangeState = SLOT_PLAYER_POWER_CHANGE_STATE_TIMER;
        s32 scaleValue = MUL_FIXED12_ROUNDED(mPowerScale, SLOT_PLAYER_MODEL_SCALE_FACTOR);
        mScale.x = scaleValue;
        mScale.y = scaleValue;
        mScale.z = scaleValue;
    } else {
        mPowerChangeTimer = mPowerChangeTimer - 1;
        s32 stepIndex = RefreshPowerChangeScale();
        switch (mPower) {
            case SLOT_PLAYER_STATE_POWER_PROJECTILE:
                if (mPrevPower == SLOT_PLAYER_STATE_POWER_BLUE_SHELL) {
                    mShellModelShown = (stepIndex & 1) != 0;
                }
                {
                    s32 flagValue;
                    switch (stepIndex & 1) {
                        default:
                            flagValue = 0;
                            break;
                        case 0:
                            flagValue = 1;
                            break;
                    }
                    mPaletteRow = flagValue;
                }
                break;
            case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                if (mPrevPower == SLOT_PLAYER_STATE_POWER_PROJECTILE) {
                    mPaletteRow = (stepIndex & 1) != 0;
                }
                mShellModelShown = (stepIndex & 1) == 0;
                break;
            default:
                switch (mPrevPower) {
                    case SLOT_PLAYER_STATE_POWER_PROJECTILE:
                        mPaletteRow = (stepIndex & 1) != 0;
                        break;
                    case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                        mShellModelShown = (stepIndex & 1) != 0;
                        break;
                }
                break;
        }
    }
    return TRUE;
}

void SlotPlayer::StartPowerRevert(u32 fixedFrame) {
    mPowerChangeState = SLOT_PLAYER_POWER_CHANGE_STATE_REVERT;
    mExtraFlags |= PLAYER_FLAG_POWER_SCALING;
    StartAnm(PLAYER_ANIMATION_SCALE_UP, 0, 0, -0x1000, (fixedFrame >> 12) & 0xffff);
    mPowerScaleTarget = gPowerTable[mPrevPower].mRecord->mScale;
    s32 absoluteStep = mPowerScalePerCall;
    if (absoluteStep < 0) {
        absoluteStep = -absoluteStep;
    }
    mPowerScalePerCall = absoluteStep;
    if (mPowerScalePerCall == 0) {
        mPowerScalePerCall = 0x1000;
    }
    if (gInvincibleTimers[mOwnerSlot] <= 60) {
        ClearOwnSoundRequest();
    } else {
        RequestSoundForCurrentSlot(2);
    }
    mPower = mPrevPower;
    mRequestedPower = mPower;
    StopSoundId(gGiantPowerSoundIdByCharacter[mTableSetIndex]);
}

BOOL SlotPlayer::AdvancePowerRevert() {
    mPowerScale = mPowerScale - mPowerScalePerCall;
    if (mPowerScale < mPowerScaleTarget) {
        mPowerScale = mPowerScaleTarget;
    }
    s32 scaleValue = MUL_FIXED12_ROUNDED(mPowerScale, SLOT_PLAYER_MODEL_SCALE_FACTOR);
    mScale.x = scaleValue;
    mScale.y = scaleValue;
    mScale.z = scaleValue;
    if (IsAnimationAtEnd() != 0 && mPowerScale == mPowerScaleTarget) {
        FinishPowerChange();
        SetSlotPowerAndStartBoxState(mOwnerSlot, 5);
        RefreshFromPowerTable();
        RefreshColliderFromPowerTable();
        RefreshCollidersByAnimation(2);
        RefreshSlopeFollowAndContactFlags(1);
        mShellModelShown = mPower == SLOT_PLAYER_STATE_POWER_BLUE_SHELL;
        SetColorTimer(mOwnerSlot, 0);
        if ((mActionFlags & PLAYER_FLAG_IN_MONKEY) != 0) {
            StartAnm(mSavedAnimationIndex, 0, 0, mSavedAnimationSpeed, mSavedAnimationFrame);
        } else {
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
            s32 funcArgument = 1;
            SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &funcArgument);
        }
    } else {
        AdvanceAnimation();
    }
    return TRUE;
}

static inline BOOL IsSameValueForPowerChange(s32 value, s32 expected) {
    return value == expected;
}

BOOL SlotPlayer::AdvancePowerChange() {
    if (mPowerChangeState == 0) {
        if (IsSameValueForPowerChange(mKind, SLOT_PLAYER_KIND_DEATH)) {
            mRequestedPower = mPower;
        }
        if (mPower != mRequestedPower) {
            mPowerChangeState++;
            RequestPauseOtherSlotObjects();
        }
    }
    switch (mPowerChangeState) {
        case 0:
            break;
        case SLOT_PLAYER_POWER_CHANGE_STATE_START:
            if (StartPowerChange() != 0) {
                return TRUE;
            }
            break;
        case SLOT_PLAYER_POWER_CHANGE_STATE_SCALE:
            if (AdvancePowerScale() != 0) {
                SkipEmitterAdvanceUnlessPowerChange();
                if ((gCourseSetupFlags & 0x10) != 0) {
                    return TRUE;
                }
            }
            break;
        case SLOT_PLAYER_POWER_CHANGE_STATE_TIMER:
            if (AdvancePowerChangeTimer() != 0) {
                if ((gCourseSetupFlags & 0x10) != 0) {
                    return TRUE;
                }
            }
            break;
        case SLOT_PLAYER_POWER_CHANGE_STATE_GROW:
            if (AdvancePowerGrow() != 0) {
                return TRUE;
            }
            break;
        case SLOT_PLAYER_POWER_CHANGE_STATE_MODEL:
            if (AdvancePowerModelChange() != 0) {
                SkipEmitterAdvanceUnlessPowerChange();
                if ((gCourseSetupFlags & 0x10) != 0) {
                    return TRUE;
                }
            }
            break;
        case SLOT_PLAYER_POWER_CHANGE_STATE_REVERT:
            if (AdvancePowerRevert() != 0) {
                return TRUE;
            }
            break;
        default:
            FinishPowerChange();
            break;
    }
    return FALSE;
}

void SlotPlayer::SwitchPowerAtOnce(s32 power) {
    mRequestedPower = power;
    mPrevPower = mPower;
    mPower = mRequestedPower;
    if (mModelIndex != gPowerTable[mRequestedPower].mModelIndex) {
        mCharacterModel.MoveAnimationObjects(mModelIndex, gPowerTable[mRequestedPower].mModelIndex);
    }
    RefreshFromPowerTable();
    mPowerScale = mPowerRecord->mScale;
    s32 scaleValue = MUL_FIXED12_ROUNDED(mPowerScale, SLOT_PLAYER_MODEL_SCALE_FACTOR);
    mScale.x = scaleValue;
    mScale.y = scaleValue;
    mScale.z = scaleValue;
    StartPowerTimerByPower();
    mShellModelShown = mPower == SLOT_PLAYER_STATE_POWER_BLUE_SHELL;
    mDrawScaleXZFactor = mPowerRecord->mDrawScaleXZFactor;
    mDrawScaleYFactor = mPowerRecord->mDrawScaleYFactor;
    StartPowerChangeSound();
}

void SlotPlayer::StartExitPipeUp() {
    s32 funcArgument = 0;
    SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &funcArgument);
    SetActionFunc(HandlerForGroup1(HANDLER_ADVANCE_EXIT_PIPE_UP), 0);
}

void SlotPlayer::StartExitPipeDown() {
    s32 funcArgument = 0;
    SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &funcArgument);
    SetActionFunc(HandlerForGroup1(HANDLER_ADVANCE_EXIT_PIPE_DOWN), 0);
}

inline SlotPlayerFn SlotPlayer::HandlerForGroup1(s32 use) {
    return use == HANDLER_ADVANCE_GROUND_MOVE9                      ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_EXIT_PIPE_UP                    ? &SlotPlayer::AdvanceExitPipeUp
           : use == HANDLER_ADVANCE_ADD_PROJECTILE                  ? &SlotPlayer::AdvanceAddProjectile
           : use == HANDLER_ADVANCE_GROUND_MOVE8                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_MONKEY                          ? &SlotPlayer::AdvanceMonkey
           : use == HANDLER_ADVANCE_FALL6                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_SQUAT                           ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_SWIM                            ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_GROUND_MOVE7                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SLOPE_ROTATION                  ? &SlotPlayer::AdvanceSlopeRotation
           : use == HANDLER_ADVANCE_EXIT_PIPE_DOWN                  ? &SlotPlayer::AdvanceExitPipeDown
           : use == HANDLER_ADVANCE_GROUND_MOVE6                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GOAL_JUMP_FACING_AIM            ? &SlotPlayer::AdvanceGoalJumpFacingAim
           : use == HANDLER_ADVANCE_GUIDED_THEN_SPIN_JUMP           ? &SlotPlayer::AdvanceGuidedThenSpinJump
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE                ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_FALL5                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_FALL4                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_FALL3                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_ENTRANCE_RISE                   ? &SlotPlayer::AdvanceEntranceRise
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION ? &SlotPlayer::AdvanceNetOrPeaPlantWaitAnimation
           : use == HANDLER_ADVANCE_GOAL_JUMP_THEN_SURPRISE         ? &SlotPlayer::AdvanceGoalJumpThenSurprise
           : use == HANDLER_ADVANCE_GROUND_MOVE5                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE4                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_FALL2                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_KNOCK_BACK                      ? &SlotPlayer::AdvanceKnockBack
           : use == HANDLER_ADVANCE_SQUAT_STOOP_THEN_RISE           ? &SlotPlayer::AdvanceSquatStoopThenRise
           : use == HANDLER_ADVANCE_PLACE_AT_ENTRANCE               ? &SlotPlayer::AdvancePlaceAtEntrance
           : use == HANDLER_ADVANCE_KNOCK_BACK_LIGHT                ? &SlotPlayer::AdvanceKnockBackLight
           : use == HANDLER_ADVANCE_FALL                            ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_DEATH_AT_FIXED_DEPTH            ? &SlotPlayer::AdvanceDeathAtFixedDepth
           : use == HANDLER_ADVANCE_CARRY_START                     ? &SlotPlayer::AdvanceCarryStart
           : use == HANDLER_ADVANCE_GROUND_MOVE3                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE                     ? &SlotPlayer::AdvanceGroundMove
                                                                    : &SlotPlayer::AdvanceGroundMove;
}
void SlotPlayer::StartExitPipeLeft() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_GROUND_MOVE47), (s32) &funcArgument);
    SetActionFunc(HandlerForGroup14(HANDLER_ADVANCE_EXIT_PIPE_LEFT2), 0);
}

void SlotPlayer::StartExitPipeRight() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_GROUND_MOVE59), (s32) &funcArgument);
    SetActionFunc(&SlotPlayer::AdvanceExitPipeRight, 0);
}

const u32 gRandomEmitterIdRows[3][5] = {
    {0x47, 0x48, 0x49, 0x4a, 0x4b}, {0x42, 0x43, 0x44, 0x45, 0x46}, {0x3d, 0x3e, 0x3f, 0x40, 0x41}};
const BurstCircle gTimerDigitBurstCircles9[9] = {
    {0x3d000, -0x28000, 0xe}, {0xb7000, -0x3d000, 0xa}, {0x5b000, -0x3d000, 0xe},
    {0xa2000, -0x1e000, 0xe}, {0x2c000, -0x49000, 0xe}, {0xb7000, -0x3d000, 0xa},
    {0x6f000, -0x1e000, 0xe}, {0x89000, -0x3d000, 0xe}, {0xd4000, -0x22000, 0xa},
};
const s32 gPowerChangeScaleRows[7][7] = {
    {0x1600, 0x1300, 0x1900, 0x1600, 0x1c00, 0x1900, 0x2000}, {0x1600, 0x1800, 0x1400, 0x1600, 0x1200, 0x1400, 0x1000},
    {0xd80, 0xc00, 0xf00, 0xd80, 0x1080, 0xf00, 0x1200},      {0xf00, 0x1080, 0xd80, 0xf00, 0xc00, 0xd80, 0xa00},
    {0x12cc, 0xe66, 0x1732, 0x12cc, 0x1b98, 0x1732, 0x2000},  {0x1500, 0x1880, 0x1180, 0x1500, 0xe00, 0x1180, 0xa00},
    {0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000}};
const u32 gCenterTransientOffsetXTable[16] = {
    0,          0x8000,  0xfffe0000, 0x10000, 0x18000,    0xfffe8000, 0x20000, 0xffff0000,
    0xffff8000, 0x20000, 0x10000,    0x18000, 0xfffe8000, 0xfffe0000, 0,       0x10000,
};
void SlotPlayer::StartExitPipeUpShort() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_GROUND_MOVE23), (s32) &funcArgument);
    SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_EXIT_PIPE_UP2), 2);
}

void SlotPlayer::StartExitPipeDownShort() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_GROUND_MOVE22), (s32) &funcArgument);
    SetActionFunc(HandlerForGroup9(HANDLER_ADVANCE_EXIT_PIPE_DOWN2), 2);
}

void SlotPlayer::StartExitPipeLeftShort() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_GROUND_MOVE57), (s32) &funcArgument);
    SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_EXIT_PIPE_LEFT), 2);
}

void SlotPlayer::StartExitPipeRightShort() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_GROUND_MOVE21), (s32) &funcArgument);
    SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_EXIT_PIPE_RIGHT), 2);
}

void SlotPlayer::StartExitFirstDoor() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_GROUND_MOVE20), (s32) &funcArgument);
    SetActionFunc(HandlerForGroup9(HANDLER_ADVANCE_EXIT_DOOR), 0);
}

void SlotPlayer::StartExitWithoutDoor() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_GROUND_MOVE19), (s32) &funcArgument);
    SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_EXIT_DOOR2), 1);
}

void SlotPlayer::StartExitSecondDoor() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_GROUND_MOVE53), (s32) &funcArgument);
    SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_EXIT_DOOR3), 2);
}

void SlotPlayer::StartEntranceBehindLayer() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE33), (s32) &funcArgument);
    SetActionFunc(&SlotPlayer::AdvanceEntranceBehindLayer, 0);
}

const BurstCircle gTimerDigitBurstCircles3[3] = {
    {0x3d000, -0x28000, 0x14},
    {0xcd000, -0x1c000, 0xa},
    {0x84000, -0x43000, 0x14},
};
const s32 gSurfaceRippleAmplitudeIndices[8] = {
    1, 2, 2, 3, 0, 2, 2, 2,
};
void SlotPlayer::StartEntranceRise() {
    SetActionFunc(HandlerForGroup1(HANDLER_ADVANCE_ENTRANCE_RISE), 0);
}

void SlotPlayer::StartPeaPlantEntrance() {
    SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_PEA_PLANT_ENTRANCE), 0);
}

void SlotPlayer::StartGoalJumpSurpriseOrFacingZero(s32 selector) {
    if (coop_scene_player(this) != this) return ((SlotPlayer *) coop_scene_player(this))->StartGoalJumpSurpriseOrFacingZero(selector);  // PORT: coop
    s32 funcArgument = 1;
    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_GROUND_MOVE46), (s32) &funcArgument);
    if (selector != 0) {
        SetActionFunc(HandlerForGroup1(HANDLER_ADVANCE_GOAL_JUMP_THEN_SURPRISE), 0);
    } else {
        SetActionFunc(HandlerForGroup14(HANDLER_ADVANCE_GOAL_JUMP_FACING_ZERO), 0);
    }
}

void StartDefaultActionWithGroundMove(SlotPlayer *object) {
    if (coop_scene_over(object)) return;  // PORT: coop, everybody who waited goes on
    s32 funcArgument = 1;
    object->SetCurrentFunc(0, 0);
    object->SetCurrentFunc(SlotPlayer::HandlerForGroup15(HANDLER_ADVANCE_GROUND_MOVE58), (s32) &funcArgument);
    object->SetActionFunc(&SlotPlayer::AdvanceDefaultAction, 0);
}

void SlotPlayer::StartGoalJumpFacingAim() {
    if (coop_scene_player(this) != this) return ((SlotPlayer *) coop_scene_player(this))->StartGoalJumpFacingAim();  // PORT: coop
    s32 funcArgument = 1;
    SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_GROUND_MOVE9), (s32) &funcArgument);
    SetActionFunc(HandlerForGroup1(HANDLER_ADVANCE_GOAL_JUMP_FACING_AIM), 0);
}

void SlotPlayer::StartBlockedWithAnimation(s32 actionArgument) {
    SetActionFunc(&SlotPlayer::AdvanceBlockedWithAnimation, (s32) &actionArgument);
}

void SlotPlayer::EnterDefaultActionUnlessAlready() {
    if (IsDefaultActionCurrent(this)) {
        return;
    }
    mActionFlags &= ~PLAYER_FLAG_INPUT_CLEARED;
    mActionFlags &= ~PLAYER_FLAG_STOP_REQUESTED;
    mActionFlags &= ~PLAYER_FLAG_STOP_REACHED;
    SetActionFunc(&SlotPlayer::AdvanceDefaultAction, 0);
    RefreshSlopeFollowAndContactFlags(0);
}

void StartShootFlightAction(SlotPlayer *object, ShootLaunch *actionArgument) {
    s32 funcArgument = 0;
    object->SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &funcArgument);
    object->SetActionFunc(&SlotPlayer::AdvanceShootFlightAction, (s32) actionArgument);
}

void SlotPlayer::StartStoppedFacing() {
    s32 funcArgument = 0;
    SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &funcArgument);
    SetActionFunc(&SlotPlayer::AdvanceStoppedFacing, 0);
}

void SlotPlayer::StartStoppedAnimation() {
    s32 funcArgument = 0;
    SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &funcArgument);
    SetActionFunc(&SlotPlayer::AdvanceStoppedAnimation, 0);
}

void SlotPlayer::StartApproachPointAction() {
    s32 funcArgument = 0;
    SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &funcArgument);
    SetActionFunc(&SlotPlayer::AdvanceApproachPointAction, 0);
}

void SlotPlayer::StartBlockedThenStoreShapeIndex() {
    SetActionFunc(&SlotPlayer::AdvanceBlockedThenStoreShapeIndex, 0);
}

void SlotPlayer::StartActionOnOtherSlots() {
    for (s32 slotIndex = 0; slotIndex < 2; slotIndex++) {
        SlotPlayer *otherObject = gObjectBySlot[slotIndex];
        if (otherObject != NULL && mOwnerSlot != otherObject->mOwnerSlot) {
            otherObject->StartBlockedThenStoreShapeIndex();
        }
    }
}

void SlotPlayer::RefreshSurfaceAndCopyPrevFlags() {
    RefreshSurfaceFlags();
    mPrevContactFlags = mContactFlags;
    mPrevSurfaceFlags = mSurfaceFlags;
    mPrevTopTileValue = mTopTileValue;
}

void SlotPlayer::StartDefaultActionAtDepthZero() {
    mPos.z = 0;
    SetCurrentFunc(0, 0);
    s32 funcArgument = 0;
    SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &funcArgument);
    SetActionFunc(&SlotPlayer::AdvanceDefaultAction, 0);
    RefreshSlopeFollowAndContactFlags(0);
}

void SlotPlayer::StartDefaultActionAndJump() {
    SlotPlayer *object = this;
    object->RefreshSlopeFollowAndContactFlags(0);
    object->mPos.z = 0;
    object->SetCurrentFunc(0, 0);
    object->SetActionFunc(&SlotPlayer::AdvanceDefaultAction, 0);
    object->TryJumpWithSpeed(0, 0, 1, 1, 0);
}

void SlotPlayer::StartDefaultActionAndFall() {
    RefreshSlopeFollowAndContactFlags(0);
    mPos.z = 0;
    SetCurrentFunc(0, 0);
    SetActionFunc(&SlotPlayer::AdvanceDefaultAction, 0);
    SetCurrentFunc(&SlotPlayer::AdvanceFall, 0);
}

void SlotPlayer::StartDefaultThenNetOrPeaPlantMove() {
    RefreshSlopeFollowAndContactFlags(0);
    mPos.z = 0;
    SetCurrentFunc(0, 0);
    SetActionFunc(&SlotPlayer::AdvanceDefaultAction, 0);
    SetCurrentFunc(&SlotPlayer::AdvanceNetOrPeaPlantMove, 1);
}

BOOL SlotPlayer::SetActionFunc(SlotPlayerFn newFunc, s32 funcArgument) {
    if (mActionFunc != newFunc) {
        if (mActionFunc != 0) {
            mActionFuncStep = -1;
            (this->*mActionFunc)(funcArgument);
        }
        BlockActions();
        mActionFunc = newFunc;
        mActionFuncStep = 0;
        (this->*mActionFunc)(funcArgument);
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceActionFuncOrDefault(s32 funcArgument) {
    if (mActionFunc == 0) {
        SetActionFunc(&SlotPlayer::AdvanceDefaultAction, 0);
    }
    return (this->*mActionFunc)(funcArgument);
}

BOOL SlotPlayer::TryStartBlockedThenRoundBanner() {
    if ((mStatusFlags & PLAYER_FLAG_ROUND_WON) == 0) {
        return FALSE;
    }
    UnlinkObjectIfLinked();
    SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, 0);
    SetActionFunc(&SlotPlayer::AdvanceBlockedThenCreateRoundBanner, 0);
    return TRUE;
}

BOOL SlotPlayer::TryStartBlockedWithoutAnimation() {
    if ((mExtraFlags & PLAYER_FLAG_ROUND_LOST) == 0) {
        return FALSE;
    }
    SetActionFunc(&SlotPlayer::AdvanceBlockedWithoutAnimation, 0);
    return TRUE;
}

void SlotPlayer::ResetColorsAndRequestPowerChange() {
    u16 firstColor = gMaterialDiffuse;
    gColorTimers[mOwnerSlot] = 0;
    mDiffuseColor.mChannels[0] = (firstColor & 0x1f) << 8;
    mDiffuseColor.mChannels[1] = ((firstColor & 0x3e0) >> 5) << 8;
    mDiffuseColor.mChannels[2] = ((firstColor & 0x7c00) >> 10) << 8;
    mDiffuseColor.mTargetChannels[0] = -1;
    mDiffuseColor.mTargetChannels[1] = -1;
    mDiffuseColor.mTargetChannels[2] = -1;
    u16 secondColor = gMaterialAmbient;
    mAmbientColor.mChannels[0] = (secondColor & 0x1f) << 8;
    mAmbientColor.mChannels[1] = ((secondColor & 0x3e0) >> 5) << 8;
    mAmbientColor.mChannels[2] = ((secondColor & 0x7c00) >> 10) << 8;
    mAmbientColor.mTargetChannels[0] = -1;
    mAmbientColor.mTargetChannels[1] = -1;
    mAmbientColor.mTargetChannels[2] = -1;
    TryRequestPower(1);
    AdvancePowerChange();
}

static inline BOOL IsSameValueForDefaultAction(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL IsNonZeroForDefaultAction(s32 value) {
    return value != 0;
}

static inline s8 IsNonZeroByteForDefaultAction(s8 value) {
    return value != 0;
}

BOOL SlotPlayer::AdvanceDefaultAction(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            mDefaultActionDelayTimer = SLOT_PLAYER_DEFAULT_ACTION_DELAY_FRAMES;
            mDefaultActionTimer = SLOT_PLAYER_DEFAULT_ACTION_FRAMES;
            UnblockActions();
            RequestResumeOtherSlotObjects();
            mActionFlags &= ~PLAYER_FLAG_HIDDEN;
            UnblockExecuteAndSetUnblockedFlag();
            break;
        case -1:
            mRideId = 0;
            mStatusFlags &= ~PLAYER_FLAG_HORIZONTAL_INPUT_CLEARED;
            break;
        default:
            DecrementByteUnlessZero(&mDefaultActionTimer);
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                if (IsRightKeyDownWrapper() != 0) {
                    mRightKeyFrames++;
                    if (mRightKeyFrames > SLOT_PLAYER_HORIZONTAL_KEY_FRAMES_LIMIT) {
                        mRightKeyFrames = SLOT_PLAYER_HORIZONTAL_KEY_FRAMES_LIMIT;
                    }
                } else {
                    mRightKeyFrames = 0;
                }
                if (IsLeftKeyDownWrapper() != 0) {
                    mLeftKeyFrames++;
                    if (mLeftKeyFrames > SLOT_PLAYER_HORIZONTAL_KEY_FRAMES_LIMIT) {
                        mLeftKeyFrames = SLOT_PLAYER_HORIZONTAL_KEY_FRAMES_LIMIT;
                    }
                } else {
                    mLeftKeyFrames = 0;
                }
            }
            if (mDefaultActionDelayTimer != 0) {
                mDefaultActionDelayTimer--;
            } else {
                if (mActionsBlocked != 0) {
                    return FALSE;
                }
                if (TryStartTimeUp() != 0) {
                    return TRUE;
                }
                if (IsNonZeroForDefaultAction(gLinkSessionKind)) {
                    if (TryStartBlockedThenRoundBanner() != 0) {
                        return TRUE;
                    }
                    if (TryStartBlockedWithoutAnimation() != 0) {
                        return TRUE;
                    }
                }
                if (IsNonZeroByteForDefaultAction(mPowerChangeState) != 0 ||
                    IsSameValueForDefaultAction(mKind, SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK) ||
                    IsSameValueForDefaultAction(mKind, SLOT_PLAYER_KIND_GUIDED)) {
                    return FALSE;
                }
                u32 flagBits = mMotionFlags;
                if ((flagBits & PLAYER_FLAG_GOAL_POLE_GRABBED) != 0) {
                    UnlinkObjectIfLinked();
                    SetActionFunc(&SlotPlayer::AdvanceGoalPole, 0);
                    return TRUE;
                }
                if ((flagBits & PLAYER_FLAG_POWER_CHANGE_SURPRISE) != 0) {
                    u32 contactFlags = mContactFlags;
                    if ((contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 &&
                        (contactFlags & SLOT_PLAYER_CONTACT_SINK_DRIFT_MASK) == 0 && mPendingDamage == 0) {
                        SetActionFunc(&SlotPlayer::AdvanceJrCrearPowerChangeSurprise, 0);
                        return TRUE;
                    }
                    return FALSE;
                }
                if ((mStatusFlags & PLAYER_FLAG_START_BOSS_KEY_GET) != 0) {
                    mActionFlags |= PLAYER_FLAG_INPUT_CLEARED;
                    mMoveSpeed = 0;
                    mTargetSpeed = 0;
                    if (mVelocity.y > 0) {
                        mVelocity.y = 0;
                    }
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0) {
                        return FALSE;
                    }
                    SetActionFunc(&SlotPlayer::AdvanceBossKeyGetEscortShyKiss, 0);
                    return TRUE;
                }
                if (IsFreeForApproach() != 0) {
                    if (IsDownKeyDownForApproachWrapper() != 0) {
                        mPipeEntranceResult = mMainTileContact.ProbePipeEntranceBelow(&mTargetPos);
                        switch (mPipeEntranceResult & SLOT_PLAYER_PIPE_RESULT_ENTRY_MASK) {
                            case SLOT_PLAYER_PIPE_RESULT_ENTRY_BY_ID:
                                SetActionFunc(&SlotPlayer::AdvanceEnterPipeDown, 0);
                                return TRUE;
                            case SLOT_PLAYER_PIPE_RESULT_ALONG_PATH:
                                SetActionFunc(&SlotPlayer::AdvanceEnterPipeDownAlongPath, 0);
                                return TRUE;
                        }
                    }
                    if (IsUpKeyDownWrapper() != 0) {
                        mPipeEntranceResult = mMainTileContact.ProbePipeEntranceAbove(&mTargetPos);
                        switch (mPipeEntranceResult & SLOT_PLAYER_PIPE_RESULT_ENTRY_MASK) {
                            case SLOT_PLAYER_PIPE_RESULT_ENTRY_BY_ID:
                                SetActionFunc(&SlotPlayer::AdvanceEnterPipeUp, 0);
                                return TRUE;
                            case SLOT_PLAYER_PIPE_RESULT_ALONG_PATH:
                                SetActionFunc(&SlotPlayer::AdvanceEnterPipeUpAlongPath, 0);
                                return TRUE;
                        }
                    }
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        if (mRightKeyFrames >= SLOT_PLAYER_HORIZONTAL_KEY_FRAMES_LIMIT && mFacing == FACING_RIGHT) {
                            mPipeEntranceResult = mMainTileContact.ProbePipeEntranceSide(&mTargetPos, mFacing);
                            switch (mPipeEntranceResult & SLOT_PLAYER_PIPE_RESULT_ENTRY_MASK) {
                                case SLOT_PLAYER_PIPE_RESULT_ENTRY_BY_ID:
                                    SetActionFunc(&SlotPlayer::AdvanceEnterPipeRight, 0);
                                    return TRUE;
                                case SLOT_PLAYER_PIPE_RESULT_ALONG_PATH:
                                    SetActionFunc(&SlotPlayer::AdvanceEnterPipeRightAlongPath, 0);
                                    return TRUE;
                            }
                        }
                        if (mLeftKeyFrames >= SLOT_PLAYER_HORIZONTAL_KEY_FRAMES_LIMIT && mFacing == FACING_LEFT) {
                            mPipeEntranceResult = mMainTileContact.ProbePipeEntranceSide(&mTargetPos, mFacing);
                            switch (mPipeEntranceResult & SLOT_PLAYER_PIPE_RESULT_ENTRY_MASK) {
                                case SLOT_PLAYER_PIPE_RESULT_ENTRY_BY_ID:
                                    SetActionFunc(&SlotPlayer::AdvanceEnterPipeLeft, 0);
                                    return TRUE;
                                case SLOT_PLAYER_PIPE_RESULT_ALONG_PATH:
                                    SetActionFunc(&SlotPlayer::AdvanceEnterPipeLeftAlongPath, 0);
                                    return TRUE;
                            }
                        }
                        if (IsUpKeyDownWithoutHorizontal() != 0 &&
                            (mPrevContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 &&
                            (mPos.y & 0xf000) == 0) {
                            u32 doorEntrance = mMainTileContact.ProbeDoorEntrance(&mTargetPos);
                            mTargetPos.y &= -0x1000;
                            if ((mStatusFlags & PLAYER_FLAG_NO_DOOR_ENTRY) == 0 && doorEntrance != 0) {
                                SetActionFunc(&SlotPlayer::AdvanceEnterDoor, doorEntrance - 1);
                                return TRUE;
                            }
                        }
                    }
                }
            }
            break;
    }
    return FALSE;
}

void SlotPlayer::StartExitPipeByCode(u16 code) {
    s32 funcArgument = 0;
    SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, (s32) &funcArgument);
    switch (code) {
        case SLOT_PLAYER_EXIT_PIPE_CODE_DOWN:
            SetActionFunc(&SlotPlayer::AdvanceExitPipeDown, 1);
            break;
        case SLOT_PLAYER_EXIT_PIPE_CODE_RIGHT:
            SetActionFunc(&SlotPlayer::AdvanceExitPipeRight, 1);
            break;
        case SLOT_PLAYER_EXIT_PIPE_CODE_UP:
            SetActionFunc(&SlotPlayer::AdvanceExitPipeUp, 1);
            break;
        case SLOT_PLAYER_EXIT_PIPE_CODE_LEFT:
        default:
            SetActionFunc(&SlotPlayer::AdvanceExitPipeLeft, 1);
            break;
    }
}

const BurstCircle gTimerDigitBurstCircles8[8] = {
    {0x3d000, -0x28000, 0x10}, {0xb1000, -0x36000, 0xc},  {0x47000, -0x50000, 0x10}, {0xd8000, -0x21000, 0xc},
    {0x8a000, -0x4b000, 0x10}, {0x8a000, -0x1e000, 0x10}, {0x64000, -0x37000, 0x10}, {0xd8000, -0x21000, 0xc},
};
const PowerBoundsSet gPowerBoundsSetRows1256 = {{
    {0x304001, -0x5000, 0x4000, 0},
    {0x2700005, -0x2000, 0x1000, 0x1b000},
    {0x300009, 0x4000, 0x13000, 0x8000},
    {0x300009, 0x10000, 0x1000, 0x2000},
    {0x304001, -0x5000, 0x4000, 0},
    {0x2700005, -0x2000, 0x1000, 0x10000},
    {0x300009, 0x4000, 0xb000, 0x8000},
    {0x300009, 0xc000, 0x1000, 0x2000},
    {0x304001, -0x5000, 0x4000, 0},
    {0x2700005, -0x2000, 0x1000, 0x1000},
    {0x300009, -0x4000, -0x13000, 0x8000},
    {0x300009, 0x10000, 0x1000, 0x2000},
    {0x304001, -0x5000, 0x4000, 0},
    {0x2700005, -0x2000, 0x1000, 0x1b000},
    {0x300009, 0x4000, 0x13000, 0x8000},
    {0x300009, 0x10000, 0x1000, 0x2000},
}};
StartAnimationRow gStartAnimationTable[148] = {
    {0x6e4, 0x1, 0x0, 0xa, 0x0},         {0x6e4, 0x2, 0x0, 0x5, 0x0},         {0x6e4, 0x0, 0x0, 0x5, 0x0},
    {0x6e2, 0x3, 0x0, 0x5, 0x0},         {0x6e2, 0x4, 0x0, 0x5, 0x0},         {0x6e2, 0x9, 0x40000000, 0xa, 0x0},
    {0x6e2, 0xa, 0x40000000, 0xa, 0x0},  {0x6e2, 0xb, 0x40000000, 0xa, 0x0},  {0x6e2, 0x0, 0x40000000, 0xa, 0x0},
    {0x6e2, 0x1, 0x40000000, 0xa, 0x0},  {0x6e2, 0x2, 0x40000000, 0xa, 0x0},  {0x6e2, 0xc, 0x40000000, 0xa, 0x0},
    {0x6e2, 0xf, 0x40000000, 0xa, 0x0},  {0x6e2, 0x10, 0x40000000, 0xa, 0x0}, {0x6e2, 0x8, 0x40000000, 0xa, 0x0},
    {0x6e2, 0x6, 0x40000000, 0xa, 0x0},  {0x6e2, 0x7, 0x40000000, 0xa, 0x0},  {0x6e2, 0xe, 0x40000000, 0xa, 0x0},
    {0x6e2, 0x5, 0x40000000, 0x0, 0x0},  {0x6e2, 0x11, 0x40000000, 0xa, 0x5}, {0x6e6, 0x0, 0x0, 0xa, 0x0},
    {0x6e2, 0x12, 0x40000000, 0xa, 0x0}, {0x6e6, 0x1, 0x40000000, 0xa, 0x0},  {0x6e6, 0x2, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x3, 0x40000000, 0xa, 0x0},  {0x6e6, 0x4, 0x40000000, 0xa, 0x0},  {0x6e2, 0x18, 0x40000000, 0xa, 0x0},
    {0x6e2, 0x18, 0x0, 0xa, 0x0},        {0x6e2, 0x13, 0x40000000, 0xa, 0x0}, {0x6e2, 0x14, 0x0, 0xa, 0x0},
    {0x6e2, 0x15, 0x0, 0xa, 0x0},        {0x6e2, 0x17, 0x40000000, 0xa, 0x0}, {0x6e2, 0xd, 0x40000000, 0xa, 0x0},
    {0x6e2, 0x19, 0x40000000, 0xa, 0x0}, {0x6e2, 0x1a, 0x40000000, 0xa, 0x0}, {0x6e6, 0x39, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x3a, 0x0, 0xa, 0x0},        {0x6e6, 0x3b, 0x40000000, 0xa, 0x0}, {0x6e6, 0x3c, 0x0, 0xa, 0x0},
    {0x6e6, 0x3d, 0x40000000, 0xa, 0x0}, {0x6e6, 0x3e, 0x40000000, 0xa, 0x0}, {0x6e6, 0x5, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x6, 0x0, 0xa, 0x0},         {0x6e6, 0x7, 0x0, 0xa, 0x0},         {0x6e6, 0x8, 0x0, 0xa, 0x0},
    {0x6e2, 0x1b, 0x40000000, 0xa, 0x5}, {0x6e2, 0x1c, 0x0, 0xa, 0x0},        {0x6e2, 0x1d, 0x40000000, 0xa, 0x0},
    {0x6e2, 0x1e, 0x40000000, 0xa, 0x0}, {0x6e6, 0x9, 0x40000000, 0xa, 0x0},  {0x6e6, 0xa, 0x0, 0xa, 0x0},
    {0x6e6, 0xb, 0x0, 0xa, 0x0},         {0x6e6, 0xc, 0x40000000, 0xa, 0x0},  {0x6e6, 0xd, 0x40000000, 0xa, 0x0},
    {0x6e6, 0xe, 0x0, 0xa, 0x2},         {0x6e2, 0x1f, 0x40000000, 0xa, 0x0}, {0x6e6, 0x3f, 0x0, 0xa, 0x0},
    {0x6e6, 0x41, 0x40000000, 0xa, 0x0}, {0x6e6, 0x40, 0x40000000, 0xa, 0x0}, {0x6e2, 0x20, 0x40000000, 0xa, 0x0},
    {0x6e2, 0x21, 0x40000000, 0xa, 0x0}, {0x6e2, 0x22, 0x0, 0xa, 0x0},        {0x6e6, 0xf, 0x0, 0xa, 0x2},
    {0x6e6, 0x10, 0x40000000, 0xa, 0x2}, {0x6e6, 0x11, 0x0, 0xa, 0x0},        {0x6e0, 0x0, 0x0, 0xa, 0x0},
    {0x6e0, 0x5, 0x40000000, 0xa, 0x0},  {0x6e0, 0x4, 0x40000000, 0xa, 0x0},  {0x6e0, 0x3, 0x40000000, 0xa, 0x0},
    {0x6e0, 0x1, 0x40000000, 0xa, 0x0},  {0x6e0, 0x2, 0x40000000, 0xa, 0x0},  {0x6e6, 0x12, 0x0, 0xa, 0x0},
    {0x6e6, 0x13, 0x0, 0xa, 0x0},        {0x6e6, 0x14, 0x0, 0xa, 0x0},        {0x6e6, 0x15, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x16, 0x40000000, 0xa, 0x0}, {0x6e6, 0x17, 0x0, 0xa, 0x0},        {0x6e6, 0x18, 0x0, 0xa, 0x0},
    {0x6e6, 0x19, 0x0, 0xa, 0x0},        {0x6e6, 0x1a, 0x40000000, 0xa, 0x0}, {0x6e0, 0x6, 0x0, 0xa, 0x0},
    {0x6e0, 0x7, 0x40000000, 0xa, 0x0},  {0x6e0, 0x8, 0x40000000, 0xa, 0x0},  {0x6e0, 0x9, 0x40000000, 0xa, 0x0},
    {0x6e0, 0xb, 0x40000000, 0xa, 0x0},  {0x6e0, 0xc, 0x40000000, 0xa, 0x0},  {0x6e0, 0xd, 0x40000000, 0xa, 0x0},
    {0x6e0, 0xe, 0x40000000, 0xa, 0x0},  {0x6e0, 0xf, 0x40000000, 0xa, 0x0},  {0x6e0, 0x10, 0x40000000, 0xa, 0x0},
    {0x6e0, 0x11, 0x40000000, 0xa, 0x0}, {0x6e0, 0x12, 0x40000000, 0xa, 0x0}, {0x6e0, 0xa, 0x40000000, 0xa, 0x0},
    {0x6e0, 0x13, 0x0, 0xa, 0x0},        {0x6e0, 0x14, 0x40000000, 0xa, 0x0}, {0x6e0, 0x15, 0x0, 0xa, 0x0},
    {0x6e6, 0x1b, 0x40000000, 0xa, 0x0}, {0x6e6, 0x1c, 0x40000000, 0xa, 0x7}, {0x6e0, 0x16, 0x0, 0x5, 0x0},
    {0x6e6, 0x1d, 0x40000000, 0xa, 0x0}, {0x6e6, 0x1e, 0x40000000, 0xa, 0x0}, {0x6e0, 0x17, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x1f, 0x0, 0xa, 0x0},        {0x6e6, 0x20, 0x40000000, 0xa, 0x0}, {0x6e0, 0x1a, 0x0, 0xa, 0x0},
    {0x6e0, 0x18, 0x40000000, 0xa, 0x0}, {0x6e0, 0x19, 0x0, 0xa, 0x0},        {0x6e0, 0x1b, 0x40000000, 0xa, 0x0},
    {0x6e0, 0x1c, 0x40000000, 0xa, 0x0}, {0x6e0, 0x1d, 0x40000000, 0xa, 0x0}, {0x6e0, 0x1e, 0x40000000, 0xa, 0x0},
    {0x6e0, 0x1f, 0x0, 0xa, 0x0},        {0x6e6, 0x21, 0x0, 0xa, 0x0},        {0x6e6, 0x22, 0x0, 0xa, 0x0},
    {0x6e6, 0x23, 0x0, 0xa, 0x0},        {0x6e6, 0x24, 0x40000000, 0xa, 0x0}, {0x6e6, 0x25, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x26, 0x0, 0xa, 0x0},        {0x6e6, 0x27, 0x40000000, 0xa, 0x0}, {0x6e6, 0x28, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x29, 0x40000000, 0xa, 0x0}, {0x6e6, 0x2a, 0x40000000, 0xa, 0x0}, {0x6e6, 0x42, 0x0, 0xa, 0x0},
    {0x6e6, 0x43, 0x0, 0xa, 0x0},        {0x6e6, 0x2b, 0x0, 0xa, 0x0},        {0x6e6, 0x2c, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x2d, 0x40000000, 0xa, 0x0}, {0x6e6, 0x2e, 0x40000000, 0xa, 0x0}, {0x6e0, 0x25, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x44, 0x40000000, 0xa, 0x0}, {0x6e6, 0x2f, 0x0, 0xa, 0x0},        {0x6e0, 0x26, 0x0, 0x5, 0x0},
    {0x6e6, 0x30, 0x40000000, 0xa, 0x0}, {0x6e6, 0x31, 0x0, 0xa, 0x0},        {0x6e6, 0x32, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x33, 0x40000000, 0xa, 0x0}, {0x6e6, 0x34, 0x40000000, 0xa, 0x8}, {0x6e6, 0x35, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x36, 0x40000000, 0xa, 0x0}, {0x6e6, 0x37, 0x40000000, 0xa, 0x6}, {0x6e6, 0x38, 0x0, 0xa, 0x0},
    {0x6e6, 0x45, 0x40000000, 0xa, 0x0}, {0x6e6, 0x46, 0x0, 0xa, 0x0},        {0x6e6, 0x47, 0x40000000, 0xa, 0x0},
    {0x6e6, 0x48, 0x0, 0xa, 0x0},        {0x6e6, 0x49, 0x40000000, 0xa, 0x0}, {0x6e6, 0x4a, 0x0, 0xa, 0x0},
    {0x6e6, 0x4b, 0x40000000, 0xa, 0x0},
};
s32 gJumpStage1And2EndAnimationTable[5] = {0xa, 0xa, 0xa, 0xa, 0xa};
const u32 gJumpStartAnimationTable[7][2] = {{5, 0x800},    {0x51, 0x800}, {0x52, 0x800}, {0x53, 0x800},
                                            {0x5c, 0x800}, {0x58, 0x800}, {0x76, 0x800}};
const PowerRow gPowerTable[7] = {
    {&gPowerRecordRow0, &gPowerBoundsSetRow0, &gPowerBoundsRectRow0, 1, 0},
    {&gPowerRecordRows1256, &gPowerBoundsSetRows1256, &gPowerBoundsRectRows1256, 0, 0},
    {&gPowerRecordRows1256, &gPowerBoundsSetRows1256, &gPowerBoundsRectRows1256, 0, 1},
    {&gPowerRecordRow3, &gPowerBoundsSetRow3, &gPowerBoundsRectRow3, 0, 0},
    {&gPowerRecordRow4, &gPowerBoundsSetRow4, &gPowerBoundsRectRow4, 1, 0},
    {&gPowerRecordRows1256, &gPowerBoundsSetRows1256, &gPowerBoundsRectRows1256, 0, 0},
    {&gPowerRecordRows1256, &gPowerBoundsSetRows1256, &gPowerBoundsRectRows1256, 0, 0},
};
const PowerBoundsSet gPowerBoundsSetRow3 = {{
    {0x4306001, -0x11000, 0x10000, 0},
    {0x16703005, -0x11000, 0x10000, 0x69000},
    {0x16302009, 0x6000, 0x64000, 0x14000},
    {0x300009, 0x4000, 0x64000, 0x1c000},
    {0x4302001, -0x11000, 0x10000, 0},
    {0x16707005, -0x11000, 0x10000, 0x34000},
    {0x16302009, 0x6000, 0x30000, 0x14000},
    {0x300009, 0x4000, 0x30000, 0x1c000},
    {0x4306001, -0x11000, 0x10000, 0},
    {0x16703005, -0x11000, 0x10000, 0x1000},
    {0x16302009, -0x4000, -0x64000, 0x14000},
    {0x300009, 0x4000, 0x30000, 0x1c000},
    {0x4302001, -0x11000, 0x10000, 0x10000},
    {0x16706005, -0x11000, 0x10000, 0x59000},
    {0x16303009, 0x14000, 0x54000, 0x14000},
    {0x300009, 0x14000, 0x54000, 0x1c000},
}};
const u32 gCenterTransientOffsetYTable[16] = {
    0,          0x10000,    0xfffe0000, 0x30000, 0xffff0000, 0xfffd0000, 0x20000, 0x40000,
    0xfffc0000, 0xfffe0000, 0x10000,    0x30000, 0xfffd0000, 0xffff0000, 0x20000, 0x40000,
};
BOOL SlotPlayer::AdvanceEnterPipeDown(s32 funcArgument) {
    SkipEmitterAdvanceUnlessPowerChange();
    if (mActionFuncStep == -1) {
    } else if (mActionFuncStep == 0) {
        mActionFuncStep++;
        if ((mPipeEntranceResult & SLOT_PLAYER_PIPE_RESULT_TINY) != 0) {
            mTargetRangeHalfWidth = 0;
        } else {
            mTargetRangeHalfWidth = SLOT_PLAYER_PIPE_ENTER_HALF_WIDTH;
        }
        StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
        mCharacterModel.mBlendRatio = 0x1000;
        SetAnimationFrame(0);
        mMoveSpeed = 0;
        mTargetSpeed = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mPos.z = SLOT_PLAYER_PIPE_POS_Z;
        mRotation.mAngleX = 0;
        mRotation.mAngleY = ComputeFacingAngle(mFacing);
        StartSoundStacked(0x16a, &mPos);
        BlockActions();
        RequestPauseOtherSlotObjects();
        gScrollCatchUpRequested[mOwnerSlot] = 1;
    } else if (mActionFuncStep == SLOT_PLAYER_PIPE_DOWN_STEP_APPROACH_X) {
        if (ApproachTargetPosXWithinRange(0x1000, mTargetRangeHalfWidth) != 0) {
            mActionFuncStep++;
        }
    } else {
        if (ApproachTargetPosYWithOffset(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL, -0x2000) != 0) {
            StartEntranceOrEndLevel(3);
        }
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceEnterPipeDownAlongPath(s32 kind) {
    SkipEmitterAdvanceUnlessPowerChange();
    if (mActionFuncStep == -1) {
    } else if (mActionFuncStep == 0) {
        mActionFuncStep++;
        if ((mPipeEntranceResult & SLOT_PLAYER_PIPE_RESULT_TINY) != 0) {
            mTargetRangeHalfWidth = 0;
        } else {
            mTargetRangeHalfWidth = SLOT_PLAYER_PIPE_ENTER_HALF_WIDTH;
        }
        StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
        mCharacterModel.mBlendRatio = 0x1000;
        SetAnimationFrame(0);
        mMoveSpeed = 0;
        mTargetSpeed = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mPos.z = SLOT_PLAYER_PIPE_POS_Z;
        mRotation.mAngleX = 0;
        mRotation.mAngleY = ComputeFacingAngle(mFacing);
        StartSoundStacked(0x16a, &mPos);
        BlockActions();
        RequestPauseOtherSlotObjects();
        gCourseSceneFlags |= COURSE_SCENE_FLAG_UNBLOCK_PENDING;
        switch (kind) {
            case 1:
                mTargetHeightOffset = -0x12000;
                break;
            default:
                mTargetHeightOffset = -0x22000;
                break;
        }
    } else {
        switch (mActionFuncStep) {
            case SLOT_PLAYER_PIPE_DOWN_STEP_APPROACH_X:
                if (ApproachTargetPosXWithinRange(0x1000, mTargetRangeHalfWidth) != 0) {
                    mActionFuncStep++;
                }
                break;
            case SLOT_PLAYER_PIPE_DOWN_STEP_APPROACH_Y:
                if (ApproachTargetPosYWithOffset(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL, mTargetHeightOffset) != 0) {
                    mActionFuncStep++;
                    StartMoveToFirstPathPoint();
                    mActionFlags |= PLAYER_FLAG_HIDDEN;
                }
                break;
            case SLOT_PLAYER_PIPE_DOWN_STEP_FOLLOW_PATH: {
                u16 code;
                if (FollowPath(&code) != 0) {
                    mActionFlags &= ~PLAYER_FLAG_HIDDEN;
                    StartExitPipeByCode(code);
                    return TRUE;
                }
                break;
            }
        }
    }
    return TRUE;
}

void SlotPlayer::SetupExitPipeUp() {
    mActionFlags &= ~PLAYER_FLAG_HIDDEN;
    mStatusFlags |= PLAYER_FLAG_NO_SLOT_CONTACT;
    mPos.z = SLOT_PLAYER_PIPE_POS_Z;
    mPos.y -= 0x2000;
}

BOOL SlotPlayer::AdvanceExitPipeUp(s32 kind) {
    s32 kind2TargetY;
    s32 kind3TargetY;
    u32 otherKindTargetY;
    s32 kind1TargetY;
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
            switch (kind) {
                case 3: {
                    mUnk_b68 = 0;
                    s32 kind3PosY = mPos.y;
                    s32 kind3PosZ = mPos.z;
                    s32 kind3PosX = mPos.x;
                    kind3TargetY = kind3PosY + 0x10000;
                    mTargetPos.x = kind3PosX;
                    mTargetPos.y = kind3TargetY;
                    mTargetPos.z = kind3PosZ;
                    mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
                    break;
                }

                case SLOT_PLAYER_EXIT_PIPE_ARG_SHORT: {
                    mUnk_b68 = 0;
                    s32 kind2PosY = mPos.y;
                    s32 kind2PosZ = mPos.z;
                    s32 kind2PosX = mPos.x;
                    kind2TargetY = kind2PosY + 0x10000;
                    mTargetPos.x = kind2PosX;
                    mTargetPos.y = kind2TargetY;
                    mTargetPos.z = kind2PosZ;
                    mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
                    break;
                }

                case SLOT_PLAYER_EXIT_PIPE_ARG_LONG: {
                    mUnk_b68 = 0;
                    s32 kind1PosY = mPos.y;
                    s32 kind1PosZ = mPos.z;
                    s32 kind1PosX = mPos.x;
                    kind1TargetY = kind1PosY + 0x20000;
                    mTargetPos.x = kind1PosX;
                    mTargetPos.y = kind1TargetY;
                    mTargetPos.z = kind1PosZ;
                    mInvulnerableTimer = 0;
                    break;
                }

                default: {
                    mUnk_b68 = 0;
                    s32 otherKindPosY = mPos.y;
                    s32 otherKindPosZ = mPos.z;
                    s32 otherKindPosX = mPos.x;
                    otherKindTargetY = otherKindPosY + 0x20000;
                    mTargetPos.x = otherKindPosX;
                    mTargetPos.y = otherKindTargetY;
                    mTargetPos.z = otherKindPosZ;
                    mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
                    break;
                }
            }

            SetupExitPipeUp();
            BlockActions();
            break;

        case -1:
            gTileMapView->StartScrollCatchUp(mOwnerSlot);
            mStatusFlags &= ~PLAYER_FLAG_TINY_OUTSIDE_WATER;
            mExtraFlags |= PLAYER_FLAG_NO_INVULNERABLE_BLINK;
            RefreshSurfaceAndCopyPrevFlags();
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                mStatusFlags &= ~0x80000;
            }
            break;

        default:
            if (mActionFuncStep == SLOT_PLAYER_EXIT_PIPE_STEP_SOUND) {
                StartSoundStacked(0x16a, &mPos);
                mActionFuncStep++;
            }
            if (DecrementSignedHalfwordUnlessZero(&mUnk_b68) == 0) {
                if (ApproachTargetPosYWithOffset(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL, 0) != 0) {
                    StartDefaultActionAtDepthZero();
                }
            }
            break;
    }

    return TRUE;
}

static inline BOOL IsPlayerBlueShell(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_BLUE_SHELL;
}

BOOL SlotPlayer::AdvanceEnterPipeUp(s32 funcArgument) {
    SkipEmitterAdvanceUnlessPowerChange();
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            if ((mPipeEntranceResult & SLOT_PLAYER_PIPE_RESULT_TINY) != 0) {
                mTargetRangeHalfWidth = 0;
            } else {
                mTargetRangeHalfWidth = SLOT_PLAYER_PIPE_ENTER_HALF_WIDTH;
            }
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
            mCharacterModel.mBlendRatio = 0x1000;
            SetAnimationFrame(0);
            mPos.z = SLOT_PLAYER_PIPE_POS_Z;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mRotation.mAngleX = 0;
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            StartSoundStacked(0x16a, &mPos);
            BlockActions();
            RequestPauseOtherSlotObjects();
            gScrollCatchUpRequested[mOwnerSlot] = 1;
            break;
        case -1:
            break;
        default:
            switch (mActionFuncStep) {
                case SLOT_PLAYER_PIPE_UP_STEP_APPROACH_X:
                    if (ApproachTargetPosXWithinRange(0x1000, mTargetRangeHalfWidth) != 0) {
                        mActionFuncStep++;
                    }
                    break;
                default:
                    if (ApproachTargetPosYWithOffset(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL, 0x2000) != 0) {
                        StartEntranceOrEndLevel(4);
                    }
                    break;
            }
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceEnterPipeUpAlongPath(s32 funcArgument) {
    SkipEmitterAdvanceUnlessPowerChange();
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            if ((mPipeEntranceResult & SLOT_PLAYER_PIPE_RESULT_TINY) != 0) {
                mTargetRangeHalfWidth = 0;
            } else {
                mTargetRangeHalfWidth = SLOT_PLAYER_PIPE_ENTER_HALF_WIDTH;
            }
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
            mCharacterModel.mBlendRatio = 0x1000;
            SetAnimationFrame(0);
            mPos.z = SLOT_PLAYER_PIPE_POS_Z;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mRotation.mAngleX = 0;
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            StartSoundStacked(0x16a, &mPos);
            BlockActions();
            RequestPauseOtherSlotObjects();
            gCourseSceneFlags |= 0x2000;
            break;
        case -1:
            break;
        default:
            switch (mActionFuncStep) {
                case SLOT_PLAYER_PIPE_UP_STEP_APPROACH_X:
                    if (ApproachTargetPosXWithinRange(0x1000, mTargetRangeHalfWidth) != 0) {
                        mActionFuncStep++;
                    }
                    break;
                case SLOT_PLAYER_PIPE_UP_STEP_APPROACH_Y:
                    if (ApproachTargetPosYWithOffset(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL, 0) != 0) {
                        mActionFuncStep++;
                        StartMoveToFirstPathPoint();
                        mActionFlags |= PLAYER_FLAG_HIDDEN;
                    }
                    break;
                case SLOT_PLAYER_PIPE_UP_STEP_FOLLOW_PATH: {
                    u16 code;
                    if (FollowPath(&code) != 0) {
                        mActionFlags &= ~PLAYER_FLAG_HIDDEN;
                        StartExitPipeByCode(code);
                        return TRUE;
                    }
                    break;
                }
            }
            break;
    }
    return TRUE;
}

void SlotPlayer::SetupExitPipeDown() {
    mActionFlags &= ~PLAYER_FLAG_HIDDEN;
    mStatusFlags |= PLAYER_FLAG_NO_SLOT_CONTACT;
    mPos.y += 0x2000;
    mPos.z = SLOT_PLAYER_PIPE_POS_Z;
}

BOOL SlotPlayer::AdvanceExitPipeDown(s32 kind) {
    switch (mActionFuncStep) {
        case 0: {
            mActionFuncStep++;
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
            if (kind == 1) {
                mUnk_b68 = 0;
                mInvulnerableTimer = 0;
            } else {
                mUnk_b68 = 0;
                mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
            }
            s32 verticalOffset;
            switch (mPower) {
                case 0:
                    verticalOffset = 0x14000;
                    break;

                case SLOT_PLAYER_STATE_POWER_TINY:
                    verticalOffset = 0xc000;
                    break;

                default:
                    verticalOffset = mPowerRecord->mHeight;
                    break;
            }

            s32 positionHorizontal = mPos.x;
            s32 positionDepth = mPos.z;
            s32 lowerVertical = mPos.y - verticalOffset;
            mTargetPos.x = positionHorizontal;
            mTargetPos.y = lowerVertical;
            mTargetPos.z = positionDepth;
            SetupExitPipeDown();
            BlockActions();
            break;
        }

        case -1:
            gTileMapView->StartScrollCatchUp(mOwnerSlot);
            mStatusFlags &= ~PLAYER_FLAG_TINY_OUTSIDE_WATER;
            mExtraFlags |= PLAYER_FLAG_NO_INVULNERABLE_BLINK;
            RefreshSurfaceAndCopyPrevFlags();
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                mStatusFlags &= ~0x80000;
            }
            break;

        default:
            if (mActionFuncStep == SLOT_PLAYER_EXIT_PIPE_STEP_SOUND) {
                StartSoundStacked(0x16a, &mPos);
                mActionFuncStep++;
            }
            if (DecrementSignedHalfwordUnlessZero(&mUnk_b68) == 0) {
                if (ApproachTargetPosYWithOffset(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL, 0) != 0) {
                    StartDefaultActionAtDepthZero();
                }
            }
            break;
    }

    return TRUE;
}

BOOL SlotPlayer::AdvanceEnterPipeRight(s32 funcArgument) {
    SkipEmitterAdvanceUnlessPowerChange();
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            if (IsPlayerBlueShell(this)) {
                StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
                mModelVerticalOffset = 0x1000;
            } else {
                StartAnm(PLAYER_ANIMATION_LOW_WALK, 0, 0, 0x1000, 0);
            }
            SetAnimationFrame(0);
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mPos.z = SLOT_PLAYER_PIPE_POS_Z;
            mRotation.mAngleX = 0;
            StartSoundStacked(0x16a, &mPos);
            BlockActions();
            RequestPauseOtherSlotObjects();
            gScrollCatchUpRequested[mOwnerSlot] = 1;
            break;
        case -1:
            mModelVerticalOffset = 0;
            break;
        default:
            if (AdvanceFacingAngleToward(ComputeFacingAngle(mFacing), 10) == 0) {
                AdvanceAnimation();
                if (ApproachTargetPosX(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL) != 0) {
                    StartEntranceOrEndLevel(5);
                }
            }
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceEnterPipeRightAlongPath(s32 funcArgument) {
    SkipEmitterAdvanceUnlessPowerChange();
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            if (IsPlayerBlueShell(this)) {
                StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
                mModelVerticalOffset = 0x1000;
            } else {
                StartAnm(PLAYER_ANIMATION_LOW_WALK, 0, 0, 0x1000, 0);
            }
            SetAnimationFrame(0);
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mPos.z = SLOT_PLAYER_PIPE_POS_Z;
            mRotation.mAngleX = 0;
            StartSoundStacked(0x16a, &mPos);
            BlockActions();
            RequestPauseOtherSlotObjects();
            gCourseSceneFlags |= 0x2000;
            break;
        case -1:
            mModelVerticalOffset = 0;
            break;
        default:
            switch (mActionFuncStep) {
                case SLOT_PLAYER_PIPE_RIGHT_STEP_APPROACH_X:
                    if (AdvanceFacingAngleToward(ComputeFacingAngle(mFacing), 10) == 0) {
                        AdvanceAnimation();
                        if (ApproachTargetPosX(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL) != 0) {
                            StartMoveToFirstPathPoint();
                            mActionFlags |= PLAYER_FLAG_HIDDEN;
                            mActionFuncStep++;
                        }
                    }
                    break;
                case SLOT_PLAYER_PIPE_RIGHT_STEP_FOLLOW_PATH: {
                    u16 code;
                    if (FollowPath(&code) != 0) {
                        mActionFlags &= ~PLAYER_FLAG_HIDDEN;
                        StartExitPipeByCode(code);
                        return TRUE;
                    }
                    break;
                }
            }
            break;
    }
    return TRUE;
}

void SlotPlayer::SetupExitPipeLeft() {
    mActionFlags &= ~PLAYER_FLAG_HIDDEN;
    mStatusFlags |= PLAYER_FLAG_NO_SLOT_CONTACT;
    mFacing = FACING_LEFT;
    mRotation.mAngleY = ComputeFacingAngle(mFacing);
    mPos.z = SLOT_PLAYER_PIPE_POS_Z;
}

BOOL SlotPlayer::AdvanceExitPipeLeft(s32 kind) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            if (IsPlayerBlueShell(this)) {
                StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
                mModelVerticalOffset = 0x1000;
            } else {
                StartAnm(PLAYER_ANIMATION_LOW_WALK, 0, 0, 0x1000, 0);
            }
            switch (kind) {
                case 3: {
                    s32 kind3TargetX = mPos.x - 0xc000;
                    s32 kind3PosZ = mPos.z;
                    s32 kind3PosY = mPos.y;
                    mTargetPos.x = kind3TargetX;
                    mTargetPos.y = kind3PosY;
                    mTargetPos.z = kind3PosZ;
                    mUnk_b68 = 0;
                    mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
                    break;
                }
                case SLOT_PLAYER_EXIT_PIPE_ARG_SHORT: {
                    s32 kind2TargetX = mPos.x - 0xc000;
                    s32 kind2PosZ = mPos.z;
                    s32 kind2PosY = mPos.y;
                    mTargetPos.x = kind2TargetX;
                    mTargetPos.y = kind2PosY;
                    mTargetPos.z = kind2PosZ;
                    mUnk_b68 = 0;
                    mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
                    break;
                }
                case SLOT_PLAYER_EXIT_PIPE_ARG_LONG: {
                    s32 kind1TargetX = mPos.x - 0x18000;
                    s32 kind1PosZ = mPos.z;
                    s32 kind1PosY = mPos.y;
                    mTargetPos.x = kind1TargetX;
                    mTargetPos.y = kind1PosY;
                    mTargetPos.z = kind1PosZ;
                    mUnk_b68 = 0;
                    mInvulnerableTimer = 0;
                    break;
                }
                default: {
                    s32 otherKindTargetX = mPos.x - 0x18000;
                    s32 otherKindPosZ = mPos.z;
                    s32 otherKindPosY = mPos.y;
                    mTargetPos.x = otherKindTargetX;
                    mTargetPos.y = otherKindPosY;
                    mTargetPos.z = otherKindPosZ;
                    mUnk_b68 = 0;
                    mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
                    break;
                }
            }
            SetupExitPipeLeft();
            BlockActions();
            break;
        case -1:
            gTileMapView->StartScrollCatchUp(mOwnerSlot);
            mStatusFlags &= ~PLAYER_FLAG_TINY_OUTSIDE_WATER;
            mExtraFlags |= PLAYER_FLAG_NO_INVULNERABLE_BLINK;
            RefreshSurfaceAndCopyPrevFlags();
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                mStatusFlags &= ~0x80000;
            }
            mModelVerticalOffset = 0;
            break;
        default:
            if (mActionFuncStep == SLOT_PLAYER_EXIT_PIPE_STEP_SOUND) {
                StartSoundStacked(0x16a, &mPos);
                mActionFuncStep++;
            }
            if (DecrementSignedHalfwordUnlessZero(&mUnk_b68) == 0) {
                AdvanceAnimation();
                if (ApproachTargetPosX(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL) != 0) {
                    StartDefaultActionAtDepthZero();
                }
            }
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceEnterPipeLeft(s32 funcArgument) {
    SkipEmitterAdvanceUnlessPowerChange();
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            if (IsPlayerBlueShell(this)) {
                StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
                mModelVerticalOffset = 0x1000;
            } else {
                StartAnm(PLAYER_ANIMATION_LOW_WALK, 0, 0, 0x1000, 0);
            }
            SetAnimationFrame(0);
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mPos.z = SLOT_PLAYER_PIPE_POS_Z;
            mRotation.mAngleX = 0;
            StartSoundStacked(0x16a, &mPos);
            BlockActions();
            RequestPauseOtherSlotObjects();
            gScrollCatchUpRequested[mOwnerSlot] = 1;
            break;
        case -1:
            mModelVerticalOffset = 0;
            break;
        default:
            if (AdvanceFacingAngleToward(ComputeFacingAngle(mFacing), 10) == 0) {
                AdvanceAnimation();
                if (ApproachTargetPosX(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL) != 0) {
                    StartEntranceOrEndLevel(6);
                }
            }
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceEnterPipeLeftAlongPath(s32 funcArgument) {
    SkipEmitterAdvanceUnlessPowerChange();
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            if (IsPlayerBlueShell(this)) {
                StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
                mModelVerticalOffset = 0x1000;
            } else {
                StartAnm(PLAYER_ANIMATION_LOW_WALK, 0, 0, 0x1000, 0);
            }
            SetAnimationFrame(0);
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mPos.z = SLOT_PLAYER_PIPE_POS_Z;
            mRotation.mAngleX = 0;
            StartSoundStacked(0x16a, &mPos);
            BlockActions();
            RequestPauseOtherSlotObjects();
            gCourseSceneFlags |= 0x2000;
            break;
        case -1:
            mModelVerticalOffset = 0;
            break;
        default:
            switch (mActionFuncStep) {
                case SLOT_PLAYER_PIPE_LEFT_STEP_APPROACH_X:
                    if (AdvanceFacingAngleToward(ComputeFacingAngle(mFacing), 10) == 0) {
                        AdvanceAnimation();
                        if (ApproachTargetPosX(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL) != 0) {
                            StartMoveToFirstPathPoint();
                            mActionFlags |= PLAYER_FLAG_HIDDEN;
                            mActionFuncStep++;
                        }
                    }
                    break;
                case SLOT_PLAYER_PIPE_LEFT_STEP_FOLLOW_PATH: {
                    u16 code;
                    if (FollowPath(&code) != 0) {
                        mActionFlags &= ~PLAYER_FLAG_HIDDEN;
                        StartExitPipeByCode(code);
                        return TRUE;
                    }
                    break;
                }
            }
            break;
    }
    return TRUE;
}

void SlotPlayer::SetupExitPipeRight() {
    mActionFlags &= ~PLAYER_FLAG_HIDDEN;
    mStatusFlags |= PLAYER_FLAG_NO_SLOT_CONTACT;
    mFacing = FACING_RIGHT;
    mRotation.mAngleY = ComputeFacingAngle(mFacing);
    mPos.z = SLOT_PLAYER_PIPE_POS_Z;
}

BOOL SlotPlayer::AdvanceExitPipeRight(s32 kind) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            if (IsPlayerBlueShell(this)) {
                StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
                mModelVerticalOffset = 0x1000;
            } else {
                StartAnm(PLAYER_ANIMATION_LOW_WALK, 0, 0, 0x1000, 0);
            }
            switch (kind) {
                case 3: {
                    s32 kind3TargetX = mPos.x + 0xc000;
                    s32 kind3PosZ = mPos.z;
                    s32 kind3PosY = mPos.y;
                    mTargetPos.x = kind3TargetX;
                    mTargetPos.y = kind3PosY;
                    mTargetPos.z = kind3PosZ;
                    mUnk_b68 = 0;
                    mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
                    break;
                }
                case SLOT_PLAYER_EXIT_PIPE_ARG_SHORT: {
                    s32 kind2TargetX = mPos.x + 0xc000;
                    s32 kind2PosZ = mPos.z;
                    s32 kind2PosY = mPos.y;
                    mTargetPos.x = kind2TargetX;
                    mTargetPos.y = kind2PosY;
                    mTargetPos.z = kind2PosZ;
                    mUnk_b68 = 0;
                    mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
                    break;
                }
                case SLOT_PLAYER_EXIT_PIPE_ARG_LONG: {
                    s32 kind1TargetX = mPos.x + 0x18000;
                    s32 kind1PosZ = mPos.z;
                    s32 kind1PosY = mPos.y;
                    mTargetPos.x = kind1TargetX;
                    mTargetPos.y = kind1PosY;
                    mTargetPos.z = kind1PosZ;
                    mUnk_b68 = 0;
                    mInvulnerableTimer = 0;
                    break;
                }
                default: {
                    s32 otherKindTargetX = mPos.x + 0x18000;
                    s32 otherKindPosZ = mPos.z;
                    s32 otherKindPosY = mPos.y;
                    mTargetPos.x = otherKindTargetX;
                    mTargetPos.y = otherKindPosY;
                    mTargetPos.z = otherKindPosZ;
                    mUnk_b68 = 0;
                    mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
                    break;
                }
            }
            SetupExitPipeRight();
            BlockActions();
            break;
        case -1:
            gTileMapView->StartScrollCatchUp(mOwnerSlot);
            mStatusFlags &= ~PLAYER_FLAG_TINY_OUTSIDE_WATER;
            mExtraFlags |= PLAYER_FLAG_NO_INVULNERABLE_BLINK;
            RefreshSurfaceAndCopyPrevFlags();
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                mStatusFlags &= ~0x80000;
            }
            mModelVerticalOffset = 0;
            break;
        default:
            if (mActionFuncStep == SLOT_PLAYER_EXIT_PIPE_STEP_SOUND) {
                StartSoundStacked(0x16a, &mPos);
                mActionFuncStep++;
            }
            if (DecrementSignedHalfwordUnlessZero(&mUnk_b68) == 0) {
                AdvanceAnimation();
                if (ApproachTargetPosX(SLOT_PLAYER_PIPE_DISTANCE_PER_CALL) != 0) {
                    StartDefaultActionAtDepthZero();
                }
            }
            break;
    }
    return TRUE;
}

void SlotPlayer::StartEnterDoor(s32 kind) {
    mActionFuncStep++;
    mMoveSpeed = 0;
    mTargetSpeed = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mPos.z = 0x100000;
    StartAnm(PLAYER_ANIMATION_DOOR_WALK, 0, 0, 0x1000, 0);
    mDrawScaleFactor = 0x1000;
    mRotation.mAngleX = 0;
    BlockActions();
    RequestPauseOtherSlotObjects();
    mUnk_b68 = kind;
    mUnk_b6a = 0;
    Vector point(mTargetPos.x, mTargetPos.y, 0);
    if (mUnk_b68 != 1) {
        if (mUnk_b68 == 2) {
            Tobira *secondObject = mSecondTobira;
            if (secondObject != NULL) {
                secondObject->mPos.x = point.x;
                secondObject->mPos.y = point.y;
                secondObject->mPos.z = point.z;
                mSecondTobira->AdvanceFirstAnimation();
                mStatusFlags |= PLAYER_FLAG_DRAW_SECOND_TOBIRA;
            }
        } else {
            Tobira *firstObject = mFirstTobira;
            if (firstObject != NULL) {
                firstObject->mPos.x = point.x;
                firstObject->mPos.y = point.y;
                firstObject->mPos.z = point.z;
                mFirstTobira->AdvanceFirstAnimation();
                mStatusFlags |= PLAYER_FLAG_DRAW_FIRST_TOBIRA;
            }
        }
    }
    gScrollCatchUpRequested[mOwnerSlot] = 1;
}

void SlotPlayer::AdvanceDoorFirstAnimationStep() {
    switch (mUnk_b68) {
        case 1:
            mActionFuncStep++;
            break;
        case 2:
            if (mSecondTobira != NULL) {
                if (mSecondTobira->AdvanceFirstAnimation() != 0) {
                    mActionFuncStep++;
                }
            } else {
                mActionFuncStep++;
            }
            break;
        default:
            if (mFirstTobira != NULL) {
                if (mFirstTobira->AdvanceFirstAnimation() != 0) {
                    mActionFuncStep++;
                }
            } else {
                mActionFuncStep++;
            }
            break;
    }
}

void SlotPlayer::AdvanceDoorWalkAndFade() {
    s32 pointHorizontal = mTargetPos.x;
    s32 positionHorizontal = mPos.x;
    s32 distance = positionHorizontal - pointHorizontal;
    if (distance < 0x4000 && distance > -0x4000) {
        AdvanceFacingAngleToward(-0x8000, 2);
        if (mPos.x < mTargetPos.x) {
            mPos.x += 0x1000;
            if (mPos.x > mTargetPos.x) {
                mPos.x = mTargetPos.x;
            }
        } else if (mPos.x > mTargetPos.x) {
            mPos.x -= 0x1000;
            if (mPos.x < mTargetPos.x) {
                mPos.x = mTargetPos.x;
            }
        }
        if (mAnimationIndex != PLAYER_ANIMATION_DOOR_WALK) {
            StartAnm(PLAYER_ANIMATION_DOOR_WALK, 0, 0, 0x1000, 0);
        }
        BOOL firstColorDone = mDiffuseColor.ApproachColor(0, 16);
        BOOL secondColorDone = mAmbientColor.ApproachColor(0, 16);
        if (firstColorDone == 1 && secondColorDone == 1) {
            mActionFuncStep++;
            mActionFlags |= PLAYER_FLAG_HIDDEN;
        }
    } else {
        if (positionHorizontal < pointHorizontal) {
            AdvanceFacingAngleToward(ComputeFacingAngle(0), 2);
            mPos.x += 0x1000;
            if (mPos.x > mTargetPos.x) {
                mPos.x = mTargetPos.x;
            }
        } else {
            AdvanceFacingAngleToward(ComputeFacingAngle(1), 2);
            mPos.x -= 0x1000;
            if (mPos.x < mTargetPos.x) {
                mPos.x = mTargetPos.x;
            }
        }
        StartAnm(PLAYER_ANIMATION_RUN, 0, 1, 0x2000, 0);
    }
}

void SlotPlayer::AdvanceDoorSecondAnimationStep() {
    switch (mUnk_b68) {
        case 1:
            mActionFuncStep++;
            break;
        case 2:
            if (mSecondTobira != NULL) {
                if (mSecondTobira->AdvanceSecondAnimation() == 0) {
                    return;
                }
                mActionFuncStep++;
                mStatusFlags &= ~PLAYER_FLAG_DRAW_SECOND_TOBIRA;
            } else {
                mActionFuncStep++;
            }
            break;
        default:
            if (mFirstTobira != NULL) {
                if (mFirstTobira->AdvanceSecondAnimation() == 0) {
                    return;
                }
                mActionFuncStep++;
                mStatusFlags &= ~PLAYER_FLAG_DRAW_FIRST_TOBIRA;
            } else {
                mActionFuncStep++;
            }
            break;
    }
}

BOOL SlotPlayer::AdvanceEnterDoor(s32 kind) {
    SkipEmitterAdvanceUnlessPowerChange();
    switch (mActionFuncStep) {
        case 0:
            StartEnterDoor(kind);
            break;
        case -1:
            break;
        default:
            AdvanceAnimation();
            switch (mActionFuncStep) {
                case SLOT_PLAYER_ENTER_DOOR_STEP_FACE_FIRST:
                    AdvanceFacingAngleToward(-0x8000, 2);
                    AdvanceDoorFirstAnimationStep();
                    break;
                case SLOT_PLAYER_ENTER_DOOR_STEP_WALK_FADE:
                    AdvanceDoorWalkAndFade();
                    break;
                case SLOT_PLAYER_ENTER_DOOR_STEP_FACE_SECOND:
                    AdvanceFacingAngleToward(-0x8000, 2);
                    AdvanceDoorSecondAnimationStep();
                    break;
                default:
                    StartEntranceOrEndLevel(2);
                    break;
            }
            break;
    }
    return TRUE;
}

void SlotPlayer::SetupExitDoorBlackout() {
    mActionFlags |= PLAYER_FLAG_HIDDEN;
    mStatusFlags |= PLAYER_FLAG_NO_SLOT_CONTACT;
    if (mFirstTobira != NULL) {
        Vector position(mPos.x, mPos.y, 0);
        Tobira *object = mFirstTobira;
        object->mPos.x = position.x;
        object->mPos.y = position.y;
        object->mPos.z = position.z;
        mFirstTobira->AdvanceFirstAnimation();
    }
    mRotation.mAngleY = 0;
    mDrawScaleFactor = 0x1000;
    mDiffuseColor.mChannels[0] = 0;
    mDiffuseColor.mChannels[1] = 0;
    mDiffuseColor.mChannels[2] = 0;
    mDiffuseColor.mTargetChannels[0] = -1;
    mDiffuseColor.mTargetChannels[1] = -1;
    mDiffuseColor.mTargetChannels[2] = -1;
    mAmbientColor.mChannels[0] = 0;
    mAmbientColor.mChannels[1] = 0;
    mAmbientColor.mChannels[2] = 0;
    mAmbientColor.mTargetChannels[0] = -1;
    mAmbientColor.mTargetChannels[1] = -1;
    mAmbientColor.mTargetChannels[2] = -1;
    mInvulnerableTimer = SLOT_PLAYER_EXIT_INVULNERABLE_TIMER;
}

void SlotPlayer::SetupExitFirstDoor() {
    mUnk_b68 = 0;
    mStatusFlags |= PLAYER_FLAG_DRAW_FIRST_TOBIRA;
    SetupExitDoorBlackout();
}

void SlotPlayer::SetupExitWithoutDoor() {
    mUnk_b68 = 1;
    SetupExitDoorBlackout();
}

void SlotPlayer::SetupExitSecondDoor() {
    mUnk_b68 = 2;
    mStatusFlags |= PLAYER_FLAG_DRAW_SECOND_TOBIRA;
    SetupExitDoorBlackout();
}

BOOL SlotPlayer::AdvanceExitDoor(s32 kind) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            StartAnm(PLAYER_ANIMATION_DOOR_WALK, 0, 0, 0x1000, 0);
            switch (kind) {
                case 1:
                    SetupExitWithoutDoor();
                    break;
                case 2:
                    SetupExitSecondDoor();
                    break;
                default:
                    SetupExitFirstDoor();
                    break;
            }
            BlockActions();
            break;
        case -1:
            mStatusFlags &= ~PLAYER_FLAG_DRAW_FIRST_TOBIRA;
            gTileMapView->StartScrollCatchUp(mOwnerSlot);
            mExtraFlags |= PLAYER_FLAG_NO_INVULNERABLE_BLINK;
            RefreshSurfaceAndCopyPrevFlags();
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                mStatusFlags &= ~0x80000;
            }
            break;
        default:
            AdvanceAnimation();
            switch (mActionFuncStep) {
                case SLOT_PLAYER_EXIT_DOOR_STEP_FIRST:
                    switch (mUnk_b68) {
                        case 1:
                            mActionFuncStep++;
                            mActionFlags &= ~PLAYER_FLAG_HIDDEN;
                            break;
                        case 2:
                        default:
                            if (mFirstTobira != NULL) {
                                if (mFirstTobira->AdvanceFirstAnimation() != 0) {
                                    mActionFuncStep++;
                                    mActionFlags &= ~PLAYER_FLAG_HIDDEN;
                                }
                            } else {
                                mActionFuncStep++;
                                mActionFlags &= ~PLAYER_FLAG_HIDDEN;
                            }
                            break;
                    }
                    break;
                case SLOT_PLAYER_EXIT_DOOR_STEP_COLOR: {
                    BOOL firstColorDone = mDiffuseColor.ApproachColor(gMaterialDiffuse, 16);
                    BOOL secondColorDone = mAmbientColor.ApproachColor(gMaterialAmbient, 16);
                    if (firstColorDone == 1) {
                        if (secondColorDone == 1) {
                            mActionFuncStep++;
                        }
                    }
                    break;
                }
                case SLOT_PLAYER_EXIT_DOOR_STEP_SECOND:
                    switch (mUnk_b68) {
                        case 1:
                            mActionFuncStep++;
                            break;
                        case 2:
                        default:
                            if (mFirstTobira != NULL) {
                                if (mFirstTobira->AdvanceSecondAnimation() != 0) {
                                    mActionFuncStep++;
                                    mStatusFlags &= ~PLAYER_FLAG_DRAW_FIRST_TOBIRA;
                                }
                            } else {
                                mActionFuncStep++;
                            }
                            break;
                    }
                    break;
                default: {
                    s16 angle = ComputeFacingAngle(mFacing);
                    if (AdvanceFacingAngleToward(angle, 10) == 0) {
                        mRotation.mAngleY = angle;
                        StartDefaultActionAtDepthZero();
                    }
                    break;
                }
            }
            break;
    }
    return TRUE;
}

void SlotPlayer::StopAndPlaceBehindLayer() {
    mActionFlags |= PLAYER_FLAG_HIDDEN;
    mIsVisible = 0;
    mStatusFlags |= PLAYER_FLAG_NO_SLOT_CONTACT;
    mDrawScaleFactor = 0x1000;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mMoveSpeed = 0;
    mPos.z = -0x80000;
}

BOOL SlotPlayer::AdvanceEntranceBehindLayer(s32 funcArgument) {
    s8 slot = mOwnerSlot;
    s8 createdSlot = slot;
    Vector createPosition;
    switch (mActionFuncStep) {
        case 0: {  // PORT: braces, a jump may not skip an initializer
            mActionFuncStep++;
            mTargetPos.SetComponents(mPos.x, mPos.y + 0x30000, mPos.z);
            StopAndPlaceBehindLayer();
            BlockActions();
            s32 currentVertical = mPos.y;
            s32 currentHorizontal = mPos.x;
            createPosition.x = currentHorizontal;
            createPosition.y = currentVertical;
            createPosition.z = 0;
            CreateWithStartValues(0x10b, 0, &createPosition, NULL, NULL, &createdSlot);
            mPos.y += 0x8000;
            SetSlotSignal(createdSlot, 1);
            break;
        }
        case -1:
            mActionFlags &= ~PLAYER_FLAG_HIDDEN;
            break;
        default:
            if ((mExtraFlags & PLAYER_FLAG_ROUND_LOST) != 0) {
                return TRUE;
            }
            switch (mActionFuncStep) {
                case SLOT_PLAYER_BEHIND_LAYER_STEP_WAIT:
                    if (GetSlotSignal(slot) == 2) {
                        mActionFlags &= ~PLAYER_FLAG_HIDDEN;
                        StartSoundStacked(0x16a, &mPos);
                        mActionFuncStep++;
                    }
                    break;
                case SLOT_PLAYER_BEHIND_LAYER_STEP_APPROACH_Y:
                    if (ApproachTargetPosYWithOffset(0xc00, 0) != 0) {
                        StartDefaultActionAtDepthZero();
                        SetSlotSignal(createdSlot, 3);
                        if (createdSlot == gCurrentSlot) {
                            StartSeqRememberingId(GetSlotSeqId(createdSlot));
                        }
                    }
                    break;
            }
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceStopThenEntranceOrEndLevel(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            BlockActions();
            RequestPauseOtherSlotObjects();
            break;
        case -1:
            break;
        default:
            StartEntranceOrEndLevel(0);
            break;
    }
    return TRUE;
}

void SlotPlayer::SetupEntranceRise() {
    mActionFlags &= ~PLAYER_FLAG_HIDDEN;
    mStatusFlags |= PLAYER_FLAG_NO_SLOT_CONTACT;
    mFacing = FACING_RIGHT;
    mRotation.mAngleY = ComputeFacingAngle(mFacing);
}

BOOL SlotPlayer::AdvanceEntranceRise(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            StartRiseWithMoveSpeed();
            mInvulnerableTimer = 0x23;
            SetupEntranceRise();
            BlockActions();
            break;
        case -1:
            break;
        default:
            if (AdvanceRiseUntilFalling(0) != 0) {
                StartDefaultActionAndFall();
                return TRUE;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

void SlotPlayer::SetupPeaPlantEntrance() {
    mActionFlags &= ~PLAYER_FLAG_HIDDEN;
    mStatusFlags |= PLAYER_FLAG_NO_SLOT_CONTACT;
    mFacing = FACING_RIGHT;
    mRotation.mAngleY = -0x8000;
}

BOOL SlotPlayer::AdvancePeaPlantEntrance(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            StartAnm(PLAYER_ANIMATION_PEA_PLANT, 0, 0, 0x1800, 0);
            mActionFuncTimer = 0x3c;
            SetupPeaPlantEntrance();
            CreateWithStartValuesAtPosition(&mPos);
            BlockActions();
            break;
        case -1:
            gTileMapView->StartScrollCatchUp(mOwnerSlot);
            break;
        default:
            switch (mActionFuncStep) {
                case SLOT_PLAYER_PEA_PLANT_STEP_TIMER:
                    if (DecrementTimer() != 0) {
                        mActionFuncStep++;
                        mActionFuncTimer = 0x5f;
                        mVelocity.y = 0x1000;
                    }
                    break;
                case SLOT_PLAYER_PEA_PLANT_STEP_POS_Y_TIMER:
                    StartSoundByBodyOnNetAtFrames(0);
                    mPos.y += mVelocity.y;
                    mMainTileContact.RefreshContactFlags(0);
                    if (DecrementTimer() != 0) {
                        StartDefaultThenNetOrPeaPlantMove();
                        return TRUE;
                    }
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

s32 SlotPlayer::StartSequenceByTimerDigits() {
    s32 roundedValue = (gTimeRemaining + 0xfff) >> 12;
    s32 lastTwoDigits = roundedValue % 100;
    s32 lastDigit = roundedValue % 10;
    switch (lastTwoDigits) {
        case 11:
        case 22:
        case 33:
        case 44:
        case 55:
        case 66:
        case 77:
        case 88:
        case 99:
            ResumeAndStartSeqAtNormalTempo(0x1c);
            return lastDigit;
        default:
            ResumeAndStartSeqAtNormalTempo(4);
            return 0;
    }
}

void SlotPlayer::CreateTimerDigitScoreBurst() {
    const BurstCircle *row;
    s8 slot = mOwnerSlot;
    switch (mRepeatedDigit) {
        case 1:
            row = &gTimerDigitBurstCircles1;
            break;
        case 2:
            row = &gTimerDigitBurstCircles2[1 - mUnk_b6a];
            break;
        case 3:
            row = &gTimerDigitBurstCircles3[2 - mUnk_b6a];
            break;
        case 4:
            row = &gTimerDigitBurstCircles4[3 - mUnk_b6a];
            break;
        case 5:
            row = &gTimerDigitBurstCircles5[4 - mUnk_b6a];
            break;
        case 6:
            row = &gTimerDigitBurstCircles6[5 - mUnk_b6a];
            break;
        case 7:
            row = &gTimerDigitBurstCircles7[6 - mUnk_b6a];
            break;
        case 8:
            row = &gTimerDigitBurstCircles8[7 - mUnk_b6a];
            break;
        case 9:
            row = &gTimerDigitBurstCircles9[8 - mUnk_b6a];
            break;
    }
    s32 rowRadius = row->mRadius;
    u32 scaledRadius = (rowRadius * (AdvanceRandomAndSetCaller() & 0x7fff)) >> 15;
    s32 angleIndex = (u16) (s16) AdvanceRandomAndSetCaller() >> 4;
    s32 sine = FX_SinCosTable_[angleIndex * 2];
    s32 cosine = FX_SinCosTable_[angleIndex * 2 + 1];
    s32 fixedRadius = scaledRadius << 12;
    Vector position(row->mViewLeftOffset + gViewLeft[slot] + (s32) (((s64) cosine * fixedRadius + 0x800) >> 12),
                    row->mViewTopOffset - gViewTop[slot] + (s32) (((s64) sine * fixedRadius + 0x800) >> 12), 0);
    CreateRandomEmitterRowAtPoint(&position);
    StartSoundStacked(0x128, &mPos);
    AddScore(slot, 4000);
}

void SlotPlayer::StartTimerDigitCelebration() {
    mActionFuncStep = SLOT_PLAYER_POLE_STEP_GOAL_ANIMATION_END;
    StartBigGoalAnimationAndSound();
    gCourseEndFlags |= 4 << mOwnerSlot;
    mUnk_b6a = StartSequenceByTimerDigits();
    mUnk_b68 = 0x168;
}

static inline BOOL IsSameValueForGoalPole(s32 value, s32 expected) {
    return value == expected;
}

BOOL SlotPlayer::AdvanceGoalPole(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0: {
            if (IsSameValueForGoalPole(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                mActionFuncStep = SLOT_PLAYER_POLE_STEP_GIANT_DROP;
                if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0 &&
                    mAnimationIndex != PLAYER_ANIMATION_BIG_JMP_TWO) {
                    StartAnm(PLAYER_ANIMATION_BIG_JMP_TWO, 1, 0, 0x1000, 0);
                }
            } else {
                mActionFuncStep = SLOT_PLAYER_POLE_STEP_ANIMATION_END;
                StartTreeStartAtTargetPosX();
            }
            BlockActions();
            ClearZoomFactorCounts(mOwnerSlot);
            mFacing = FACING_RIGHT;
            StartActionOnOtherSlots();
            StopSequence(0x20);
            gCourseEndFlags |= 0x10000;
            s32 firstColor = gMaterialDiffuse;
            mDiffuseColor.mChannels[0] = (firstColor & 0x1f) << 8;
            mDiffuseColor.mChannels[1] = ((firstColor & 0x3e0) >> 5) << 8;
            mDiffuseColor.mChannels[2] = ((firstColor & 0x7c00) >> 10) << 8;
            mDiffuseColor.mTargetChannels[0] = -1;
            mDiffuseColor.mTargetChannels[1] = -1;
            mDiffuseColor.mTargetChannels[2] = -1;
            s32 secondColor = gMaterialAmbient;
            mAmbientColor.mChannels[0] = (secondColor & 0x1f) << 8;
            mAmbientColor.mChannels[1] = ((secondColor & 0x3e0) >> 5) << 8;
            mAmbientColor.mChannels[2] = ((secondColor & 0x7c00) >> 10) << 8;
            mAmbientColor.mTargetChannels[0] = -1;
            mAmbientColor.mTargetChannels[1] = -1;
            mAmbientColor.mTargetChannels[2] = -1;
            ClearInvincibleDrawFlag();
            UpdateGravityBySlowFall();
            mVerticalTarget = -0x4000;
            if (mMoveSpeed < 0) {
                mMoveSpeed = 0;
                mTargetSpeed = 0;
            }
            TryCreateSFlag();
            break;
        }
        case -1:
            mModelVerticalOffset = 0;
            break;
        default:
            DecrementSignedHalfwordUnlessZero(&mUnk_b68);
            mCollider.mDepthFilter = COLLIDER_DEPTH_FILTER_ANY;
            mCollider.AddToColliderList();
            mCollider.mDisabledBits &= ~1;
            switch (mActionFuncStep) {
                case SLOT_PLAYER_POLE_STEP_GIANT_DROP:
                    ApproachFacingAngle(0);
                    ApproachSpeedAndVelocityY();
                    AdvancePosByVelocity();
                    if (mPos.x >= gPosXClampLimit) {
                        mPos.x = gPosXClampLimit;
                        mMoveSpeed = 0;
                        mTargetSpeed = 0;
                    }
                    if ((mMainTileContact.ClearDeltaRefreshTopContactWithLine() & TILE_CONTACT_TOP_MASK) != 0) {
                        gCourseEndFlags |= 4 << mOwnerSlot;
                        if (mPos.x < gPosXClampLimit) {
                            mActionFuncStep++;
                            StartRunToRight(0);
                            mMoveSpeed = 0x1800;
                            mTargetSpeed = 0x1800;
                        } else {
                            StartTimerDigitCelebration();
                        }
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_RUN_RIGHT:
                    AdvanceRunToRight(0);
                    if (mPos.x >= gPosXClampLimit) {
                        StartTimerDigitCelebration();
                        mPos.x = gPosXClampLimit;
                        mMoveSpeed = 0;
                        mTargetSpeed = 0;
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_ANIMATION_END:
                    if (IsAnimationAtEndWrapper() != 0) {
                        mActionFuncStep++;
                        mMotionFlags |= PLAYER_FLAG_GOAL_POLE_TREE_POSE_STARTED;
                        StartTreePose();
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_DROP_UNTIL_GROUND:
                    if (AdvanceDropUntilGroundContact() != 0) {
                        mActionFuncStep++;
                        mRotation.mAngleY += 1;
                        StartTreeWait();
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_TREE_FACING_ANGLE:
                    if (AdvanceTreeWaitFacingAngle() != 0) {
                        mActionFuncStep++;
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_GOAL_JUMP_TIMER:
                    if (DecrementTimer() != 0) {
                        mActionFuncStep++;
                        StartGoalJump();
                        mMoveSpeed = 0x1800;
                        mTargetSpeed = 0x1800;
                        mUnk_b6a = StartSequenceByTimerDigits();
                        mUnk_b68 = 360;
                        gCourseEndFlags |= 4 << mOwnerSlot;
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_GOAL_JUMP:
                    if (AdvanceGoalJump() != 0) {
                        mActionFuncStep++;
                        StartGoalJumpEdAnimation();
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_GOAL_JUMP_END:
                    if (IsGoalJumpEdAnimationAtEndWrapper() != 0) {
                        mActionFuncStep = SLOT_PLAYER_POLE_STEP_CAP_TIMER;
                        mActionFuncTimer = 22;
                        if (!IsSameValueForGoalPole(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                            gViewScrollMode = 2;
                            gFocusCenterX = mPos.x - 0x80000;
                            gFocusCenterY = -mPos.y;
                            StartZoomChange(0xc00, 0x1b, mOwnerSlot, 0);
                        }
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_FACING_ZERO_TIMER:
                    AdvanceFacingAngleToZero();
                    if (DecrementTimer() != 0) {
                        mActionFuncStep++;
                        mActionFuncTimer = 14;
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_CAP_TIMER:
                    AdvanceFacingAngleToZero();
                    if (DecrementTimer() != 0) {
                        mActionFuncStep++;
                        StartGoalPutonCap();
                        gCourseEndFlags |= 0x400;
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_CAP_FIRST_PART:
                    AdvanceFacingAngleToZero();
                    if (AdvanceGoalPutonCapFirstPart() != 0) {
                        mActionFuncStep++;
                        SetAnimationSpeed(0x1000);
                        gCourseEndFlags |= 0x20000;
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_CAP_SECOND_PART:
                    if (AdvanceGoalPutonCapSecondPart() != 0) {
                        mActionFuncStep = SLOT_PLAYER_POLE_STEP_RUN_RIGHT_TIMER;
                        mActionFuncTimer = 0;
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_POWER_CHANGE:
                    if (AdvancePowerChange() == 0) {
                        mActionFuncStep++;
                        mActionFuncTimer = 30;
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_RUN_RIGHT_TIMER:
                    if (DecrementTimer() != 0) {
                        mActionFuncStep++;
                        gCourseEndFlags |= 0x6000;
                        StartRunToRight(IsSameValueForGoalPole(mPower, SLOT_PLAYER_STATE_POWER_BLUE_SHELL));
                        mMoveSpeed = 0x1800;
                        mTargetSpeed = 0x1800;
                        mPos.z = -0x80000;
                        StartZoomChange(0x1000, 0x20, mOwnerSlot, 0);
                        mActionFuncTimer = 60;
                        mUnk_b62 = 1;
                        mGoalPoleTimer = SLOT_PLAYER_GOAL_POLE_RUN_FRAMES;
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_RUN_MODEL_OFFSET:
                    if (DecrementTimer() != 0) {
                        ApproachTargetValueByFraction(&mModelVerticalOffset,
                                                      IsSameValueForGoalPole(mPower, 0) ? 0x3000 : 0x2000, 0x100,
                                                      0x1000, 0x100);
                    }
                    if (DecrementSignedHalfwordUnlessZero(&mGoalPoleTimer) == 0) {
                        mUnk_b62 = 0;
                    }
                    if (AdvanceRunToRight(IsSameValueForGoalPole(mPower, SLOT_PLAYER_STATE_POWER_BLUE_SHELL)) != 0) {
                        gIsGoalPoleRunDone = 1;
                        mModelVerticalOffset = 0x2000;
                        if ((gCourseEndFlags & 0x20000) == 0) {
                            mActionFuncStep++;
                            mActionFuncTimer = 28;
                        }
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_COUNTDOWN_END:
                    if (mUnk_b68 == 0) {
                        mActionFuncStep++;
                        mRepeatedDigit = mUnk_b6a;
                        mGoalPoleTimer = 0;
                        if (mUnk_b6a != 0) {
                            mActionFuncTimer = 60;
                        } else {
                            mActionFuncTimer = 20;
                        }
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_DIGIT_SCORE_BURST:
                    if (DecrementSignedHalfwordUnlessZero(&mGoalPoleTimer) == 0) {
                        if (mUnk_b6a != 0) {
                            mUnk_b6a--;
                            CreateTimerDigitScoreBurst();
                            mGoalPoleTimer = SLOT_PLAYER_GOAL_POLE_DIGIT_BURST_FRAMES;
                        } else if (DecrementTimer() != 0) {
                            gCourseEndFlags |= 0x10;
                        }
                    }
                    break;
                case SLOT_PLAYER_POLE_STEP_GOAL_ANIMATION_END:
                    if (IsBigGoalAnimationAtEndWrapper() != 0) {
                        mActionFuncStep = SLOT_PLAYER_POLE_STEP_POWER_CHANGE;
                        mPowerChangeSoundOverride = 1;
                        ResetColorsAndRequestPowerChange();
                    }
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceBlockedThenStoreShapeIndex(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            BlockActions();
            break;
        case -1:
            break;
        default: {
            s8 slot = mOwnerSlot;
            if (mActionFuncStep == SLOT_PLAYER_SHAPE_STEP_FADE_OUT_STARTED) {
                if ((u8) (gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot] &
                          (SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY | SCREEN_TRANSITION_FLAG_FADE_OUT_ENDED)) != 0) {
                    mActionFuncStep++;
                }
            } else if (mActionFuncStep == SLOT_PLAYER_SHAPE_STEP_FADE_OUT_NOT_BUSY) {
                u8 *flagsPtr = &gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot];
                BOOL isClear = (*flagsPtr & SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY) == 0;
                if (isClear) {
                    mActionFuncStep++;
                    gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] =
                        GetShapeIndexForCharacter(GetSlotCharacter(slot));
                    *flagsPtr |= SCREEN_TRANSITION_FLAG_FADE_IN_BUSY | SCREEN_TRANSITION_FLAG_FADE_IN_REQUEST;
                }
            }
            break;
        }
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceTimeUp(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            BlockActions();
            gCourseSceneFlags |= 1 << mOwnerSlot;
            mUnk_b68 = 500;
            if (mOwnerSlot == gCurrentSlot) {
                StartSoundStacked(0x152, &mPos);
                StopSequence(0);
                u32 createArgument = ComputeCreateArgument(4, mTableSetIndex, 0);
                CreateWithStartValues(PROCESS_KIND_ROUND_BANNER, createArgument, NULL, NULL, NULL, NULL);
            }
            break;
        case -1:
            break;
        default:
            if (DecrementSignedHalfwordUnlessZero(&mUnk_b68) == 0) {
                RequestFadeOutByFlags(0);
            }
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceBlockedThenCreateRoundBanner(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            BlockActions();
            gCourseSceneFlags |= 1 << mOwnerSlot;
            mUnk_b68 = 300;
            StopSequence(0);
            u32 createArgument;
            if (mOwnerSlot == gCurrentSlot) {
                createArgument = ComputeCreateArgument(5, mTableSetIndex, 0);
            } else {
                createArgument = ComputeCreateArgument(6, mTableSetIndex ^ 1, 0);
            }
            CreateWithStartValues(PROCESS_KIND_ROUND_BANNER, createArgument, NULL, NULL, NULL, NULL);
            break;
        case -1:
            break;
        default:
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceBlockedWithoutAnimation(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            BlockActions();
            break;
        case -1:
            break;
        default:
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceJrCrearPowerChangeSurprise(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            BlockActions();
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mRotation.mAngleX = 0;
            mTargetAngleY = 0;
            {
                u16 firstColor = gMaterialDiffuse;
                mDiffuseColor.mChannels[0] = (firstColor & 0x1f) << 8;
                mDiffuseColor.mChannels[1] = ((firstColor & 0x3e0) >> 5) << 8;
                mDiffuseColor.mChannels[2] = ((firstColor & 0x7c00) >> 10) << 8;
                mDiffuseColor.mTargetChannels[0] = -1;
                mDiffuseColor.mTargetChannels[1] = -1;
                mDiffuseColor.mTargetChannels[2] = -1;
                u16 secondColor = gMaterialAmbient;
                mAmbientColor.mChannels[0] = (secondColor & 0x1f) << 8;
                mAmbientColor.mChannels[1] = ((secondColor & 0x3e0) >> 5) << 8;
                mAmbientColor.mChannels[2] = ((secondColor & 0x7c00) >> 10) << 8;
                mAmbientColor.mTargetChannels[0] = -1;
                mAmbientColor.mTargetChannels[1] = -1;
                mAmbientColor.mTargetChannels[2] = -1;
            }
            break;
        case -1:
            break;
        default:
            switch (mActionFuncStep) {
                case SLOT_PLAYER_JR_CREAR_STEP_TARGET_ANGLE:
                    if (AdvanceAngleToTarget() != 0) {
                        mActionFuncStep++;
                        StartJrCrearAnimationAndSound();
                        ResumeAndStartSeqAtNormalTempo(0x16);
                    }
                    break;
                case SLOT_PLAYER_JR_CREAR_STEP_ANIMATION_END:
                    if (IsAnimationAtEnd() != 0) {
                        mActionFuncStep++;
                        SetAnimationSpeed(0x1000);
                        gCourseEndFlags |= 0x20000;
                    }
                    break;
                case SLOT_PLAYER_JR_CREAR_STEP_GIANT_RESET:
                    mActionFuncStep++;
                    {
                        BOOL isGiant = mPower == SLOT_PLAYER_STATE_POWER_GIANT;
                        if (isGiant) {
                            mPowerChangeSoundOverride = 1;
                            ResetColorsAndRequestPowerChange();
                        }
                    }
                    break;
                case SLOT_PLAYER_JR_CREAR_STEP_POWER_CHANGE:
                    if (AdvancePowerChange() == 0) {
                        mActionFuncStep++;
                    }
                    break;
                case SLOT_PLAYER_JR_CREAR_STEP_FLAG_CLEAR:
                    if ((gCourseEndFlags & 0x20000) == 0) {
                        mActionFuncStep++;
                        StartAnm(PLAYER_ANIMATION_BT_WAIT, 1, 0, 0x1000, 0);
                        mActionFuncTimer = 0x1e;
                    }
                    break;
                case SLOT_PLAYER_JR_CREAR_STEP_TIMER_FLAG_SET:
                    if (DecrementTimer() != 0) {
                        mActionFuncStep++;
                        gCourseEndFlags |= 0x80000;
                        mActionFuncTimer = 0x3c;
                    }
                    break;
                case SLOT_PLAYER_JR_CREAR_STEP_TIMER_SURPRISE:
                    if (DecrementTimer() != 0) {
                        mActionFuncStep++;
                        StartAnm(PLAYER_ANIMATION_BT_SURPRISE, 1, 0, 0x1000, 0);
                        mExtraFlags |= PLAYER_FLAG_HOLD_AIM_ANGLE;
                        mFacing = mPos.x > gAimPos[0];
                    }
                    break;
                case SLOT_PLAYER_JR_CREAR_STEP_FACING_ANGLE:
                    ApproachFacingAngle(0);
                    if (IsAnimationAtEnd() != 0) {
                        mActionFuncStep++;
                        StartAnm(PLAYER_ANIMATION_BT_WAIT, 1, 0, 0x1000, 0);
                    }
                    break;
                case SLOT_PLAYER_JR_CREAR_STEP_FACING_SIDE: {
                    BOOL isRight = mPos.x > gAimPos[0];
                    u8 side = isRight;
                    if (mFacing != side) {
                        if (side == 0) {
                            mActionFuncStep++;
                            mFacing = side;
                            StartAnm(PLAYER_ANIMATION_BT_SURPRISE, 1, 2, 0x1000, 10);
                        }
                    }
                    break;
                }
                default:
                    if (mAnimationIndex == PLAYER_ANIMATION_BT_SURPRISE) {
                        if (IsAnimationAtEnd() != 0) {
                            StartAnm(PLAYER_ANIMATION_BT_WAIT, 1, 0, 0x1000, 0);
                        }
                    }
                    if (mRotation.mAngleY != 0x5000) {
                        if (mRotation.mAngleY > 0x5000) {
                            mRotation.mAngleY -= 0x800;
                            if (mRotation.mAngleY < 0x5000) {
                                mRotation.mAngleY = 0x5000;
                            }
                        } else {
                            mRotation.mAngleY -= 0x800;
                        }
                    }
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceGoalJumpFacingZero(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            mMainTileContact.RefreshTopContactFlags(0);
            if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
            } else {
                StartAnm(PLAYER_ANIMATION_JUMP_TWO, 0, 0, 0x1000, 0);
            }
            mMoveSpeed = 0;
            mVelocity.x = 0;
            mVelocity.z = 0;
            if (mVelocity.y > 0) {
                mVelocity.y = 0;
            }
            mVerticalAcceleration = -0x580;
            mVerticalTarget = -0x4000;
            BlockActions();
            gCourseEndFlags |= 0x80010000;
            break;
        case -1:
            break;
        default:
            if (mActionFuncStep == SLOT_PLAYER_GOAL_JUMP_STEP_JUMP) {
                if (AdvanceGoalJump() != 0) {
                    mActionFuncStep++;
                    StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
                    mFacing = FACING_RIGHT;
                }
            } else {
                ApproachFacingAngle(0);
                if ((mStatusFlags & PLAYER_FLAG_START_BOSS_KEY_GET) != 0) {
                    SetActionFunc(&SlotPlayer::AdvanceBossKeyGetEscortShyKiss, 0);
                    return TRUE;
                }
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceGoalJumpThenSurprise(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            mMainTileContact.RefreshTopContactFlags(0);
            if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                StartAnm(PLAYER_ANIMATION_BT_WAIT, 1, 0, 0x1000, 0);
            } else {
                StartAnm(PLAYER_ANIMATION_JUMP_TWO, 0, 0, 0x1000, 0);
            }
            mMoveSpeed = 0;
            mVelocity.x = 0;
            mVelocity.z = 0;
            if (mVelocity.y > 0) {
                mVelocity.y = 0;
            }
            mVerticalAcceleration = -0x580;
            mVerticalTarget = -0x4000;
            BlockActions();
            gCourseEndFlags |= 0x80010000;
            break;
        case -1:
            break;
        default:
            if (mActionFuncStep == SLOT_PLAYER_GOAL_JUMP_STEP_JUMP) {
                if (AdvanceGoalJump() != 0) {
                    mActionFuncStep++;
                    StartAnm(PLAYER_ANIMATION_BT_WAIT, 1, 0, 0x1000, 0);
                    mFacing = FACING_RIGHT;
                }
            } else {
                ApproachFacingAngle(0);
                if (mAnimationIndex == PLAYER_ANIMATION_BT_SURPRISE) {
                    if (IsAnimationAtEnd() != 0) {
                        StartAnm(PLAYER_ANIMATION_BT_WAIT, 1, 0, 0x1000, 0);
                    }
                } else if (IsSurpriseRequested() != 0) {
                    SetSurpriseRequested(0);
                    StartAnm(PLAYER_ANIMATION_BT_SURPRISE, 1, 0, 0x1000, 0);
                }
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceGoalJumpFacingAim(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            mMainTileContact.RefreshTopContactFlags(0);
            if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
            } else {
                StartAnm(PLAYER_ANIMATION_JUMP_TWO, 0, 0, 0x1000, 0);
            }
            mMoveSpeed = 0;
            mVelocity.x = 0;
            mVelocity.z = 0;
            if (mVelocity.y > 0) {
                mVelocity.y = 0;
            }
            mVerticalAcceleration = -0x580;
            mVerticalTarget = -0x4000;
            BlockActions();
            gCourseEndFlags |= 0x80010000;
            break;
        case -1:
            break;
        default:
            if ((mExtraFlags & PLAYER_FLAG_FROM_POT_KOOPA_JR) != 0) {
                AdvanceLowerAndMoveToTargetX();
            }
            if (mActionFuncStep == SLOT_PLAYER_GOAL_JUMP_STEP_JUMP) {
                if (AdvanceGoalJump() != 0) {
                    mActionFuncStep++;
                    StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
                    mFacing = FACING_RIGHT;
                }
            } else {
                mFacing = mPos.x > gAimPos[0];
                AdvanceFacingAngleToward(ComputeFacingAngle(mFacing), 4);
                if ((mStatusFlags & PLAYER_FLAG_START_BOSS_KEY_GET) != 0) {
                    SetActionFunc(&SlotPlayer::AdvanceBossKeyGetEscortShyKiss, 0);
                    return TRUE;
                }
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceBossKeyGetEscortShyKiss(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0: {
            mActionFuncStep++;
            BlockActions();
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mRotation.mAngleX = 0;
            mTargetAngleY = 0;
            s32 firstColor = gMaterialDiffuse;
            mDiffuseColor.mChannels[0] = (firstColor & 0x1f) << 8;
            mDiffuseColor.mChannels[1] = ((firstColor & 0x3e0) >> 5) << 8;
            mDiffuseColor.mChannels[2] = ((firstColor & 0x7c00) >> 10) << 8;
            mDiffuseColor.mTargetChannels[0] = -1;
            mDiffuseColor.mTargetChannels[1] = -1;
            mDiffuseColor.mTargetChannels[2] = -1;
            s32 secondColor = gMaterialAmbient;
            mAmbientColor.mChannels[0] = (secondColor & 0x1f) << 8;
            mAmbientColor.mChannels[1] = ((secondColor & 0x3e0) >> 5) << 8;
            mAmbientColor.mChannels[2] = ((secondColor & 0x7c00) >> 10) << 8;
            mAmbientColor.mTargetChannels[0] = -1;
            mAmbientColor.mTargetChannels[1] = -1;
            mAmbientColor.mTargetChannels[2] = -1;
            switch (mPower) {
                case SLOT_PLAYER_STATE_POWER_GIANT:
                    mPowerChangeSoundOverride = 1;
                    ResetColorsAndRequestPowerChange();
                    break;
                case SLOT_PLAYER_STATE_POWER_TINY:
                    if ((mExtraFlags & PLAYER_FLAG_FROM_POT_KOOPA_JR) != 0) {
                        mPowerChangeSoundOverride = 1;
                        TryRequestPower(0);
                    }
                    break;
            }
            break;
        }
        case -1:
            break;
        default:
            switch (mActionFuncStep) {
                case SLOT_PLAYER_BOSS_KEY_STEP_LOWER_TARGET_X: {
                    AdvanceAngleToTarget();
                    BOOL reachedTarget = AdvanceLowerAndMoveToTargetX();
                    if (AdvancePowerChange() == 0 && reachedTarget != 0) {
                        mActionFuncStep++;
                    }
                    RefreshCollidersByAnimation(0);
                    break;
                }
                case SLOT_PLAYER_BOSS_KEY_STEP_TARGET_ANGLE:
                    if (AdvanceAngleToTarget() != 0) {
                        mActionFuncStep++;
                        StartBossKeyGetAnimationAndSound();
                        if ((mExtraFlags & PLAYER_FLAG_FROM_POT_KOOPA_JR) != 0) {
                            ResumeAndStartSeqAtNormalTempo(19);
                            SetAnimationSpeed(0);
                            mActionFuncTimer = 200;
                        } else {
                            ResumeAndStartSeqAtNormalTempo(22);
                            mActionFuncTimer = 0;
                        }
                        gCourseEndFlags |= 0x20000;
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_KEY_ANIMATION:
                    if (DecrementTimer() != 0) {
                        SetAnimationSpeed(0x1000);
                        if (IsAnimationAtEnd() != 0) {
                            mActionFuncStep++;
                        }
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_FLAG_CLEAR:
                    if ((gCourseEndFlags & 0x20000) == 0) {
                        if ((mExtraFlags & PLAYER_FLAG_FROM_POT_KOOPA_JR) != 0) {
                            mActionFuncStep = SLOT_PLAYER_BOSS_KEY_STEP_FALL_ANIMATION;
                        } else {
                            mActionFuncStep++;
                        }
                        gCourseEndFlags |= 0x80000;
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_FACING_ANGLE:
                    if ((gCourseEndFlags & 0x4000000) != 0) {
                        if (mAnimationIndex != PLAYER_ANIMATION_WAIT) {
                            StartAnm(PLAYER_ANIMATION_WAIT, 1, 0, 0x800, 0);
                        }
                        if (AdvanceFacingAngleToward(ComputeFacingAngle(0), 4) == 0) {
                            mActionFuncStep++;
                        }
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_RUN_START:
                    if ((gCourseEndFlags & 0x40000) != 0) {
                        mActionFuncStep++;
                        StartRunToRight(0);
                        mMoveSpeed = 0x2000;
                        mTargetSpeed = 0x2000;
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_RUN_RIGHT:
                    AdvanceRunToRight(0);
                    if ((gCourseEndFlags & 0x40000) == 0) {
                        mActionFuncStep++;
                        StartAnimationZeroAndClearSpeeds();
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_FIND_START: {
                    u32 flagWord = gCourseEndFlags;
                    if ((flagWord & 0x200000) != 0) {
                        mActionFuncStep++;
                        StartFindAnimation();
                    } else if ((flagWord & 0x40000) != 0) {
                        mActionFuncStep = SLOT_PLAYER_BOSS_KEY_STEP_B_DASH_RIGHT;
                        mFacing = FACING_RIGHT;
                        mVelocity.x = 0;
                        mVelocity.y = 0;
                        mVelocity.z = 0;
                        mMoveSpeed = 0x2000;
                        mTargetSpeed = 0x2000;
                        mSpeedPerCall = 0xe0;
                        mVerticalAcceleration = -0x580;
                        mVerticalTarget = -0x4000;
                    }
                    break;
                }
                case SLOT_PLAYER_BOSS_KEY_STEP_FIND_ANIMATION:
                    if (IsAnimationAtEnd() != 0) {
                        mActionFuncStep++;
                        StartFindLoopAnimation();
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_FIND_LOOP:
                    if ((gCourseEndFlags & 0x200000) == 0) {
                        mActionFuncStep++;
                        StartFindSurpriseAnimation();
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_FIND_SURPRISE:
                    if ((gCourseEndFlags & 0x40000) != 0 || IsAnimationAtEnd() != 0) {
                        mActionFuncStep++;
                        StartBDashToRight();
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_B_DASH_RIGHT:
                    AdvanceBDashToRight();
                    if ((gCourseEndFlags & 0x400000) != 0) {
                        mActionFuncStep++;
                        StartRiseWithSpeed(0x5000);
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_RISE:
                    AdvanceRiseUntilFalling(1);
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_FALL_ANIMATION:
                    if ((gCourseEndFlags & 0x1000000) != 0) {
                        mActionFuncStep++;
                        StartMFallWaitAnimation();
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_ESCORT_FACING:
                    AdvanceFacingAngleToward(ComputeFacingAngle(1), 4);
                    if ((gCourseEndFlags & 0x1000000) == 0) {
                        mActionFuncStep++;
                        StartMEscortAnimation();
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_ESCORT_FRAME:
                    AdvanceFacingAngleToward(0, 4);
                    AdvanceMEscortAnimation();
                    if (DoesAnimationReachFrame(0x77) != 0) {
                        mActionFuncStep++;
                        SetAnimationSpeed(0);
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_ESCORT_END:
                    AdvanceFacingAngleToward(0, 4);
                    AdvanceMEscortAnimation();
                    if ((gCourseEndFlags & 0x8000000) != 0) {
                        SetAnimationSpeed(0x1000);
                        if (IsAnimationAtEnd() != 0) {
                            mActionFuncStep++;
                            StartMShyAnimation();
                        }
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_SHY_ANIMATION:
                    IsMShyAnimationAtEndWrapper();
                    if ((gCourseEndFlags & 0x2000000) != 0) {
                        mActionFuncStep++;
                        StartMKissAnimation();
                    }
                    break;
                case SLOT_PLAYER_BOSS_KEY_STEP_KISS_ANIMATION:
                    IsMKissAnimationAtEndWrapper();
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceBlockedWithAnimation(s32 funcArgument) {
    u8 *hiddenFlagPtr = (u8 *) funcArgument;
    switch (mActionFuncStep) {
        case 0:
            if (hiddenFlagPtr != NULL) {
                if (*hiddenFlagPtr != 0) {
                    mActionFlags &= ~PLAYER_FLAG_HIDDEN;
                } else {
                    mActionFlags |= PLAYER_FLAG_HIDDEN;
                }
            } else {
                mActionFlags &= ~PLAYER_FLAG_HIDDEN;
            }
            if ((mActionFlags & PLAYER_FLAG_HIDDEN) != 0) {
                mIsVisible = 0;
            } else {
                mIsVisible = 1;
            }
            mActionFuncStep++;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mMoveSpeed = 0;
            BlockActions();
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_HIDDEN;
            break;
        default:
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceShootFlightAction(s32 funcArgument) {
    ShootLaunch *record = (ShootLaunch *) funcArgument;
    SlotPlayer *object = this;
    switch (object->mActionFuncStep) {
        case 0:
            object->mActionFuncStep++;
            object->StartAnm(PLAYER_ANIMATION_SHOOT, 0, 0, 0x800, 0);
            if (record != NULL) {
                object->mMoveRotation.mAngleX = record->mAngleX;
                object->mMoveRotation.mAngleY = record->mAngleY;
                object->mVelocity.y =
                    MUL_FIXED12_ROUNDED(record->mSpeed, FX_SinIdx((u16) object->mMoveRotation.mAngleX));
                object->mMoveSpeed =
                    MUL_FIXED12_ROUNDED(record->mSpeed, FX_CosIdx((u16) object->mMoveRotation.mAngleX));
                object->mVelocity.x =
                    MUL_FIXED12_ROUNDED(object->mMoveSpeed, FX_SinIdx((u16) object->mMoveRotation.mAngleY));
                object->mVelocity.z =
                    MUL_FIXED12_ROUNDED(object->mMoveSpeed, FX_CosIdx((u16) object->mMoveRotation.mAngleY));
            }
            object->mRotation.mAngleX = object->mMoveRotation.mAngleX;
            object->mRotation.mAngleY = object->mMoveRotation.mAngleY;
            object->mUnk_b68 = 60;
            object->mUnk_b6a = 79;
            object->mShootDepthSum = 0;
            object->mVerticalAcceleration = 0;
            object->mVerticalTarget = -0x4000;
            object->BlockActions();
            object->mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_PLAYER_XY;
            gIsAlternateFollowActive[object->mOwnerSlot] = 1;
            break;
        case -1:
            object->mActionFlags &= ~PLAYER_FLAG_HIDDEN;
            break;
        default:
            switch (object->mActionFuncStep) {
                case 1:
                case 2:
                    object->mMoveRotation.mAngleX = ComputeAngleFromComponents(object->mVelocity.y, object->mMoveSpeed);
                    object->mRotation.mAngleX = object->mMoveRotation.mAngleX;
                    object->AdvancePosByVelocity();
                    if (DecrementSignedHalfwordUnlessZero(&object->mUnk_b68) == 0) {
                        if (object->mVelocity.y < 0x1000) {
                            object->mVerticalAcceleration = -0x100;
                        } else {
                            object->mVerticalAcceleration = -0x200;
                        }
                    }
                    object->mShootDepthSum += object->mVelocity.z;
                    object->mVelocity.y += object->mVerticalAcceleration;
                    object->mDrawScaleFactor = (object->mShootDepthSum >> 8) + 0x1000;
                    if (DecrementSignedHalfwordUnlessZero(&object->mUnk_b6a) != 0) {
                        s16 emitterDepthValue = (object->mShootDepthSum >> 8) + 0x2000;
                        object->mShootFlightEmitterHandle =
                            KeepOrAddEmitterEntry(object->mShootFlightEmitterHandle, 0x7f, object->mPos, NULL, NULL,
                                                  &emitterDepthValue, NULL);
                    }
                    if (object->mDrawScaleFactor < 0) {
                        object->mDrawScaleFactor = 0;
                    }
                    switch (object->mActionFuncStep) {
                        case 1:
                            if (object->mVelocity.y < -0x2400) {
                                object->mActionFuncStep++;
                                object->mActionFlags |= PLAYER_FLAG_HIDDEN;
                                object->mActionFuncTimer = 2;
                            }
                            break;
                        case 2:
                            if (object->DecrementTimer() != 0) {
                                object->mActionFuncStep++;
                                object->mActionFuncTimer = 30;
                            }
                            break;
                    }
                    break;
                case SLOT_PLAYER_SHOOT_ACTION_EMITTER_SOUND:
                    if (object->DecrementTimer() != 0) {
                        Vector unusedPos(object->mPos.x + 0x3000, object->mPos.y, object->mPos.z);
                        object->mActionFuncStep++;
                        object->mActionFuncTimer = 90;
                        CreateEmitterAt(0x7e, &object->mPos);
                        object->StartSoundStacked(0x1a1, &object->mPos);
                    }
                    break;
                case SLOT_PLAYER_SHOOT_ACTION_FADE_OUT:
                    if (object->DecrementTimer() != 0) {
                        object->mActionFuncStep++;
                        RequestFadeOutByFlags(9);
                    }
                    break;
            }
            object->AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceStoppedFacing(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            RefreshMoveAnimationResettingFrame(0);
            BlockActions();
            break;
        case -1:
            break;
        default:
            ApproachFacingAngle(0);
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceStoppedAnimation(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            RefreshMoveAnimationResettingFrame(0);
            BlockActions();
            break;
        case -1:
            break;
        default:
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceApproachPointAction(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            StartApproachPointX();
            BlockActions();
            RequestPauseOtherSlotObjects();
            break;
        case -1:
            break;
        default:
            switch (mActionFuncStep) {
                case SLOT_PLAYER_APPROACH_POINT_STEP_X:
                    if (AdvanceApproachPointX() != 0) {
                        mActionFuncStep++;
                        SetupAngleTargetByApproachDepth();
                    }
                    break;
                case SLOT_PLAYER_APPROACH_POINT_STEP_ANGLE:
                    if (AdvanceAngleToTarget() != 0) {
                        mActionFuncStep++;
                        StartJumpWithDepthVelocity();
                    }
                    break;
                default:
                    AdvanceLowerToPointY();
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

void SlotPlayer::StartDeath() {
    s8 slot = mOwnerSlot;
    if (!coop_others_play(slot)) {  // PORT: coop
        gTimeRemainingGateFlags |= 8;
        gDeathStartedForScroll[slot] = 1;
    }
    SetDeathStarted(slot, 1);
    mKind = SLOT_PLAYER_KIND_DEATH;
    SetColorTimer(mOwnerSlot, 0);
    gInvincibleTimers[mOwnerSlot] = 0;
    gUnreadSlotValues[mOwnerSlot] = 0;
    ApplyMaterialTextureIdsIfFlagSet();
    ClearInvincibleDrawFlag();
    mIsVisible = 1;
    RequestPauseOtherSlotObjects();
    gIsSoundRequestSkippedForSlot[slot] = 1;
    if (GetSlotLivesRemaining(slot) > 1) {
        RemoveCoinsCreateSecondPickupCoin(1, 0);
    }
    mPower = 0;
}

BOOL SlotPlayer::AdvanceDeath(s32 flag) {
    SkipEmitterAdvanceUnlessPowerChange();
    switch (mActionFuncStep) {
        case 0:
            mActionFuncStep++;
            BlockActions();
            mUnk_b68 = flag != 0;
            StartDeadPose();
            StopSoundById(gDeathAndShootStopSoundIds[mTableSetIndex]);
            StartSoundStacked(0x152, &mPos);
            StopSequenceForCurrentSlot(0);
            StartDeath();
            break;
        case -1:
            mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_PART_HIGH;
            break;
        default:
            TryStartBlockedThenRoundBanner();
            switch (mActionFuncStep) {
                case SLOT_PLAYER_DEATH_STEP_START_TIMER:
                    if (NopAlwaysTrue() != 0) {
                        mActionFuncStep++;
                        mActionFuncTimer = 30;
                        StartSequenceForCurrentSlot(5);
                    }
                    break;
                case SLOT_PLAYER_DEATH_STEP_TIMER:
                    if (DecrementTimer() != 0) {
                        mActionFuncStep++;
                        StartDeathRise(0);
                    }
                    break;
                default:
                    if (AdvanceDeathRiseAndFall() != 0) {
                        RemoveLifeAndStartAction();
                    }
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceDeathRiseWithSound(s32 funcArgument) {
    switch (mActionFuncStep) {
        case 0: {
            mActionFuncStep++;
            BlockActions();
            BOOL isGiant = mPower == SLOT_PLAYER_STATE_POWER_GIANT;
            if (isGiant) {
                ResetColorsAndRequestPowerChange();
            }
            break;
        }
        case -1:
            mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_PART_HIGH;
            break;
        default:
            TryStartBlockedThenRoundBanner();
            switch (mActionFuncStep) {
                case SLOT_PLAYER_RISE_SOUND_STEP_POWER_CHANGE:
                    if (AdvancePowerChange() == 0) {
                        mActionFuncStep++;
                        StartDeadPose();
                        StartSoundStacked(0x152, &mPos);
                        StartSequenceForCurrentSlot(5);
                        StartDeath();
                    }
                    break;
                case SLOT_PLAYER_RISE_SOUND_STEP_START_TIMER:
                    if (NopAlwaysTrue() != 0) {
                        mActionFuncStep++;
                        mActionFuncTimer = 30;
                    }
                    break;
                case SLOT_PLAYER_RISE_SOUND_STEP_TIMER:
                    if (DecrementTimer() != 0) {
                        mActionFuncStep++;
                        mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_PART_HIGH;
                        StartDeathRise(1);
                        StartSoundStacked(gDeathRiseSoundIds[mTableSetIndex], &mPos);
                        mRotation.mAngleY = ComputeFacingAngle(mFacing);
                    }
                    break;
                default:
                    if (AdvanceDeathRiseAndFall() != 0) {
                        RemoveLifeAndStartAction();
                    }
                    CreateTrackedEmitterAtBody();
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceDeathAfterPowerChange(s32 funcArgument) {
    SkipEmitterAdvanceUnlessPowerChange();
    switch (mActionFuncStep) {
        case 0: {
            mActionFuncStep++;
            BlockActions();
            BOOL isGiant = mPower == SLOT_PLAYER_STATE_POWER_GIANT;
            if (isGiant) {
                ResetColorsAndRequestPowerChange();
            }
            break;
        }
        case -1:
            mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_PART_HIGH;
            break;
        default:
            TryStartBlockedThenRoundBanner();
            switch (mActionFuncStep) {
                case SLOT_PLAYER_POWER_DEATH_STEP_CHANGE:
                    if (AdvancePowerChange() == 0) {
                        mActionFuncStep++;
                        StartDeadPose();
                        StartSoundStacked(0x152, &mPos);
                        StopSequenceForCurrentSlot(0);
                        StartDeath();
                    }
                    break;
                case SLOT_PLAYER_POWER_DEATH_STEP_START_TIMER:
                    if (NopAlwaysTrue() != 0) {
                        mActionFuncStep++;
                        mActionFuncTimer = 30;
                        StartSequenceForCurrentSlot(5);
                    }
                    break;
                case SLOT_PLAYER_POWER_DEATH_STEP_TIMER:
                    if (DecrementTimer() != 0) {
                        mActionFuncStep++;
                        StartDeathRise(0);
                    }
                    break;
                default:
                    if (AdvanceDeathRiseAndFall() != 0) {
                        RemoveLifeAndStartAction();
                    }
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceDeathAtFixedDepth(s32 funcArgument) {
    Vector position;
    SkipEmitterAdvanceUnlessPowerChange();
    switch (mActionFuncStep) {
        case 0: {  // PORT: braces, a jump may not skip an initializer
            mActionFuncStep++;
            BlockActions();
            mVerticalAcceleration = 0;
            mMoveSpeed = 0;
            mSurfaceVelocity.x = 0;
            mSurfaceVelocity.y = 0;
            mSurfaceVelocity.z = 0;
            mVelocity.y = 0;
            mRotation.mAngleY = 0;
            mPos.z = 0x180000;
            s32 verticalPosition = -(gViewTop[mOwnerSlot] + gViewHeight[mOwnerSlot]);
            s32 depthPosition = mPos.z;
            s32 horizontalPosition = mPos.x;
            position.x = horizontalPosition;
            position.y = verticalPosition;
            position.z = depthPosition;
            StartSoundStacked(0x152, &position);
            StartSequenceForCurrentSlot(5);
            StartDeath();
            mUnk_b68 = 0x78;
            mActionFlags |= PLAYER_FLAG_HIDDEN;
            mIsVisible = 0;
            break;
        }
        case -1:
            mActionFlags &= ~PLAYER_FLAG_HIDDEN;
            break;
        default:
            TryStartBlockedThenRoundBanner();
            if (DecrementSignedHalfwordUnlessZero(&mUnk_b68) == 0) {
                RemoveLifeAndStartAction();
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

void SlotPlayer::StartEntranceOrEndLevel(s32 unusedValue) {
    s32 destinationNumber = gSlotEntries[mOwnerSlot]->mNextCourseNumber;
    if (destinationNumber != 0) {
        if (destinationNumber != 0xff) {
            gSaveCache.mCourseIndex = destinationNumber - 1;
        }
        RequestFadeOutByFlags(0);
        return;
    }
    s32 savedItemIndex = gCurrentFlatItemIndex;
    s32 currentItemIndex = gFlatItemIndex;
    if (currentItemIndex == savedItemIndex) {
        gCourseSceneFlags |= 0x2000;
        coop_travel(this);  // PORT: coop
        SetActionFunc(&SlotPlayer::AdvancePlaceAtEntrance, 0);
        return;
    }
    if (currentItemIndex == 0xff) {
        gFlatItemIndex = savedItemIndex;
        SetActionFunc(&SlotPlayer::AdvanceEntranceSetupAndStart, 0);
        return;
    }
    StopSeqAndRequestEntryFadeOut();
    mPaused = 1;
}

const s32 gStarRollSideBoundsTable[12] = {
    0x4000, 0xa000, 0x4000, 0x10000, 0x4000, 0x10000, 0x6000, 0x64000, 0x3000, 0x3000, 0x4000, 0x10000,
};
s32 gContactHalfOverlapRowLimit;
inline SlotPlayerVoidNoArgFn SlotPlayer::HandlerForGroup2(s32 use) {
    return use == HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO5   ? &SlotPlayer::StartDefaultActionAtDepthZero
           : use == HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO4 ? &SlotPlayer::StartDefaultActionAtDepthZero
           : use == HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO3 ? &SlotPlayer::StartDefaultActionAtDepthZero
           : use == HANDLER_START_DEFAULT_ACTION_AND_JUMP       ? &SlotPlayer::StartDefaultActionAndJump
           : use == HANDLER_START_EXIT_PIPE_RIGHT               ? &SlotPlayer::StartExitPipeRight
           : use == HANDLER_START_EXIT_PIPE_LEFT                ? &SlotPlayer::StartExitPipeLeft
           : use == HANDLER_START_EXIT_PIPE_DOWN                ? &SlotPlayer::StartExitPipeDown
           : use == HANDLER_START_EXIT_PIPE_UP                  ? &SlotPlayer::StartExitPipeUp
           : use == HANDLER_START_EXIT_FIRST_DOOR               ? &SlotPlayer::StartExitFirstDoor
           : use == HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO  ? &SlotPlayer::StartDefaultActionAtDepthZero
                                                                : &SlotPlayer::StartDefaultActionAtDepthZero;
}
s32 gJumpKindFallAnimationTable[7] = {6, 6, 6, 6, 6, 0x59, 0x77};
const s32 gVerticalTargetTables[2][5] = {{-0x4000, -0x2000, -0x2800, -0x6000, -0x8000},
                                         {-0x1000, -0x800, -0xc00, -0x1800, -0x2000}};
s32 gJumpKindEndAnimationTable[7] = {7, 7, 7, 7, 7, 7, 0x78};
const s32 gPowerChangeOffsetRows[7][7] = {{0x7000, 0x9000, 0x5000, 0x7000, 0x2000, 0x5000, 0},
                                          {-0x6000, -0x8000, -0x5000, -0x6000, -0x4000, -0x2000, 0},
                                          {0x4000, 0x5000, 0x2000, 0x4000, 0, 0x2000, 0},
                                          {-0x6000, -0x8000, -0x5000, -0x6000, -0x3000, -0x5000, 0},
                                          {0xc000, 0x10000, 0x8000, 0xc000, 0x4000, 0x8000, 0},
                                          {-0xe000, -0x10000, -0x9000, -0xe000, -0x7000, -0x9000, 0},
                                          {0, 0, 0, 0, 0, 0, 0}};
s32 gContactHalfOverlapRow;
inline SlotPlayerVoidNoArgFn SlotPlayer::HandlerForGroup3(s32 use) {
    return use == HANDLER_START_PEA_PLANT_ENTRANCE      ? &SlotPlayer::StartPeaPlantEntrance
           : use == HANDLER_START_ENTRANCE_RISE         ? &SlotPlayer::StartEntranceRise
           : use == HANDLER_START_EXIT_PIPE_RIGHT_SHORT ? &SlotPlayer::StartExitPipeRightShort
           : use == HANDLER_START_EXIT_PIPE_LEFT_SHORT  ? &SlotPlayer::StartExitPipeLeftShort
           : use == HANDLER_START_EXIT_PIPE_UP_SHORT    ? &SlotPlayer::StartExitPipeUpShort
                                                        : &SlotPlayer::StartExitPipeDownShort;
}
ProcessKindRecord gSlotPlayerRecord = {{CreateSlotPlayer, 0x15, 0x1c}, LoadSlotPlayerFiles};
const s16 gEntranceInvulnerableTimers[22] = {
    -1, -1, -1, 0x23, 0x23, 0x23, 0x23, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x23, 0x23, 0x23, 0x23, -1, -1,
};
inline SlotPlayerVoidNoArgFn SlotPlayer::HandlerForGroup4(s32 use) {
    return use == HANDLER_SETUP_PEA_PLANT_ENTRANCE      ? &SlotPlayer::SetupPeaPlantEntrance
           : use == HANDLER_SETUP_ENTRANCE_RISE         ? &SlotPlayer::SetupEntranceRise
           : use == HANDLER_SETUP_EXIT_PIPE_RIGHT2      ? &SlotPlayer::SetupExitPipeRight
           : use == HANDLER_SETUP_EXIT_PIPE_LEFT2       ? &SlotPlayer::SetupExitPipeLeft
           : use == HANDLER_SETUP_EXIT_PIPE_DOWN2       ? &SlotPlayer::SetupExitPipeDown
           : use == HANDLER_SETUP_EXIT_PIPE_UP2         ? &SlotPlayer::SetupExitPipeUp
           : use == HANDLER_SETUP_EXIT_SECOND_DOOR      ? &SlotPlayer::SetupExitSecondDoor
           : use == HANDLER_SETUP_EXIT_WITHOUT_DOOR     ? &SlotPlayer::SetupExitWithoutDoor
           : use == HANDLER_STOP_AND_PLACE_BEHIND_LAYER ? &SlotPlayer::StopAndPlaceBehindLayer
           : use == HANDLER_SETUP_EXIT_PIPE_RIGHT       ? &SlotPlayer::SetupExitPipeRight
           : use == HANDLER_SETUP_EXIT_PIPE_LEFT        ? &SlotPlayer::SetupExitPipeLeft
           : use == HANDLER_SETUP_EXIT_PIPE_DOWN        ? &SlotPlayer::SetupExitPipeDown
           : use == HANDLER_SETUP_EXIT_FIRST_DOOR       ? &SlotPlayer::SetupExitFirstDoor
                                                        : &SlotPlayer::SetupExitPipeUp;
}
inline SlotPlayerFn SlotPlayer::HandlerForGroup5(s32 use) {
    return use == HANDLER_ADVANCE_SQUAT3              ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_GROUND_MOVE11     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE3 ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_GROUND_MOVE10     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_KNOCK_BACK_LIGHT2 ? &SlotPlayer::AdvanceKnockBackLight
           : use == HANDLER_ADVANCE_SQUAT2            ? &SlotPlayer::AdvanceSquat
                                                      : &SlotPlayer::AdvanceBlueShellSlide;
}
inline SlotPlayerVoidNoArgFn SlotPlayer::AdvanceTargetSpeedScaledByInputFunc() {
    return &SlotPlayer::AdvanceTargetSpeedScaledByInput;
}
inline SlotPlayerFn SlotPlayer::HandlerForGroup6(s32 use) {
    return use == HANDLER_ADVANCE_GROUND_MOVE13       ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE12     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SWIM3             ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_WALL_WALK         ? &SlotPlayer::AdvanceWallWalk
           : use == HANDLER_ADVANCE_FALL8             ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_SQUAT4            ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_SWIM2             ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_FALL7             ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE4 ? &SlotPlayer::AdvanceBlueShellSlide
                                                      : &SlotPlayer::AdvanceHang;
}
inline SlotPlayerVoidNoArgFn SlotPlayer::AdvanceTargetSpeedFromInputFunc() {
    return &SlotPlayer::AdvanceTargetSpeedFromInput;
}
s32 gContactSide;
inline SlotPlayerFn SlotPlayer::HandlerForGroup7(s32 use) {
    return use == HANDLER_ADVANCE_MONKEY_START_AND_WAIT_RIGHT ? &SlotPlayer::AdvanceMonkeyStartAndWaitRight
           : use == HANDLER_ADVANCE_WALL_JUMP                 ? &SlotPlayer::AdvanceWallJump
           : use == HANDLER_ADVANCE_WALL_WALK2                ? &SlotPlayer::AdvanceWallWalk
           : use == HANDLER_ADVANCE_FALL10                    ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_PUSH2                     ? &SlotPlayer::AdvancePush
           : use == HANDLER_ADVANCE_FACING_REVERSAL3          ? &SlotPlayer::AdvanceFacingReversal
           : use == HANDLER_ADVANCE_MONKEY2                   ? &SlotPlayer::AdvanceMonkey
           : use == HANDLER_ADVANCE_GROUND_MOVE17             ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE16             ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_FACING_REVERSAL2          ? &SlotPlayer::AdvanceFacingReversal
           : use == HANDLER_ADVANCE_FACING_REVERSAL           ? &SlotPlayer::AdvanceFacingReversal
           : use == HANDLER_ADVANCE_GROUND_MOVE15             ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_POUND              ? &SlotPlayer::AdvanceGroundPound
           : use == HANDLER_ADVANCE_E_SHOCK_UNTIL_FLAG_CLEAR  ? &SlotPlayer::AdvanceEShockUntilFlagClear
           : use == HANDLER_ADVANCE_SWIM4                     ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_GROUND_MOVE14             ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_FALL9                     ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_PUSH                      ? &SlotPlayer::AdvancePush
                                                              : &SlotPlayer::AdvanceEShockThenTiny;
}
const PowerBoundsSet gPowerBoundsSetRow4 = {{
    {0x344001, -0x2000, 0x1000, 0},
    {0x1740005, -0x1000, 0, 0x6000},
    {0x340009, 0x3000, 0x4000, 0x3000},
    {0x340009, 0x4000, 0x1000, 0},
    {0x344001, -0x2000, 0x1000, 0},
    {0x1740005, -0x1000, 0, 0x3000},
    {0x340009, 0x2000, 0x2000, 0x3000},
    {0x340009, 0x4000, 0x1000, 0},
    {0x344001, -0x2000, 0x1000, 0},
    {0x1740005, -0x1000, 0, 0x1000},
    {0x340009, -0x3000, -0x3000, 0x3000},
    {0x340009, 0x4000, 0x1000, 0},
    {0x344001, -0x2000, 0x1000, 0},
    {0x1740005, -0x1000, 0, 0x6000},
    {0x340009, 0x3000, 0x4000, 0x3000},
    {0x340009, 0x4000, 0x1000, 0},
}};
inline SlotPlayerVoidNoArgFn SlotPlayer::HandlerForGroup8(s32 use) {
    return use == HANDLER_CREATE_TRACKED_EMITTERS_BY_POWER ? &SlotPlayer::CreateTrackedEmittersByPower
                                                           : &SlotPlayer::CreateTrackedEmittersByPower;
}
const s32 gWallAnimationSpeeds[32] = {
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1200, 0x1400, 0x1600, 0x1800,
    0x1a00, 0x1c00, 0x1e00, 0x2000, 0x2200, 0x2400, 0x2600, 0x2800, 0x2a00, 0x2c00, 0x2e00,
    0x3000, 0x3200, 0x3400, 0x3600, 0x3800, 0x3a00, 0x3c00, 0x3e00, 0x4000, 0x4200,
};
const BoundsRect gSecondColliderBoundsPower0 = {0x2000, 0x3000, 0x5000, 0x3000};
const u32 gSoundIdByPower[8] = {
    0x147, 0x148, 0x148, 0x14a, 0x149, 0x148, 0x148, 0x148,
};
inline SlotPlayerFn SlotPlayer::HandlerForGroup9(s32 use) {
    return use == HANDLER_ADVANCE_PUSH3                ? &SlotPlayer::AdvancePush
           : use == HANDLER_ADVANCE_GROUND_MOVE23      ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE22      ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_EXIT_PIPE_DOWN2    ? &SlotPlayer::AdvanceExitPipeDown
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE9  ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_GROUND_MOVE21      ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SLIP3              ? &SlotPlayer::AdvanceSlip
           : use == HANDLER_ADVANCE_SQUAT5             ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_FALL14             ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_FALL13             ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_ADD_PROJECTILE2    ? &SlotPlayer::AdvanceAddProjectile
           : use == HANDLER_ADVANCE_WALL_WALK3         ? &SlotPlayer::AdvanceWallWalk
           : use == HANDLER_ADVANCE_EXIT_DOOR          ? &SlotPlayer::AdvanceExitDoor
           : use == HANDLER_ADVANCE_FALL12             ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_GROUND_MOVE20      ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE19      ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE8  ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_TREE_OR_ROPE_CLIMB ? &SlotPlayer::AdvanceTreeOrRopeClimb
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE7  ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_SLIP2              ? &SlotPlayer::AdvanceSlip
           : use == HANDLER_ADVANCE_GROUND_MOVE18      ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE6  ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_FALL11             ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE5  ? &SlotPlayer::AdvanceBlueShellSlide
                                                       : &SlotPlayer::AdvanceSlip;
}
inline SlotPlayerVoidNoArgFn SlotPlayer::UpdateTargetSpeedInAirFunc() {
    return &SlotPlayer::UpdateTargetSpeedInAir;
}
Vector gDrawPosition;
inline SlotPlayerFn SlotPlayer::HandlerForGroup10(s32 use) {
    return use == HANDLER_ADVANCE_FALL24                             ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_SQUAT7                           ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_GROUND_MOVE40                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_FALL23                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_FALL22                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_GROUND_MOVE39                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_NET_ATTACK2                      ? &SlotPlayer::AdvanceNetAttack
           : use == HANDLER_ADVANCE_GROUND_MOVE38                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_FACING_REVERSAL6                 ? &SlotPlayer::AdvanceFacingReversal
           : use == HANDLER_ADVANCE_NET_ATTACK                       ? &SlotPlayer::AdvanceNetAttack
           : use == HANDLER_ADVANCE_GROUND_MOVE37                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE2           ? &SlotPlayer::AdvanceNetOrPeaPlantMove
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION4 ? &SlotPlayer::AdvanceNetOrPeaPlantWaitAnimation
           : use == HANDLER_ADVANCE_FALL21                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_SLIP4                            ? &SlotPlayer::AdvanceSlip
           : use == HANDLER_ADVANCE_SWIM8                            ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_DEFAULT_ACTION                   ? &SlotPlayer::AdvanceDefaultAction
           : use == HANDLER_ADVANCE_SPIN_JUMP3                       ? &SlotPlayer::AdvanceSpinJump
           : use == HANDLER_ADVANCE_FALL20                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION3 ? &SlotPlayer::AdvanceNetOrPeaPlantWaitAnimation
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION2 ? &SlotPlayer::AdvanceNetOrPeaPlantWaitAnimation
           : use == HANDLER_ADVANCE_GROUND_MOVE36                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE35                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_FALL19                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_FALL18                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_FALL17                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_KNOCK_BACK_LIGHT3                ? &SlotPlayer::AdvanceKnockBackLight
           : use == HANDLER_ADVANCE_SWIM7                            ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_CARRY_THROW                      ? &SlotPlayer::AdvanceCarryThrow
           : use == HANDLER_ADVANCE_GROUND_MOVE34                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE            ? &SlotPlayer::AdvanceNetOrPeaPlantMove
           : use == HANDLER_ADVANCE_TIME_UP                          ? &SlotPlayer::AdvanceTimeUp
           : use == HANDLER_ADVANCE_GROUND_MOVE33                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SPIN_JUMP2                       ? &SlotPlayer::AdvanceSpinJump
           : use == HANDLER_ADVANCE_SWIM6                            ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_FALL16                           ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_SWIM5                            ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_SQUAT6                           ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_ANIMATION_ZERO_AND_SKIP_MOVEMENT ? &SlotPlayer::AdvanceAnimationZeroAndSkipMovement
           : use == HANDLER_ADVANCE_GROUND_MOVE32                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_FACING_REVERSAL5                 ? &SlotPlayer::AdvanceFacingReversal
           : use == HANDLER_ADVANCE_FACING_REVERSAL4                 ? &SlotPlayer::AdvanceFacingReversal
           : use == HANDLER_ADVANCE_GROUND_MOVE31                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE30                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE29                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE28                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE27                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE26                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE25                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_DEATH                            ? &SlotPlayer::AdvanceDeath
           : use == HANDLER_ADVANCE_E_SHOCK_THEN_DAMAGE              ? &SlotPlayer::AdvanceEShockThenDamage
           : use == HANDLER_ADVANCE_SPIN_JUMP                        ? &SlotPlayer::AdvanceSpinJump
           : use == HANDLER_ADVANCE_GROUND_MOVE24                    ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE10               ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_DEATH_RISE_WITH_SOUND            ? &SlotPlayer::AdvanceDeathRiseWithSound
           : use == HANDLER_ADVANCE_WALL_JUMP2                       ? &SlotPlayer::AdvanceWallJump
           : use == HANDLER_ADVANCE_HANG2                            ? &SlotPlayer::AdvanceHang
                                                                     : &SlotPlayer::AdvanceFall;
}
Vector gDrawModelScale;
inline SlotPlayerVoidNoArgFn SlotPlayer::HandlerForGroup11(s32 use) {
    return use == HANDLER_START_EXIT_SECOND_DOOR                ? &SlotPlayer::StartExitSecondDoor
           : use == HANDLER_START_ENTRANCE_BEHIND_LAYER         ? &SlotPlayer::StartEntranceBehindLayer
           : use == HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO6 ? &SlotPlayer::StartDefaultActionAtDepthZero
           : use == HANDLER_START_EXIT_FIRST_DOOR2              ? &SlotPlayer::StartExitFirstDoor
                                                                : &SlotPlayer::StartExitWithoutDoor;
}
inline SlotPlayerFn SlotPlayer::HandlerForGroup12(s32 use) {
    return use == HANDLER_ADVANCE_TREE_OR_ROPE_CLIMB2                 ? &SlotPlayer::AdvanceTreeOrRopeClimb
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE4            ? &SlotPlayer::AdvanceNetOrPeaPlantMove
           : use == HANDLER_ADVANCE_FALL29                            ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_SLIP8                             ? &SlotPlayer::AdvanceSlip
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION8  ? &SlotPlayer::AdvanceNetOrPeaPlantWaitAnimation
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION7  ? &SlotPlayer::AdvanceNetOrPeaPlantWaitAnimation
           : use == HANDLER_ADVANCE_ADD_PROJECTILE3                   ? &SlotPlayer::AdvanceAddProjectile
           : use == HANDLER_ADVANCE_GROUND_MOVE49                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION6  ? &SlotPlayer::AdvanceNetOrPeaPlantWaitAnimation
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE3            ? &SlotPlayer::AdvanceNetOrPeaPlantMove
           : use == HANDLER_ADVANCE_KNOCK_BACK_LIGHT5                 ? &SlotPlayer::AdvanceKnockBackLight
           : use == HANDLER_ADVANCE_SWIM11                            ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_KNOCK_BACK_LIGHT4                 ? &SlotPlayer::AdvanceKnockBackLight
           : use == HANDLER_ADVANCE_KNOCK_BACK_HEAVY2                 ? &SlotPlayer::AdvanceKnockBackHeavy
           : use == HANDLER_ADVANCE_KNOCK_BACK_HEAVY                  ? &SlotPlayer::AdvanceKnockBackHeavy
           : use == HANDLER_ADVANCE_PADDLE_CARRY                      ? &SlotPlayer::AdvancePaddleCarry
           : use == HANDLER_ADVANCE_GROUND_MOVE48                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_TREE_CLIMB                        ? &SlotPlayer::AdvanceTreeClimb
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION5  ? &SlotPlayer::AdvanceNetOrPeaPlantWaitAnimation
           : use == HANDLER_ADVANCE_BURIED_DAMAGE                     ? &SlotPlayer::AdvanceBuriedDamage
           : use == HANDLER_ADVANCE_BURIED                            ? &SlotPlayer::AdvanceBuried
           : use == HANDLER_ADVANCE_DEATH3                            ? &SlotPlayer::AdvanceDeath
           : use == HANDLER_ADVANCE_DEATH_AT_FIXED_DEPTH2             ? &SlotPlayer::AdvanceDeathAtFixedDepth
           : use == HANDLER_ADVANCE_DEATH2                            ? &SlotPlayer::AdvanceDeath
           : use == HANDLER_ADVANCE_DEATH_AFTER_POWER_CHANGE          ? &SlotPlayer::AdvanceDeathAfterPowerChange
           : use == HANDLER_ADVANCE_EXIT_PIPE_LEFT                    ? &SlotPlayer::AdvanceExitPipeLeft
           : use == HANDLER_ADVANCE_EXIT_DOOR3                        ? &SlotPlayer::AdvanceExitDoor
           : use == HANDLER_ADVANCE_GROUND_MOVE47                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_EXIT_PIPE_UP2                     ? &SlotPlayer::AdvanceExitPipeUp
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE13                ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_EXIT_PIPE_RIGHT                   ? &SlotPlayer::AdvanceExitPipeRight
           : use == HANDLER_ADVANCE_EXIT_DOOR2                        ? &SlotPlayer::AdvanceExitDoor
           : use == HANDLER_ADVANCE_FALL28                            ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_SPIN_JUMP6                        ? &SlotPlayer::AdvanceSpinJump
           : use == HANDLER_ADVANCE_GROUND_MOVE46                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_PEA_PLANT_ENTRANCE                ? &SlotPlayer::AdvancePeaPlantEntrance
           : use == HANDLER_ADVANCE_SQUAT12                           ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_SHOOT_POSE2                       ? &SlotPlayer::AdvanceShootPose
           : use == HANDLER_ADVANCE_SHOOT_POSE                        ? &SlotPlayer::AdvanceShootPose
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE12                ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE11                ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_SHOOT_FLIGHT                      ? &SlotPlayer::AdvanceShootFlight
           : use == HANDLER_ADVANCE_FALL27                            ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_HANG4                             ? &SlotPlayer::AdvanceHang
           : use == HANDLER_ADVANCE_FALL26                            ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_FALL25                            ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_ANIMATION_ZERO_AND_SKIP_MOVEMENT2 ? &SlotPlayer::AdvanceAnimationZeroAndSkipMovement
           : use == HANDLER_ADVANCE_HANG3                             ? &SlotPlayer::AdvanceHang
           : use == HANDLER_ADVANCE_SLIP7                             ? &SlotPlayer::AdvanceSlip
           : use == HANDLER_ADVANCE_APPROACH_TARGET_VERTICAL_ONLY     ? &SlotPlayer::AdvanceApproachTargetVerticalOnly
           : use == HANDLER_ADVANCE_ENTER_PIPE_DOWN                   ? &SlotPlayer::AdvanceEnterPipeDown
           : use == HANDLER_ADVANCE_SQUAT11                           ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_GROUND_MOVE45                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SPIN_JUMP5                        ? &SlotPlayer::AdvanceSpinJump
           : use == HANDLER_ADVANCE_SWIM10                            ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_SWIM9                             ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_APPROACH_TARGET_POS_AND_FLAG      ? &SlotPlayer::AdvanceApproachTargetPosAndFlag
           : use == HANDLER_ADVANCE_SPIN_JUMP4                        ? &SlotPlayer::AdvanceSpinJump
           : use == HANDLER_ADVANCE_GROUND_MOVE44                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_POUND3                     ? &SlotPlayer::AdvanceGroundPound
           : use == HANDLER_ADVANCE_SQUAT10                           ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_SLIP6                             ? &SlotPlayer::AdvanceSlip
           : use == HANDLER_ADVANCE_GROUND_MOVE43                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SQUAT9                            ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_FACING_REVERSAL9                  ? &SlotPlayer::AdvanceFacingReversal
           : use == HANDLER_ADVANCE_FACING_REVERSAL8                  ? &SlotPlayer::AdvanceFacingReversal
           : use == HANDLER_ADVANCE_FACING_REVERSAL7                  ? &SlotPlayer::AdvanceFacingReversal
           : use == HANDLER_ADVANCE_GROUND_MOVE42                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SQUAT8                            ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_SLIP5                             ? &SlotPlayer::AdvanceSlip
           : use == HANDLER_ADVANCE_GROUND_MOVE41                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_POUND2                     ? &SlotPlayer::AdvanceGroundPound
           : use == HANDLER_ADVANCE_PLACE_AT_ENTRANCE2                ? &SlotPlayer::AdvancePlaceAtEntrance
                                                                      : &SlotPlayer::AdvanceWallWalk;
}
PlaneVector gSlopeFollowHalfExtents(0x6000, 0x6000);
inline SlotPlayerFn SlotPlayer::HandlerForGroup13(s32 use) {
    return use == HANDLER_ADVANCE_SLIP10                            ? &SlotPlayer::AdvanceSlip
           : use == HANDLER_ADVANCE_SLIP9                           ? &SlotPlayer::AdvanceSlip
           : use == HANDLER_ADVANCE_GROUND_POUND4                   ? &SlotPlayer::AdvanceGroundPound
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE14              ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_ENTER_DOOR                      ? &SlotPlayer::AdvanceEnterDoor
           : use == HANDLER_ADVANCE_STOP_THEN_ENTRANCE_OR_END_LEVEL ? &SlotPlayer::AdvanceStopThenEntranceOrEndLevel
           : use == HANDLER_ADVANCE_DEATH4                          ? &SlotPlayer::AdvanceDeath
           : use == HANDLER_ADVANCE_GROUND_MOVE51                   ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_FALL30                          ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_SWIM12                          ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_GROUND_MOVE50                   ? &SlotPlayer::AdvanceGroundMove
                                                                    : &SlotPlayer::AdvancePlaceAtEntrance;
}
inline SlotPlayerFn SlotPlayer::AdvanceFall31Func() {  // PORT: by value, was a reference to a temporary
    return &SlotPlayer::AdvanceFall;
}
inline SlotPlayerFn SlotPlayer::HandlerForGroup14(s32 use) {
    return use == HANDLER_ADVANCE_PLACE_AT_ENTRANCE4                  ? &SlotPlayer::AdvancePlaceAtEntrance
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE6            ? &SlotPlayer::AdvanceNetOrPeaPlantMove
           : use == HANDLER_ADVANCE_SLIP11                            ? &SlotPlayer::AdvanceSlip
           : use == HANDLER_ADVANCE_SWIM13                            ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_TREE_CLIMB2                       ? &SlotPlayer::AdvanceTreeClimb
           : use == HANDLER_ADVANCE_FACING_REVERSAL10                 ? &SlotPlayer::AdvanceFacingReversal
           : use == HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE5            ? &SlotPlayer::AdvanceNetOrPeaPlantMove
           : use == HANDLER_ADVANCE_WALL_WALK5                        ? &SlotPlayer::AdvanceWallWalk
           : use == HANDLER_ADVANCE_WALL_JUMP4                        ? &SlotPlayer::AdvanceWallJump
           : use == HANDLER_ADVANCE_WALL_JUMP3                        ? &SlotPlayer::AdvanceWallJump
           : use == HANDLER_ADVANCE_GROUND_MOVE55                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_EXIT_PIPE_LEFT2                   ? &SlotPlayer::AdvanceExitPipeLeft
           : use == HANDLER_ADVANCE_GROUND_MOVE54                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE53                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_WALL_SLIDE                        ? &SlotPlayer::AdvanceWallSlide
           : use == HANDLER_ADVANCE_GOAL_JUMP_FACING_ZERO             ? &SlotPlayer::AdvanceGoalJumpFacingZero
           : use == HANDLER_ADVANCE_GROUND_MOVE52                     ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_BURIED2                           ? &SlotPlayer::AdvanceBuried
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE17                ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE16                ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_BLUE_SHELL_SLIDE15                ? &SlotPlayer::AdvanceBlueShellSlide
           : use == HANDLER_ADVANCE_MONKEY_START_AND_WAIT_RIGHT2      ? &SlotPlayer::AdvanceMonkeyStartAndWaitRight
           : use == HANDLER_ADVANCE_FALL32                            ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_ANIMATION_ZERO_AND_SKIP_MOVEMENT3 ? &SlotPlayer::AdvanceAnimationZeroAndSkipMovement
                                                                      : &SlotPlayer::AdvanceGroundPound;
}
PlaneVector gUnreadPlaneVector(0x6000, 0x4000);
Vector gContactPosition(0, 0, 0);
const s32 gVerticalAccelerationTables[2][17] = {{-0x580, -0x100, -0x400, -0x400, -0xb0, -0x70, -0x180, -0x200, -0x100,
                                                 -0x800, -0x200, -0x250, -0x580, -0x400, -0x580, -0x580, -0x300},
                                                {-0x180, -0xb0, -0x100, -0x100, -0xb0, -0x70, -0x180, -0x200, -0x100,
                                                 -0x800, -0x200, -0x250, -0x580, -0x400, -0x580, -0x580, -0x300}};
const BurstCircle gTimerDigitBurstCircles6[6] = {
    {0x3d000, -0x28000, 0x10}, {0x9a000, -0x3d000, 0x10}, {0xb9000, -0x28000, 0x10},
    {0x5c000, -0x3d000, 0x10}, {0x7b000, -0x28000, 0x10}, {0xb9000, -0x28000, 0xa},
};
inline SlotPlayerFn SlotPlayer::HandlerForGroup15(s32 use) {
    return use == HANDLER_ADVANCE_GROUND_MOVE62           ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GROUND_MOVE61         ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_GUIDED_THEN_PREV_FUNC ? &SlotPlayer::AdvanceGuidedThenPrevFunc
           : use == HANDLER_ADVANCE_GROUND_MOVE60         ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SWIM18                ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_GROUND_MOVE59         ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SWIM17                ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_GROUND_MOVE58         ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SWIM16                ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_GROUND_MOVE57         ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SQUAT13               ? &SlotPlayer::AdvanceSquat
           : use == HANDLER_ADVANCE_FALL34                ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_SWIM15                ? &SlotPlayer::AdvanceSwim
           : use == HANDLER_ADVANCE_FALL33                ? &SlotPlayer::AdvanceFall
           : use == HANDLER_ADVANCE_GROUND_MOVE56         ? &SlotPlayer::AdvanceGroundMove
           : use == HANDLER_ADVANCE_SLIP12                ? &SlotPlayer::AdvanceSlip
                                                          : &SlotPlayer::AdvanceSwim;
}
const BurstCircle gTimerDigitBurstCircles4[4] = {
    {0x3d000, -0x28000, 0x14},
    {0x9e000, -0x4b000, 0x14},
    {0x6b000, -0x4b000, 0x14},
    {0xcd000, -0x1c000, 0xa},
};
const BurstCircle gTimerDigitBurstCircles7[7] = {
    {0x3d000, -0x28000, 0x10}, {0x8a000, -0x4e000, 0xc}, {0x45000, -0x4e000, 0x10}, {0xaf000, -0x33000, 0xc},
    {0x63000, -0x33000, 0x10}, {0xd5000, -0x20000, 0xc}, {0x8a000, -0x1e000, 0x10},
};
const PowerBoundsSet gPowerBoundsSetRow0 = {{
    {0x304001, -0x5000, 0x4000, 0},
    {0x1700005, -0x2000, 0x1000, 0x10000},
    {0x300009, 0x4000, 0xb000, 0x8000},
    {0x300009, 0x8000, 0x1000, 0x2000},
    {0x304001, -0x5000, 0x4000, 0},
    {0x1700005, -0x2000, 0x1000, 0xc000},
    {0x300009, 0x4000, 0xa000, 0x8000},
    {0x300009, 0x8000, 0x1000, 0x2000},
    {0x304001, -0x5000, 0x4000, 0},
    {0x1700005, -0x2000, 0x1000, 0x1000},
    {0x300009, -0x4000, -0xa000, 0x8000},
    {0x300009, 0x8000, 0x1000, 0x2000},
    {0x304001, -0x5000, 0x4000, 0},
    {0x1700005, -0x2000, 0x1000, 0x10000},
    {0x300009, 0x4000, 0xa000, 0x8000},
    {0x300009, 0x8000, 0x1000, 0x2000},
}};
void SlotPlayer::StartAnimationByEntranceType(s32 entranceType) {
    switch (entranceType) {
        case COURSE_ENTRY_TYPE_EXIT_PIPE_LEFT:
        case COURSE_ENTRY_TYPE_EXIT_PIPE_RIGHT:
        case COURSE_ENTRY_TYPE_EXIT_PIPE_LEFT_SHORT:
        case COURSE_ENTRY_TYPE_EXIT_PIPE_RIGHT_SHORT: {
            BOOL hasBlueShell = mPower == SLOT_PLAYER_STATE_POWER_BLUE_SHELL;
            if (hasBlueShell) {
                StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
                mModelVerticalOffset = 0x1000;
            } else {
                StartAnm(PLAYER_ANIMATION_LOW_WALK, 0, 0, 0x1000, 0);
            }
            break;
        }
        case 2:
        case COURSE_ENTRY_TYPE_EXIT_WITHOUT_DOOR:
        case COURSE_ENTRY_TYPE_EXIT_SECOND_DOOR:
            StartAnm(PLAYER_ANIMATION_DOOR_WALK, 0, 0, 0x1000, 0);
            mDiffuseColor.mChannels[0] = 0;
            mDiffuseColor.mChannels[1] = 0;
            mDiffuseColor.mChannels[2] = 0;
            mDiffuseColor.mTargetChannels[0] = -1;
            mDiffuseColor.mTargetChannels[1] = -1;
            mDiffuseColor.mTargetChannels[2] = -1;
            mAmbientColor.mChannels[0] = 0;
            mAmbientColor.mChannels[1] = 0;
            mAmbientColor.mChannels[2] = 0;
            mAmbientColor.mTargetChannels[0] = -1;
            mAmbientColor.mTargetChannels[1] = -1;
            mAmbientColor.mTargetChannels[2] = -1;
            break;
        default:
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
            break;
    }
}

void SlotPlayer::StartActionByEntranceType(u8 entranceType) {
    static SlotPlayerVoidNoArgFn startFuncs[22] = {
        HandlerForGroup2(HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO),
        HandlerForGroup2(HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO2),
        HandlerForGroup2(HANDLER_START_EXIT_FIRST_DOOR),
        HandlerForGroup2(HANDLER_START_EXIT_PIPE_UP),
        HandlerForGroup2(HANDLER_START_EXIT_PIPE_DOWN),
        HandlerForGroup2(HANDLER_START_EXIT_PIPE_LEFT),
        HandlerForGroup2(HANDLER_START_EXIT_PIPE_RIGHT),
        HandlerForGroup2(HANDLER_START_DEFAULT_ACTION_AND_JUMP),
        HandlerForGroup2(HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO3),
        HandlerForGroup2(HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO4),
        HandlerForGroup2(HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO5),
        HandlerForGroup11(HANDLER_START_DEFAULT_ACTION_AT_DEPTH_ZERO6),
        HandlerForGroup11(HANDLER_START_EXIT_FIRST_DOOR2),
        HandlerForGroup11(HANDLER_START_ENTRANCE_BEHIND_LAYER),
        HandlerForGroup11(HANDLER_START_EXIT_WITHOUT_DOOR),
        HandlerForGroup11(HANDLER_START_EXIT_SECOND_DOOR),
        HandlerForGroup3(HANDLER_START_EXIT_PIPE_UP_SHORT),
        HandlerForGroup3(HANDLER_START_EXIT_PIPE_DOWN_SHORT),
        HandlerForGroup3(HANDLER_START_EXIT_PIPE_LEFT_SHORT),
        HandlerForGroup3(HANDLER_START_EXIT_PIPE_RIGHT_SHORT),
        HandlerForGroup3(HANDLER_START_ENTRANCE_RISE),
        HandlerForGroup3(HANDLER_START_PEA_PLANT_ENTRANCE),
    };
    (this->*startFuncs[entranceType])();
}

const BoundsRect gSecondColliderBoundsDefault = {0x1000, 0x2000, 0x3000, 0x2000};
void SlotPlayer::SetupByEntranceType(u8 entranceType) {
    mRotation.mAngleY = ComputeFacingAngle(mFacing);
    u16 firstColor = gMaterialDiffuse;
    mDiffuseColor.mChannels[0] = (firstColor & 0x1f) << 8;
    mDiffuseColor.mChannels[1] = ((firstColor & 0x3e0) >> 5) << 8;
    mDiffuseColor.mChannels[2] = ((firstColor & 0x7c00) >> 10) << 8;
    mDiffuseColor.mTargetChannels[0] = -1;
    mDiffuseColor.mTargetChannels[1] = -1;
    mDiffuseColor.mTargetChannels[2] = -1;
    u16 secondColor = gMaterialAmbient;
    mAmbientColor.mChannels[0] = (secondColor & 0x1f) << 8;
    mAmbientColor.mChannels[1] = ((secondColor & 0x3e0) >> 5) << 8;
    mAmbientColor.mChannels[2] = ((secondColor & 0x7c00) >> 10) << 8;
    mAmbientColor.mTargetChannels[0] = -1;
    mAmbientColor.mTargetChannels[1] = -1;
    mAmbientColor.mTargetChannels[2] = -1;
    static SlotPlayerVoidNoArgFn setupFuncs[22] = {
        0,
        0,
        HandlerForGroup4(HANDLER_SETUP_EXIT_FIRST_DOOR),
        HandlerForGroup4(HANDLER_SETUP_EXIT_PIPE_UP),
        HandlerForGroup4(HANDLER_SETUP_EXIT_PIPE_DOWN),
        HandlerForGroup4(HANDLER_SETUP_EXIT_PIPE_LEFT),
        HandlerForGroup4(HANDLER_SETUP_EXIT_PIPE_RIGHT),
        0,
        0,
        0,
        0,
        0,
        0,
        HandlerForGroup4(HANDLER_STOP_AND_PLACE_BEHIND_LAYER),
        HandlerForGroup4(HANDLER_SETUP_EXIT_WITHOUT_DOOR),
        HandlerForGroup4(HANDLER_SETUP_EXIT_SECOND_DOOR),
        HandlerForGroup4(HANDLER_SETUP_EXIT_PIPE_UP2),
        HandlerForGroup4(HANDLER_SETUP_EXIT_PIPE_DOWN2),
        HandlerForGroup4(HANDLER_SETUP_EXIT_PIPE_LEFT2),
        HandlerForGroup4(HANDLER_SETUP_EXIT_PIPE_RIGHT2),
        HandlerForGroup4(HANDLER_SETUP_ENTRANCE_RISE),
        HandlerForGroup4(HANDLER_SETUP_PEA_PLANT_ENTRANCE),
    };
    if (setupFuncs[entranceType] == 0) {
        return;
    }
    (this->*setupFuncs[entranceType])();
    s16 tableValue = gEntranceInvulnerableTimers[entranceType];
    if (tableValue >= 0) {
        mInvulnerableTimer = tableValue;
    }
}

s32 *gJumpStageEndAnimationTables[4] = {gJumpKindEndAnimationTable, gJumpStage1And2EndAnimationTable,
                                        gJumpStage1And2EndAnimationTable, gJumpKindEndAnimationTable};
void EndGroupObjectsOutsideSlotRect(void) {
    BOOL isFlagged = gLinkSessionKind != 0;
    if (isFlagged) {
        return;
    }
    ReactiveObject *listObject = (ReactiveObject *) FindNextObjectOfCategory(2, NULL);
    while (listObject != NULL) {
        BOOL isKindMatch = listObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
        if (isKindMatch) {
            if (listObject->IsAnySlotObjectInSameRect() == 0) {
                listObject->RequestEndAndAdjustEntry(listObject->mDefeated);
            }
        }
        listObject = (ReactiveObject *) FindNextObjectOfCategory(2, listObject);
    }
}

static inline BOOL IsSameValueForPlaceAtEntrance(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL IsNonZeroForPlaceAtEntrance(s32 value) {
    return value != 0;
}

BOOL SlotPlayer::AdvancePlaceAtEntrance(s32 flag) {
    s32 slot;
    BOOL isCurrentSlot;
    u8 slotFlags;
    s32 slotValue;
    s32 funcArgument;
    u8 *valuePtr;
    u8 entranceType;
    u8 *flagsPtr;
    u8 value;
    u8 slotBit;
    BOOL isUnblocked;

    Vector position;
    slot = mOwnerSlot;
    isCurrentSlot = slot == gCurrentSlot;
    switch (mActionFuncStep) {
        case -1:
            break;
        case 0:
            mActionFuncStep++;
            mUnk_b68 = 0;
            if (flag != 0) {
                mUnk_b68 = 1;
            } else {
                slotFlags = gSlotFlags[slot];
                if ((u8) (slotFlags & 8) != 0) {
                    gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] = 1;
                } else if ((u8) (slotFlags & 2) != 0) {
                    gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] = 8;
                } else if ((u8) (slotFlags & 4) != 0) {
                    gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] = 9;
                } else {
                    gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] =
                        GetShapeIndexForCharacter(GetSlotCharacter(slot));
                }
            }
            gSlotFlags[slot] &= ~6;
            gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot] |=
                SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY | SCREEN_TRANSITION_FLAG_FADE_OUT_REQUEST;
            gFadeOutRequestedSlotBits |= (u8) (1 << slot);
            {
                slotValue = GetSlotSeqId(slot);
                if (isCurrentSlot != 0) {
                    if (((gTimeRemaining + 0xfff) >> 12) != 0 && slotValue < 0x70 && slotValue != gRememberedSeqId) {
                        StopSeqIfNoRequestAndSetLoadPending(30);
                    }
                }
            }
            ApplyPendingFlagTimers();
            break;
        default:
            switch (mActionFuncStep) {
                case SLOT_PLAYER_ENTRANCE_PLACE_FADE_OUT:
                    if (IsSameValueForPlaceAtEntrance(gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot] &
                                                          SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY,
                                                      0)) {
                        mActionFuncStep++;
                    }
                    break;
                case SLOT_PLAYER_ENTRANCE_PLACE_POSITION:
                    if (mUnk_b68 != 0) {
                        NopBeforeLifeRemovedReset();
                        mLifeRemoved = 0;
                        mIsContactRefreshEnabled = 1;
                        mMotionFlags = 0;
                        mActionFlags = 0;
                        gDeathStartedForScroll[mOwnerSlot] = 0;
                        mMoveSpeed = 0;
                        mTargetSpeed = 0;
                        mVelocity.x = 0;
                        mVelocity.y = 0;
                        mVelocity.z = 0;
                        funcArgument = 0;
                        SetCurrentFunc(HandlerForGroup5(HANDLER_ADVANCE_GROUND_MOVE10), (s32) &funcArgument);
                        mPower = 0;
                        mPrevPower = mPower;
                        mRequestedPower = mPrevPower;
                        mCharacterModel.MoveAnimationObjects(mModelIndex, gPowerTable[mRequestedPower].mModelIndex);
                        StartTexturePatternAnimation(0);
                        ResetState();
                        mInvulnerableTimer = 0x23;
                        position = SetSlotEntryAndComputePosition((u8) slot);
                        SetPosXY(&position);
                        mActionFlags |= PLAYER_FLAG_HIDDEN;
                    } else {
                        position = ComputeEntryPositionAndSetSlotBit(gSlotEntryIds[slot], slot);
                        mPos.x = position.x;
                        mPos.y = position.y;
                        entranceType = gSlotEntries[slot]->mEntranceType;
                        if (entranceType != 2 && entranceType != COURSE_ENTRY_TYPE_EXIT_WITHOUT_DOOR &&
                            entranceType != COURSE_ENTRY_TYPE_EXIT_SECOND_DOOR) {
                            mActionFlags &= ~PLAYER_FLAG_HIDDEN;
                            mIsVisible = 1;
                        }
                    }
                    mContainingRectId = gSlotEntries[slot]->mContainingRectId;
                    if (isCurrentSlot != 0) {
                        UploadExtendedPalettes(mContainingRectId);
                        ApplyRectLightingIfCurrentSlot(slot);
                    }
                    ResetSlotZoom(ComputeEntryZoom(gSlotEntryIds[slot]), (u8) slot);
                    gIsSoundRequestSkippedForSlot[slot] = 0;
                    EndGroupObjectsOutsideSlotRect();
                    StartAnimationByEntranceType(gSlotEntries[slot]->mEntranceType);
                    SetupByEntranceType(gSlotEntries[slot]->mEntranceType);
                    mViewCenterKind = SLOT_PLAYER_VIEW_FOLLOW_PLAYER;
                    position.x = mPos.x;
                    position.y = mPos.y;
                    position.z = mPos.z;
                    gSlotViewCenterPos[slot].x = position.x;
                    gSlotViewCenterPos[slot].y = position.y;
                    gSlotViewCenterPos[slot].z = position.z;
                    gTileMapView->ResetSlot(&gSlotViewCenterPos[slot], (u16) slot, 0);
                    mActionFuncStep++;
                    if (!IsNonZeroForPlaceAtEntrance(gLinkSessionKind)) {
                        LoadGroupWhenIdDiffers();
                    }
                    if ((u8) (gSlotFlags[slot] & 8) == 0) {
                        ResumeOtherSlotObjects();
                    }
                    break;
                case SLOT_PLAYER_ENTRANCE_PLACE_ENTRY_OBJECTS: {
                    ResetPrevViewAndCreateEntryObjects((u8) slot);
                    gTileMapView->ApplyRectsAndRefreshSlots();
                    mActionFuncStep++;
                    flagsPtr = &gSlotFlags[slot];
                    if ((u8) (*flagsPtr & 8) != 0) {
                        gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] = 1;
                    } else {
                        valuePtr = &gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot];
                        value = *valuePtr;
                        if (value == 8) {
                            *valuePtr = 9;
                        } else if (value == 9) {
                            *valuePtr = 8;
                        } else {
                            *valuePtr = GetShapeIndexForCharacter(GetSlotCharacter(slot));
                        }
                    }
                    if ((gSlotEntries[slot]->mFlags & 1) != 0) {
                        *flagsPtr |= 1;
                    } else {
                        *flagsPtr &= ~1;
                    }
                    gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot] |=
                        SCREEN_TRANSITION_FLAG_FADE_IN_BUSY | SCREEN_TRANSITION_FLAG_FADE_IN_REQUEST;
                    slotBit = 1 << slot;
                    *flagsPtr &= ~8;
                    gFadeOutRequestedSlotBits &= ~slotBit;
                    if (isCurrentSlot != 0) {
                        isUnblocked = TRUE;
                        if (IsNonZeroForPlaceAtEntrance(gLinkSessionKind)) {
                            if ((mStatusFlags & PLAYER_FLAG_ROUND_WON) != 0 ||
                                (mExtraFlags & PLAYER_FLAG_ROUND_LOST) != 0) {
                                isUnblocked = FALSE;
                            }
                        }
                        if (isUnblocked != 0) {
                            if (((gTimeRemaining + 0xfff) >> 12) != 0) {
                                SetAndMovePlayerVolume(0x7f, 1);
                                if (mUnk_b68 == 0) {
                                    StartSeqRememberingId(GetSlotSeqId(slot));
                                }
                            }
                        }
                        if ((gSlotEntries[slot]->mFlags & 1) != 0) {
                            reg_GX_POWCNT &= ~0x8000;
                        } else {
                            reg_GX_POWCNT |= 0x8000;
                        }
                    }
                    break;
                }
                case SLOT_PLAYER_ENTRANCE_PLACE_START_ACTION:
                    if (mUnk_7b6 == 1) {
                        StartActionByEntranceType(gSlotEntries[slot]->mEntranceType);
                        break;
                    }
                    if (IsNonZeroForPlaceAtEntrance(gLinkSessionKind)) {
                        if ((mExtraFlags & PLAYER_FLAG_ROUND_LOST) == 0) {
                            if (IsSameValueForPlaceAtEntrance(
                                    gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot] &
                                        SCREEN_TRANSITION_FLAG_FADE_IN_BUSY,
                                    0)) {
                                gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] =
                                    GetShapeIndexForCharacter(GetSlotCharacter(slot));
                                if (mUnk_b68 != 0) {
                                    StartEntranceBehindLayer();
                                } else {
                                    StartActionByEntranceType(gSlotEntries[slot]->mEntranceType);
                                }
                            }
                        }
                    } else if (IsSameValueForPlaceAtEntrance(
                                   gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot] &
                                       SCREEN_TRANSITION_FLAG_FADE_IN_BUSY,
                                   0)) {
                        gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] =
                            GetShapeIndexForCharacter(GetSlotCharacter(slot));
                        if (mUnk_b68 != 0) {
                            StartEntranceBehindLayer();
                        } else {
                            StartActionByEntranceType(gSlotEntries[slot]->mEntranceType);
                        }
                    }
                    break;
            }
            break;
    }
    return TRUE;
}

static inline BOOL IsFadeOutNotBusyForEntrance(u8 levelFlags) {
    return (levelFlags & SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY) == 0;
}

static inline BOOL IsFadeInNotBusyForEntrance(u8 levelFlags) {
    return (levelFlags & SCREEN_TRANSITION_FLAG_FADE_IN_BUSY) == 0;
}

BOOL SlotPlayer::AdvanceEntranceSetupAndStart(s32 funcArgument) {
    Vector unusedPos;
    s32 slot = mOwnerSlot;
    if (mActionFuncStep != -1) {
        if (mActionFuncStep == 0) {
            mActionFuncStep = mActionFuncStep + 1;
            gScreenTransitionHolder.mScreenTransition.mScreenFlags[slot] &= ~SCREEN_TRANSITION_FLAG_MAIN_SCREEN;
            gScreenTransitionHolder.mScreenTransition.mScreenFlags[slot] |= SCREEN_TRANSITION_FLAG_SUB_SCREEN;
            gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot] |=
                SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY | SCREEN_TRANSITION_FLAG_FADE_OUT_REQUEST;
        } else {
            switch (mActionFuncStep) {
                case SLOT_PLAYER_ENTRANCE_SETUP_FADE_OUT:
                    if (IsFadeOutNotBusyForEntrance(gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot]) != 0) {
                        mActionFuncStep++;
                    }
                    break;
                case SLOT_PLAYER_ENTRANCE_SETUP_BY_TYPE:
                    gSlotEntrySetupPending[slot] = 1;
                    SetupByEntranceType(gSlotEntries[slot]->mEntranceType);
                    mActionFuncStep++;
                    break;
                case SLOT_PLAYER_ENTRANCE_SETUP_FADE_IN:
                    if (gSlotEntrySetupPending[slot] == 0 ||
                        (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 0x2000) != 0) {
                        mActionFuncStep++;
                        gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot] |=
                            SCREEN_TRANSITION_FLAG_FADE_IN_BUSY | SCREEN_TRANSITION_FLAG_FADE_IN_REQUEST;
                    }
                    break;
                case SLOT_PLAYER_ENTRANCE_SETUP_START_ACTION:
                    if (IsFadeInNotBusyForEntrance(gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot]) != 0) {
                        gScreenTransitionHolder.mScreenTransition.mScreenFlags[slot] |=
                            SCREEN_TRANSITION_FLAG_MAIN_SCREEN;
                        gScreenTransitionHolder.mScreenTransition.mScreenFlags[slot] &=
                            ~SCREEN_TRANSITION_FLAG_SUB_SCREEN;
                        StartActionByEntranceType(gSlotEntries[slot]->mEntranceType);
                    }
                    break;
            }
        }
    }
    return TRUE;
}

void SlotPlayer::StartFootstepSoundBySurface() {
    if (DoesAnimationReachListedFrame() == 0) {
        return;
    }
    if ((mSurfaceFlags & 0x20) != 0) {
        StartSoundStackedWithVolume(0x157, &mPos, 0x7f);
        mTrackedEmitterHandles[9] =
            KeepOrAddEmitterEntry(mTrackedEmitterHandles[9], 0xf1, mPos, NULL, NULL, NULL, NULL);
    } else if ((mSurfaceFlags & 0x40) != 0) {
        StartSoundStackedWithVolume(0x156, &mPos, 0x7f);
        mTrackedEmitterHandles[11] =
            KeepOrAddEmitterEntry(mTrackedEmitterHandles[11], 0xed, mPos, NULL, NULL, NULL, NULL);
    } else {
        StartSoundStacked(0x154, &mPos);
    }
}

void SlotPlayer::StartApproachPointX() {
    Vector position(mApproachPoint.mPos.x, mApproachPoint.mPos.y, mApproachPoint.mPos.z);
    u8 isRight = mPos.x > position.x;
    mFacing = isRight;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mTargetSpeed = mPowerRecord->mTargetSpeedNoRunKey * gSideSigns[isRight];
    mSpeedPerCall = gAccelerationTable.mDefaultAcceleration;
    mVerticalAcceleration = 0;
    mVerticalTarget = -0x4000;
}

BOOL SlotPlayer::AdvanceApproachPointX() {
    BOOL isArrived = FALSE;
    if (ApproachFacingAngle(0) != 0) {
        Vector *pointPtr = &mApproachPoint.mPos;
        Vector point = *pointPtr;
        s32 distance = point.x - mPos.x;
        if (distance < 0) {
            distance = -distance;
        }
        if (distance == 0) {
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            isArrived = TRUE;
        } else if (distance < 0x20000) {
            mTargetSpeed = 0x800;
        }
        ApproachTargetSpeed();
        mVelocity.x = mMoveSpeed;
        mPos.x = mPos.x + mVelocity.x;
        if (mMoveSpeed < 0) {
            if (mPos.x < point.x) {
                mPos.x = point.x;
            }
        } else {
            if (mPos.x > point.x) {
                mPos.x = point.x;
            }
        }
        RefreshMoveAnimation(0, 1);
    }
    return isArrived;
}

void SlotPlayer::SetupAngleTargetByApproachDepth() {
    Vector unusedPos(mApproachPoint.mPos.x, mApproachPoint.mPos.y, mApproachPoint.mPos.z);
    if (mPos.z > mApproachPoint.mPos.z) {
        mTargetAngleY = -0x8000;
    } else {
        mTargetAngleY = 0;
    }
}

BOOL SlotPlayer::AdvanceAngleToTarget() {
    BOOL isArrived = FALSE;
    if (ApproachTargetAngleByDivisor(&mRotation.mAngleY, mTargetAngleY, 0x100, 0x1000, 0x800) == 0) {
        isArrived = TRUE;
    }
    return isArrived;
}

void SlotPlayer::StartJumpWithDepthVelocity() {
    Vector *pointPtr = &mApproachPoint.mPos;
    Vector point = *pointPtr;
    StartAnm(PLAYER_ANIMATION_JUMP, 0, 0, 0x800, 0);
    mVelocity.z = -0x7000;
    mVelocity.y = 0x3800;
    mVerticalTarget = -0x4000;
    UpdateGravityByRiseBands();
}

BOOL SlotPlayer::AdvanceLowerToPointY() {
    Vector *pointPtr = &mApproachPoint.mPos;
    Vector point = *pointPtr;
    BOOL isLanded = FALSE;
    mPos.y = mPos.y + mVelocity.y;
    mPos.z = mPos.z + mVelocity.z;
    if (mVelocity.y < 0) {
        if (mPos.y <= point.y) {
            mPos.y = point.y;
            isLanded = TRUE;
        }
    }
    UpdateGravityByRiseBands();
    ApproachTargetVelocityY();
    return isLanded;
}

void SlotPlayer::StartRiseWithSpeed(s32 speed) {
    StartAnm(PLAYER_ANIMATION_JUMP, 0, 0, 0x800, 0);
    mVelocity.y = speed;
    mVerticalTarget = -0x4000;
    UpdateGravityByRiseBands();
}

void SlotPlayer::StartRiseWithMoveSpeed() {
    mMoveSpeed = 0x800;
    mTargetSpeed = 0x800;
    StartRiseWithSpeed(0x5000);
}

BOOL SlotPlayer::AdvanceRiseUntilFalling(s32 isContactRefreshEnabled) {
    UpdateGravityByRiseBands();
    ApproachSpeedAndVelocityY();
    AdvancePosByVelocity();
    if (isContactRefreshEnabled != 0) {
        mMainTileContact.ClearDeltaRefreshTopContactWithLine();
    }
    return mVelocity.y < 0;
}

void SlotPlayer::StartAnimationZeroAndClearSpeeds() {
    StartAnm(PLAYER_ANIMATION_WAIT, 1, 0, 0x800, 0);
    mVelocity.y = 0;
    mMoveSpeed = 0;
    mTargetSpeed = 0;
    mVerticalTarget = 0;
}

void SlotPlayer::StartTreeStartAtTargetPosX() {
    StartAnm(PLAYER_ANIMATION_TREE_START, 0, 0, 0x1000, 0);
    mRotation.mAngleX = 0;
    mPos.x = mTargetPos.x;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
}

BOOL SlotPlayer::IsAnimationAtEndWrapper() {
    return IsAnimationAtEnd();
}

void SlotPlayer::StartTreePose() {
    StartAnm(PLAYER_ANIMATION_TREE_POSE, 0, 0, 0x800, 0);
    mVelocity.y = -0x1800;
    mMainTileContact.mPrevPos.mX = 0;
    mMainTileContact.mPrevPos.mY = 0;
    mMainTileContact.mPosDelta.mX = 0;
    mMainTileContact.mPosDelta.mY = 0;
}

BOOL SlotPlayer::AdvanceDropUntilGroundContact() {
    mPos.y = mPos.y + mVelocity.y;
    if ((mMainTileContact.ClearDeltaRefreshTopContactWithLine() & TILE_CONTACT_TOP_MASK) != 0) {
        mVelocity.y = 0;
        return TRUE;
    }
    return FALSE;
}

void SlotPlayer::StartTreeWait() {
    StartAnm(PLAYER_ANIMATION_TREE_WAIT, 0, 0, 0x800, 0);
    mActionFuncTimer = 10;
}

BOOL SlotPlayer::AdvanceTreeWaitFacingAngle() {
    if (DecrementSignedHalfwordUnlessZero(&mActionFuncTimer) == 0 && (mMotionFlags & PLAYER_FLAG_GOAL_FLAG_AT_BOTTOM) != 0) {
        if (AdvanceFacingAngleToward(-0x4000, 10) == 0) {
            mActionFuncTimer = 10;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::DecrementTimer() {
    return DecrementSignedHalfwordUnlessZero(&mActionFuncTimer) == 0;
}

void SlotPlayer::StartGoalJump() {
    mRotation.mAngleY = 0x4000;
    mActionFuncTimer = 0x78;
    mVelocity.y = 0x4800;
    mVerticalAcceleration = -0x400;
    mVerticalTarget = -0x4000;
    mMoveSpeed = 0x2000;
    mTargetSpeed = 0x2000;
    StartAnm(PLAYER_ANIMATION_GOAL_JUMP, 0, 0, 0x800, 0);
    mMainTileContact.mPrevPos.mX = 0;
    mMainTileContact.mPrevPos.mY = 0;
    mMainTileContact.mPosDelta.mX = 0;
    mMainTileContact.mPosDelta.mY = 0;
}

BOOL SlotPlayer::AdvanceGoalJump() {
    ApproachSpeedAndVelocityY();
    AdvancePosByVelocity();
    mContactFlags = 0;
    mSurfaceFlags = 0;
    if ((mMainTileContact.ClearDeltaRefreshTopContactWithLine() & TILE_CONTACT_TOP_MASK) != 0) {
        switch ((s32) mMainTileContact.GetBestTileType()) {
            case TILE_TYPE_ICE:
                mContactFlags |= SLOT_PLAYER_CONTACT_ICE;
                break;
            case 0x2000:
                mSurfaceFlags |= 0x20;
                break;
            case 0x9000:
                mContactFlags |= 0x1000000;
                break;
            case 0xe000:
                mSurfaceFlags |= 0x40;
                break;
            case 0xf000:
                mSurfaceFlags |= 0x80;
                break;
        }
        mMoveSpeed = 0;
        mTargetSpeed = 0;
        return TRUE;
    }
    return FALSE;
}

void SlotPlayer::StartGoalJumpEdAnimation() {
    StartAnm(PLAYER_ANIMATION_GOAL_JUMP_ED, 0, 0, 0x1000, 0);
}

BOOL SlotPlayer::IsGoalJumpEdAnimationAtEndWrapper() {
    return IsAnimationAtEnd();
}

BOOL SlotPlayer::AdvanceFacingAngleToZero() {
    return AdvanceFacingAngleToward(0, 10) == 0;
}

void SlotPlayer::StartGoalPutonCap() {
    StartAnm(PLAYER_ANIMATION_GOAL_PUTON_CAP, 0, 0, 0x1000, 0);
    mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_CAP;
}

BOOL SlotPlayer::AdvanceGoalPutonCapSecondPart() {
    u32 frame = GetAnimationFrame();
    if (frame > 0x28 && frame < 0x69) {
        mCharacterModel.mDrawFlags |= CHARACTER_MODEL_DRAW_FLAG_CAP;
    } else {
        mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_CAP;
    }
    if (mOwnerSlot == gCurrentSlot) {
        if (DoesAnimationReachFrame(0x29) != 0) {
            StartSoundIdStacked(gAnimationSoundIds[mTableSetIndex], NULL);
        }
    }
    return IsAnimationAtEnd();
}

BOOL SlotPlayer::AdvanceGoalPutonCapFirstPart() {
    u32 frame = GetAnimationFrame();
    if (frame > 0x28 && frame < 0x69) {
        mCharacterModel.mDrawFlags |= CHARACTER_MODEL_DRAW_FLAG_CAP;
    } else {
        mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_CAP;
    }
    if (mOwnerSlot == gCurrentSlot) {
        if (DoesAnimationReachFrame(0x29) != 0) {
            StartSoundIdStacked(gAnimationSoundIds[mTableSetIndex], NULL);
        }
    }
    if (DoesAnimationReachFrame(0x3b) == 0) {
        return FALSE;
    }
    SetAnimationSpeed(0);
    return TRUE;
}

void SlotPlayer::StartBigGoalAnimationAndSound() {
    StartAnm(PLAYER_ANIMATION_BIG_GOAL, 0, 0, 0x1000, 0);
    StartSoundIdStacked(gAnimationSoundIds[mTableSetIndex], NULL);
}

BOOL SlotPlayer::IsBigGoalAnimationAtEndWrapper() {
    return IsAnimationAtEnd();
}

void SlotPlayer::StartBossKeyGetAnimationAndSound() {
    StartAnm(PLAYER_ANIMATION_BOSS_KEY_GET, 0, 0, 0x1000, 0);
    StartSoundIdStacked(gAnimationSoundIds[mTableSetIndex], NULL);
}

void SlotPlayer::StartJrCrearAnimationAndSound() {
    StartAnm(PLAYER_ANIMATION_JR_CREAR, 0, 0, 0x1000, 0);
    StartSoundIdStacked(gAnimationSoundIds[mTableSetIndex], NULL);
}

void SlotPlayer::StartMFallWaitAnimation() {
    StartAnm(PLAYER_ANIMATION_M_FALL_WAIT, 0, 0, 0x1000, 0);
}

void SlotPlayer::StartMEscortAnimation() {
    StartAnm(PLAYER_ANIMATION_M_ESCORT, 0, 0, 0x1000, 0);
}

BOOL SlotPlayer::AdvanceMEscortAnimation() {
    if ((u32) GetAnimationFrame() < 0x32) {
        mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_CAP;
    } else {
        mCharacterModel.mDrawFlags |= CHARACTER_MODEL_DRAW_FLAG_CAP;
    }
    return IsAnimationAtEnd();
}

void SlotPlayer::StartMShyAnimation() {
    StartAnm(PLAYER_ANIMATION_M_SHY, 0, 0, 0x1000, 0);
}

BOOL SlotPlayer::IsMShyAnimationAtEndWrapper() {
    return IsAnimationAtEnd();
}

void SlotPlayer::StartMKissAnimation() {
    StartAnm(PLAYER_ANIMATION_M_KISS, 0, 0, 0x1000, 0);
}

BOOL SlotPlayer::IsMKissAnimationAtEndWrapper() {
    return IsAnimationAtEnd();
}

void SlotPlayer::StartRunOrShellInAnimation(s32 isBlueShell) {
    if (isBlueShell != 0) {
        mDrawScaleFactor = 0xf00;
        StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
        return;
    }
    s32 speedMagnitude = mMoveSpeed;
    s32 power = mPower;
    if (speedMagnitude < 0) {
        speedMagnitude = -speedMagnitude;
    }
    s32 animationSpeed;
    if (power == SLOT_PLAYER_STATE_POWER_GIANT) {
        if (speedMagnitude < mPowerRecord->mNoRunSpeed) {
            animationSpeed = 0x1000;
        } else {
            animationSpeed = MUL_FIXED12_ROUNDED(speedMagnitude, 0x1400);
            if (animationSpeed < 0x800) {
                animationSpeed = 0x800;
            }
            animationSpeed = animationSpeed >> 2;
            if (animationSpeed < 0x1000) {
                animationSpeed = 0x1000;
            } else {
                animationSpeed = MUL_FIXED12_ROUNDED(animationSpeed, 0x1800);
            }
        }
    } else {
        if (speedMagnitude < mPowerRecord->mNoRunSpeed) {
            animationSpeed = 0x2000;
        } else {
            animationSpeed = MUL_FIXED12_ROUNDED(speedMagnitude, 0x1800);
            if (animationSpeed < 0x800) {
                animationSpeed = 0x800;
            }
        }
    }
    if (power != SLOT_PLAYER_STATE_POWER_GIANT) {
        if (power == SLOT_PLAYER_STATE_POWER_TINY) {
            animationSpeed = animationSpeed << 1;
        }
    } else {
        StartAnm(PLAYER_ANIMATION_BIG_WALK, 1, 1, animationSpeed, 0);
        return;
    }
    StartAnm(PLAYER_ANIMATION_RUN, 0, 1, animationSpeed, 0);
    StartFootstepSoundBySurface();
}

void SlotPlayer::StartRunToRight(s32 isBlueShell) {
    mFacing = FACING_RIGHT;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mMoveSpeed = 0x1000;
    mTargetSpeed = 0x1000;
    mSpeedPerCall = 0xe0;
    mVerticalAcceleration = -0x580;
    mVerticalTarget = -0x4000;
    StartRunOrShellInAnimation(isBlueShell);
}

BOOL SlotPlayer::AdvanceRunToRight(s32 isBlueShell) {
    ApproachSpeedAndVelocityY();
    AdvancePosByVelocity();
    mContactFlags = 0;
    mSurfaceFlags = 0;
    if ((mMainTileContact.ClearDeltaRefreshTopContactWithLine() & TILE_CONTACT_TOP_MASK) != 0) {
        switch ((s32) mMainTileContact.GetBestTileType()) {
            case TILE_TYPE_ICE:
                mContactFlags |= SLOT_PLAYER_CONTACT_ICE;
                break;
            case 0x2000:
                mSurfaceFlags |= 0x20;
                break;
            case 0x9000:
                mContactFlags |= 0x1000000;
                break;
            case 0xe000:
                mSurfaceFlags |= 0x40;
                break;
            case 0xf000:
                mSurfaceFlags |= 0x80;
                break;
        }
    }
    if (mMainTileContact.RefreshSideContactFlags(&mMoveSpeed, 0) != 0) {
        mDrawScaleFactor = 0x1000;
        mMoveSpeed = 0;
        mTargetSpeed = 0;
        StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x1000, 0);
        return TRUE;
    }
    if (isBlueShell != 0) {
        mRotation.mAngleY = mRotation.mAngleY + (mMoveSpeed >> 1);
        if (mUnk_b62 != 0) {
            CreatePairEmittersBySpeedSign();
            StartSoundUnlessRunningWithVolume(0x162, &mPos, 0x7f);
        }
    } else {
        ApproachFacingAngle(0);
        StartRunOrShellInAnimation(isBlueShell);
    }
    return FALSE;
}

static inline BOOL IsSwimPaddleOrBigWaitAnimation(SlotPlayer *slotPlayer) {
    switch (slotPlayer->mAnimationIndex) {
        case PLAYER_ANIMATION_SWIM_WAIT:
        case PLAYER_ANIMATION_PADDLE_ONE:
        case PLAYER_ANIMATION_SWIM:
        case PLAYER_ANIMATION_PADDLE_TWO:
        case PLAYER_ANIMATION_PADDLE_CARRY:
        case PLAYER_ANIMATION_BIG_WAIT:
            return TRUE;
        default:
            return FALSE;
    }
}

static inline BOOL IsTinyInBDash(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_TINY;
}

BOOL SlotPlayer::ApproachTargetPosX(s32 distancePerCall) {
    if (mPos.x < mTargetPos.x) {
        mPos.x += distancePerCall;
        if (mPos.x >= mTargetPos.x) {
            mPos.x = mTargetPos.x;
            return TRUE;
        }
        return FALSE;
    } else if (mPos.x > mTargetPos.x) {
        mPos.x -= distancePerCall;
        if (mPos.x <= mTargetPos.x) {
            mPos.x = mTargetPos.x;
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

BOOL SlotPlayer::ApproachTargetPosXWithinRange(s32 distancePerCall, s32 rangeHalfWidth) {
    s32 rangeStart = mTargetPos.x - rangeHalfWidth;
    s32 rangeEnd = mTargetPos.x + rangeHalfWidth;
    if (mPos.x < rangeStart) {
        mPos.x += distancePerCall;
        if (mPos.x >= rangeStart) {
            mPos.x = rangeStart;
            return TRUE;
        }
        return FALSE;
    } else if (mPos.x > rangeEnd) {
        mPos.x -= distancePerCall;
        if (mPos.x <= rangeEnd) {
            mPos.x = rangeEnd;
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

BOOL SlotPlayer::ApproachTargetPosYWithOffset(s32 distancePerCall, s32 heightOffset) {
    s32 targetHeight = mTargetPos.y + heightOffset;
    if (mPos.y < targetHeight) {
        mPos.y += distancePerCall;
        if (mPos.y >= targetHeight) {
            mPos.y = targetHeight;
            return TRUE;
        }
        return FALSE;
    } else if (mPos.y > targetHeight) {
        mPos.y -= distancePerCall;
        if (mPos.y <= targetHeight) {
            mPos.y = targetHeight;
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

void SlotPlayer::StartMoveToFirstPathPoint() {
    u8 isReversed = gIsSlotPathReversed[mOwnerSlot];
    u8 pathId = gSlotPathIds[mOwnerSlot];
    PlaneVector offsetToPoint;
    Path *path = FindPathById(pathId);
    mPathPointIndex = isReversed == 1 ? (s16) (path->mPointCount - 2) : 1;
    PathPoint *point = gCourseTables[11].mPathPoints + (path->mFirstPointIndex + mPathPointIndex);
    offsetToPoint.mX = (point->mX << 12) - mPos.x;
    offsetToPoint.mY = (-point->mY << 12) - mPos.y;
    s32 distance = offsetToPoint.ComputeLength() & -0x1000;
    mUnk_b62 = distance >> 13;
    s32 stepVertical = FX_Div(offsetToPoint.mY, distance) << 1;
    mPathVelocity.mX = FX_Div(offsetToPoint.mX, distance) << 1;
    mPathVelocity.mY = stepVertical;
}

BOOL SlotPlayer::FollowPath(u16 *pointBitsOut) {
    u8 pathId = gSlotPathIds[mOwnerSlot];
    u8 isReversed = gIsSlotPathReversed[mOwnerSlot];
    Path *path = FindPathById(pathId);
    PlaneVector offsetToNext;
    PathPoint *point = gCourseTables[11].mPathPoints + (path->mFirstPointIndex + mPathPointIndex);
    *pointBitsOut = point->mBits;
    mUnk_b62 = mUnk_b62 - 1;
    if (mUnk_b62 < 0) {
        mPos.x = point->mX << 12;
        mPos.y = -point->mY << 12;
        if (isReversed == 1) {
            mPathPointIndex = mPathPointIndex - 1;
            if (mPathPointIndex < 0) {
                return TRUE;
            }
        } else {
            mPathPointIndex = mPathPointIndex + 1;
            if (mPathPointIndex >= path->mPointCount) {
                return TRUE;
            }
        }
        PathPoint *nextPoint = gCourseTables[11].mPathPoints + (path->mFirstPointIndex + mPathPointIndex);
        *pointBitsOut = nextPoint->mBits;
        offsetToNext.mX = (nextPoint->mX << 12) - mPos.x;
        offsetToNext.mY = (-nextPoint->mY << 12) - mPos.y;
        s32 distance = offsetToNext.ComputeLength() & -0x1000;
        mUnk_b62 = distance >> 13;
        s32 stepVertical = FX_Div(offsetToNext.mY, distance) << 1;
        mPathVelocity.mX = FX_Div(offsetToNext.mX, distance) << 1;
        mPathVelocity.mY = stepVertical;
    } else {
        mPos.x += mPathVelocity.mX;
        mPos.y += mPathVelocity.mY;
    }
    return FALSE;
}

void SlotPlayer::StartDeadPose() {
    StartAnm(PLAYER_ANIMATION_DEAD_POSE, 0, 0, 0x1000, 0);
    mMoveSpeed = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    mPos.y += 0x2000;
    mPos.z = 0x180000;
    mCharacterModel.mDrawFlags |= CHARACTER_MODEL_DRAW_FLAG_PART_HIGH;
    mVerticalTarget = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mVerticalAcceleration = 0;
}

BOOL SlotPlayer::NopAlwaysTrue() {
    return TRUE;
}

void SlotPlayer::StartDeathRise(s32 useFireJump) {
    if (useFireJump == 1) {
        StartAnm(PLAYER_ANIMATION_FIREJMP, 0, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0x3400;
        mVelocity.z = 0;
        mVerticalTarget = -0x4000;
    } else if (mPos.y + 0x20000 <= mSurfacePosY) {
        StartAnm(PLAYER_ANIMATION_SWIM_DEAD, 0, 0, 0x1000, 0);
        mVelocity.x = 0;
        mVelocity.y = 0x3000;
        mVelocity.z = 0;
        mVerticalTarget = -0x1000;
    } else {
        StartAnm(PLAYER_ANIMATION_DEAD, 0, 0, 0x1800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0x3400;
        mVelocity.z = 0;
        mVerticalTarget = -0x4000;
    }
    mCharacterModel.mDrawFlags |= CHARACTER_MODEL_DRAW_FLAG_PART_HIGH;
    mVerticalAcceleration = -0x200;
    mActionFuncTimer = 0x4d;
}

BOOL SlotPlayer::AdvanceDeathRiseAndFall() {
    if (mVelocity.y > 0x2800) {
        mVerticalAcceleration = -0x100;
    } else if (mVelocity.y > 0x800) {
        mVerticalAcceleration = -0x400;
    } else if (mVelocity.y > -0x800) {
        mVerticalAcceleration = -0xc0;
    } else {
        mVerticalAcceleration = -0x580;
    }
    mPos.y = mPos.y + mVelocity.y;
    ApproachTargetVelocityY();
    return DecrementSignedHalfwordUnlessZero(&mActionFuncTimer) == 0;
}

void SlotPlayer::StartFindAnimation() {
    StartAnm(PLAYER_ANIMATION_FIND, 0, 0, 0x1000, 0);
    mVerticalAcceleration = 0;
    mMoveSpeed = 0;
    mSurfaceVelocity.x = 0;
    mSurfaceVelocity.y = 0;
    mSurfaceVelocity.z = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
}

void SlotPlayer::StartFindLoopAnimation() {
    StartAnm(PLAYER_ANIMATION_FIND_LOOP, 0, 0, 0x1000, 0);
    mVerticalAcceleration = 0;
    mMoveSpeed = 0;
    mSurfaceVelocity.x = 0;
    mSurfaceVelocity.y = 0;
    mSurfaceVelocity.z = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
}

void SlotPlayer::StartFindSurpriseAnimation() {
    StartAnm(PLAYER_ANIMATION_FIND_SURPRISE, 0, 0, 0x1000, 0);
    mVerticalAcceleration = 0;
    mMoveSpeed = 0;
    mSurfaceVelocity.x = 0;
    mSurfaceVelocity.y = 0;
    mSurfaceVelocity.z = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
}

void SlotPlayer::StartBDashAnimation() {
    s32 speedMagnitude = mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed;
    s32 animationSpeed;
    if (speedMagnitude < mPowerRecord->mNoRunSpeed) {
        animationSpeed = 0x2000;
    } else {
        animationSpeed = MUL_FIXED12_ROUNDED(speedMagnitude, 0x1800);
        if (animationSpeed < 0x800) {
            animationSpeed = 0x800;
        }
    }
    if (IsTinyInBDash(this) != 0) {
        animationSpeed = animationSpeed << 1;
    }
    StartAnm(PLAYER_ANIMATION_B_DASH, 0, 0, animationSpeed, 0);
    StartFootstepSoundBySurface();
}

void SlotPlayer::StartBDashToRight() {
    mFacing = FACING_RIGHT;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mMoveSpeed = 0x2000;
    mTargetSpeed = 0x2000;
    mSpeedPerCall = 0xe0;
    mVerticalAcceleration = -0x580;
    mVerticalTarget = -0x4000;
    StartBDashAnimation();
    if (IsTinyInBDash(this) == 0) {
        mTopBoundsFirst = -0x8000;
        mTopBoundsSecond = 0x7000;
    }
}

BOOL SlotPlayer::AdvanceBDashToRight() {
    ApproachFacingAngle(0);
    ApproachSpeedAndVelocityY();
    AdvancePosByVelocity();
    mContactFlags = 0;
    mSurfaceFlags = 0;
    if ((mMainTileContact.ClearDeltaRefreshTopContactWithLine() & TILE_CONTACT_TOP_MASK) != 0) {
        switch ((s32) mMainTileContact.GetBestTileType()) {
            case TILE_TYPE_ICE:
                mContactFlags |= SLOT_PLAYER_CONTACT_ICE;
                break;
            case 0x2000:
                mSurfaceFlags |= 0x20;
                break;
            case 0x9000:
                mContactFlags |= 0x1000000;
                break;
            case 0xe000:
                mSurfaceFlags |= 0x40;
                break;
            case 0xf000:
                mSurfaceFlags |= 0x80;
                break;
        }
        mMoveSpeed = 0x2000;
        mTargetSpeed = 0x2000;
    } else if (IsTinyInBDash(this) != 0) {
        mMoveSpeed = 0;
        mTargetSpeed = 0;
    }
    StartBDashAnimation();
    return FALSE;
}

BOOL SlotPlayer::AdvanceLowerAndMoveToTargetX() {
    mPos.y -= 0x2000;
    mMainTileContact.ClearDeltaRefreshTopContactWithLine();
    s32 targetX = gMoveTargetPos[0];
    if (mPos.x > targetX) {
        mPos.x -= 0x1000;
        s32 targetXAfterLeft = gMoveTargetPos[0];
        if (mPos.x <= targetXAfterLeft) {
            mPos.x = targetXAfterLeft;
            return TRUE;
        }
    } else if (mPos.x < targetX) {
        mPos.x += 0x1000;
        s32 targetXAfterRight = gMoveTargetPos[0];
        if (mPos.x >= targetXAfterRight) {
            mPos.x = targetXAfterRight;
            return TRUE;
        }
    } else {
        return TRUE;
    }
    return FALSE;
}

void SlotPlayer::StartBigWalkAnimation(s32 animationSpeed) {
    StartAnm(PLAYER_ANIMATION_BIG_WALK, IsSwimPaddleOrBigWaitAnimation(this), 1, animationSpeed, 0);
}

void SlotPlayer::StartBigWalkOrBigWaitAnimation(s32 blendFlag, s32 animationSpeed) {
    if ((IsRightKeyDown() != 0 && (mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) == 0) ||
        (IsLeftKeyDown() != 0 && (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) == 0)) {
        if (mAnimationIndex != PLAYER_ANIMATION_BIG_WALK) {
            StartBigWalkAnimation(animationSpeed);
        } else {
            SetAnimationSpeed(animationSpeed);
        }
    } else {
        StartAnm(PLAYER_ANIMATION_BIG_WAIT, blendFlag, 0, 0x1000, 0);
    }
}

void SlotPlayer::StartWalkRunOrWaitAnimation(s32 blendFlag, s32 animationSpeed) {
    if ((IsRightKeyDown() != 0 && (mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) == 0) ||
        (IsLeftKeyDown() != 0 && (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) == 0)) {
        if ((mActionFlags & PLAYER_FLAG_CARRYING) != 0) {
            mUnk_bae = 1;
            if (mAnimationIndex != PLAYER_ANIMATION_CARRY_WALK) {
                StartAnm(PLAYER_ANIMATION_CARRY_WALK, 0, 1, animationSpeed >> 1, 0);
            } else {
                SetAnimationSpeed(animationSpeed >> 1);
            }
        } else if ((mContactFlags & 0x800000) != 0) {
            if (mAnimationIndex != PLAYER_ANIMATION_ROPE_WALK) {
                StartAnm(PLAYER_ANIMATION_ROPE_WALK, 0, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        } else if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0) {
            if (mAnimationIndex != PLAYER_ANIMATION_RUN) {
                StartAnm(PLAYER_ANIMATION_RUN, blendFlag, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        } else if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
            if (mAnimationIndex != PLAYER_ANIMATION_SWIM_WALK) {
                StartAnm(PLAYER_ANIMATION_SWIM_WALK, 1, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        } else {
            if (mAnimationIndex != PLAYER_ANIMATION_RUN) {
                StartAnm(PLAYER_ANIMATION_RUN, blendFlag, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        }
    } else {
        if ((mActionFlags & PLAYER_FLAG_CARRYING) != 0) {
            if ((mMotionFlags & 0x100) != 0) {
                mUnk_bae = 1;
            }
            StartAnm(PLAYER_ANIMATION_CARRY_WAIT, 0, 0, 0x800, 0);
        } else if ((mContactFlags & 0x800000) != 0) {
            if (mCurrentFuncTimer < 100) {
                if (mAnimationIndex == PLAYER_ANIMATION_ROPE_WAIT) {
                    blendFlag = 1;
                }
                if (mAnimationIndex == PLAYER_ANIMATION_ROPE_WAIT_TWO) {
                    return;
                }
                StartSoundStacked(gRopeWaitTwoSoundIds[mTableSetIndex], &mPos);
                StartAnm(PLAYER_ANIMATION_ROPE_WAIT_TWO, blendFlag, 0, 0x1000, 0);
            } else {
                if (mAnimationIndex == PLAYER_ANIMATION_ROPE_WAIT) {
                    return;
                }
                StartAnm(PLAYER_ANIMATION_ROPE_WAIT, blendFlag, 0, 0x1000, 0);
            }
        } else if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
            StartAnm(PLAYER_ANIMATION_SWIM_STANDING, 1, 0, 0x1000, 0);
        } else {
            StartAnm(PLAYER_ANIMATION_WAIT, blendFlag, 0, 0x1000, 0);
        }
    }
}

void SlotPlayer::RefreshMoveAnimation(s32 blendFlag, s32 chooseByKeysWhenStopped) {
    if (mAnimationIndex == PLAYER_ANIMATION_SQUAT_START) {
        if (IsAnimationAtEnd() == 0) {
            return;
        }
    }
    s32 giantAnimationSpeed;
    s32 scaledSpeed;
    s32 animationSpeed;
    s32 absoluteSpeed = mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed;
    if (mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
            if (absoluteSpeed < 0x400) {
                giantAnimationSpeed = 0x400;
            } else if (absoluteSpeed > 0x800) {
                giantAnimationSpeed = 0x800;
            } else {
                giantAnimationSpeed = absoluteSpeed;
            }
        } else if (absoluteSpeed < mPowerRecord->mNoRunSpeed) {
            giantAnimationSpeed = 0x1000;
        } else {
            scaledSpeed = MUL_FIXED12_ROUNDED(absoluteSpeed, 0x1400);
            if (scaledSpeed < 0x800) {
                scaledSpeed = 0x800;
            }
            scaledSpeed >>= 2;
            if (scaledSpeed < 0x1000) {
                giantAnimationSpeed = 0x1000;
            } else {
                giantAnimationSpeed = MUL_FIXED12_ROUNDED(scaledSpeed, 0x1800);
            }
        }
        if (absoluteSpeed == 0) {
            StartBigWalkOrBigWaitAnimation(blendFlag, giantAnimationSpeed);
        } else if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0 &&
                   (mDownBits & (SLOT_PLAYER_STATE_KEY_LEFT | SLOT_PLAYER_STATE_KEY_RIGHT)) == 0) {
            StartBigWalkOrBigWaitAnimation(blendFlag, giantAnimationSpeed);
            mStatusFlags |= PLAYER_FLAG_NO_ICE_EMITTERS;
        } else if (mAnimationIndex != PLAYER_ANIMATION_BIG_WALK) {
            StartBigWalkAnimation(giantAnimationSpeed);
        } else {
            SetAnimationSpeed(giantAnimationSpeed);
        }
        if (DoesAnimationReachListedFrame() != 0) {
            u32 contactFlags = mContactFlags;
            if ((contactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0 &&
                (contactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0) {
                StartSoundStacked(0x164, &mPos);
            } else {
                StartSoundStacked(0x15b, &mPos);
            }
        }
    } else {
        if (mSpeedTableIndex == 1) {
            animationSpeed = MUL_FIXED12_ROUNDED(absoluteSpeed, 0x800);
            animationSpeed = animationSpeed > 0x1000 ? 0x1000 : animationSpeed;
        } else if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
            if (mTargetSpeed != 0 && ((mMoveSpeed ^ mTargetSpeed) & 0x80000000) != 0) {
                animationSpeed = absoluteSpeed + 0x700;
                if (animationSpeed < 0x1000) {
                    animationSpeed = 0x1000;
                } else if (animationSpeed > 0x2000) {
                    animationSpeed = 0x2000;
                }
            } else {
                animationSpeed = 0x1000;
            }
        } else {
            if ((mSurfaceFlags & SLOT_PLAYER_SURFACE_SPEED_POSITIVE_MOVE) != 0 && mMoveSpeed > 0) {
                animationSpeed = MUL_FIXED12_ROUNDED(absoluteSpeed, 0x2800);
                if (animationSpeed < 0x2000) {
                    animationSpeed = 0x2000;
                } else if (animationSpeed > 0x5000) {
                    animationSpeed = 0x5000;
                }
            } else if ((mSurfaceFlags & SLOT_PLAYER_SURFACE_SPEED_NEGATIVE_MOVE) != 0 && mMoveSpeed < 0) {
                animationSpeed = MUL_FIXED12_ROUNDED(absoluteSpeed, 0x2800);
                if (animationSpeed < 0x2000) {
                    animationSpeed = 0x2000;
                } else if (animationSpeed > 0x5000) {
                    animationSpeed = 0x5000;
                }
            } else if (absoluteSpeed <= mPowerRecord->mNoRunSpeed) {
                animationSpeed = MUL_FIXED12_ROUNDED(absoluteSpeed, 0x2800);
                animationSpeed = animationSpeed < 0x2000 ? 0x2000 : animationSpeed;
            } else {
                animationSpeed = MUL_FIXED12_ROUNDED(absoluteSpeed, 0x1800);
                animationSpeed = animationSpeed < 0x800 ? 0x800 : animationSpeed;
            }
        }
        if (mMainTileContact.HasSlopeContactWithSlopeClass() != 0) {
            if (mMainTileContact.IsUphillToward(mFacing) != 0) {
                if (((mMoveSpeed ^ gSideSigns[mFacing]) & 0x80000000) == 0) {
                    animationSpeed <<= 1;
                    animationSpeed = animationSpeed > 0x4000 ? 0x4000 : animationSpeed;
                }
            }
        }
        if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0 && absoluteSpeed < mPowerRecord->mTargetSpeedNoRunKey) {
            animationSpeed <<= 3;
            animationSpeed = animationSpeed > 0x4000 ? 0x4000 : animationSpeed;
        }
        if (chooseByKeysWhenStopped != 0 && absoluteSpeed == 0) {
            StartWalkRunOrWaitAnimation(blendFlag, animationSpeed);
        } else if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0 &&
                   (mDownBits & (SLOT_PLAYER_STATE_KEY_LEFT | SLOT_PLAYER_STATE_KEY_RIGHT)) == 0) {
            StartWalkRunOrWaitAnimation(blendFlag, animationSpeed);
            mStatusFlags |= PLAYER_FLAG_NO_ICE_EMITTERS;
        } else if ((mActionFlags & PLAYER_FLAG_CARRYING) != 0) {
            mUnk_bae = 1;
            if (mAnimationIndex != PLAYER_ANIMATION_CARRY_WALK) {
                StartAnm(PLAYER_ANIMATION_CARRY_WALK, 0, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        } else if ((mContactFlags & 0x800000) != 0) {
            if (mAnimationIndex != PLAYER_ANIMATION_ROPE_WALK) {
                StartAnm(PLAYER_ANIMATION_ROPE_WALK, 0, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        } else if (mSpeedTableIndex == 1) {
            if (mAnimationIndex != PLAYER_ANIMATION_ZERO_G_WALK) {
                StartAnm(PLAYER_ANIMATION_ZERO_G_WALK, 0, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        } else if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
            if (mAnimationIndex != PLAYER_ANIMATION_SWIM_WALK) {
                StartAnm(PLAYER_ANIMATION_SWIM_WALK, 1, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        } else if (((mSurfaceFlags & SLOT_PLAYER_SURFACE_SPEED_POSITIVE_MOVE) != 0 && mMoveSpeed > 0) ||
                   ((mSurfaceFlags & SLOT_PLAYER_SURFACE_SPEED_NEGATIVE_MOVE) != 0 && mMoveSpeed < 0)) {
            if (mAnimationIndex != PLAYER_ANIMATION_RUN) {
                StartAnm(PLAYER_ANIMATION_RUN, blendFlag, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        } else if (absoluteSpeed <= mPowerRecord->mNoRunSpeed) {
            if (mAnimationIndex != PLAYER_ANIMATION_RUN) {
                StartAnm(PLAYER_ANIMATION_RUN, blendFlag, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        } else if (absoluteSpeed < mPowerRecord->mRunSpeed) {
            if (mAnimationIndex != PLAYER_ANIMATION_B_DASH) {
                StartAnm(PLAYER_ANIMATION_B_DASH, blendFlag, 0, animationSpeed, 0);
            } else {
                SetAnimationSpeed(animationSpeed);
            }
        } else if (mAnimationIndex != PLAYER_ANIMATION_B_DASH_TWO) {
            StartAnm(PLAYER_ANIMATION_B_DASH_TWO, blendFlag, 0, animationSpeed, 0);
        } else {
            SetAnimationSpeed(animationSpeed);
        }
        if (DoesAnimationReachListedFrame() != 0) {
            u8 soundVolume;
            if (absoluteSpeed <= mPowerRecord->mNoRunSpeed) {
                soundVolume = 0;
            } else {
                soundVolume = (MUL_FIXED12_ROUNDED(absoluteSpeed - mPowerRecord->mNoRunSpeed, 0x3000) >> 8) & 0xff;
                if (soundVolume > 0x7f) {
                    soundVolume = 0x7f;
                }
            }
            u32 soundContactFlags = mContactFlags;
            if ((soundContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0 &&
                (soundContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0) {
                StartSoundStacked(0x15c, &mPos);
            } else if ((mSurfaceFlags & 0x20) != 0) {
                StartSoundStackedWithVolume(0x157, &mPos, soundVolume);
            } else if ((mSurfaceFlags & 0x40) != 0 || (mPrevContactFlags & SLOT_PLAYER_CONTACT_BEST_SINK_DRIFT) != 0) {
                StartSoundStackedWithVolume(0x156, &mPos, soundVolume);
            } else {
                StartSoundStackedWithVolume(0x155, &mPos, soundVolume);
            }
            if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0 && ((mMoveSpeed ^ mTargetSpeed) & 0x80000000) != 0) {
                if (DoesAnimationReachListedFrame() != 0) {
                    StartSoundStacked(0x161, &mPos);
                }
            }
        }
    }
    if (absoluteSpeed > mPowerRecord->mNoRunSpeed) {
        mActionFlags |= PLAYER_FLAG_ABOVE_NO_RUN_SPEED;
    }
}

static inline BOOL IsRopeWalkAnimation(SlotPlayer *slotPlayer) {
    return slotPlayer->mAnimationIndex == PLAYER_ANIMATION_ROPE_WALK;
}

static inline BOOL func_ov010_02115c30_inline(SlotPlayer *slotPlayer) {
    return slotPlayer->mUnk_bb0 == 1;
}

void SlotPlayer::RefreshMoveAnimationResettingFrame(s32 blendFlag) {
    switch (mAnimationIndex) {
        case PLAYER_ANIMATION_WAIT:
        case PLAYER_ANIMATION_SQUAT_START:
        case PLAYER_ANIMATION_ROPE_WAIT:
        case PLAYER_ANIMATION_SWIM_STANDING:
        case PLAYER_ANIMATION_ROPE_WAIT_TWO:
        case PLAYER_ANIMATION_BIG_WAIT:
            break;
        case PLAYER_ANIMATION_WALK:
        case PLAYER_ANIMATION_RUN:
        case PLAYER_ANIMATION_CARRY_WALK:
        case PLAYER_ANIMATION_ROPE_WALK:
        case PLAYER_ANIMATION_SWIM_WALK:
            if ((mDownBits & (SLOT_PLAYER_STATE_KEY_LEFT | SLOT_PLAYER_STATE_KEY_RIGHT)) != 0) {
                break;
            }
        default:
            SetAnimationFrame(0);
            break;
    }
    RefreshMoveAnimation(blendFlag, 1);
}

void SlotPlayer::AdvanceRotationAndRefreshFacing() {
    mPos.x = mDrivenPosX;
    mRotation.mAngleY = mRotation.mAngleY + mDrivenAnglePerCall;
    if (mRotation.mAngleY > -0x5800 && mRotation.mAngleY < -0x2800) {
        mFacing = FACING_LEFT;
        return;
    }
    if (mRotation.mAngleY > 0x2800 && mRotation.mAngleY < 0x5800) {
        mFacing = FACING_RIGHT;
    }
}

BOOL SlotPlayer::AdvanceFacingWhenStopped(s32 useFixedTable) {
    if (mMoveSpeed == 0) {
        if ((mActionFlags & PLAYER_FLAG_DRIVEN_POS_X_AND_ANGLE) != 0) {
            AdvanceRotationAndRefreshFacing();
        } else {
            return ApproachFacingAngle(useFixedTable);
        }
    }
    return TRUE;
}

void SlotPlayer::EnterGroundStepBySpeed(s32 blendFlag) {
    if (mMoveSpeed != 0) {
        EnterGroundMovingStep();
    } else {
        EnterGroundStoppedStep();
    }
    RefreshMoveAnimationResettingFrame(blendFlag);
}

void SlotPlayer::EnterGroundStoppedStep() {
    mCurrentFuncStep = SLOT_PLAYER_GROUND_STEP_STOPPED;
    mCurrentFuncTimer = 150;
    mFlagClearTimer = SLOT_PLAYER_FLAG_CLEAR_FRAMES;
    if (mAnimationIndex == PLAYER_ANIMATION_ROPE_WAIT_TWO) {
        StopSoundById(gRopeWaitTwoSoundIds[mTableSetIndex]);
    }
}

void SlotPlayer::AdvanceGroundStopped() {
    if ((mActionFlags & PLAYER_FLAG_STOP_REQUESTED) != 0 && mMoveSpeed == 0) {
        mActionFlags |= PLAYER_FLAG_STOP_REACHED;
    }
    if (mMoveSpeed != 0) {
        RefreshMoveAnimation(1, 0);
        EnterGroundMovingStep();
        return;
    }
    if ((mActionFlags & PLAYER_FLAG_CARRYING) != 0) {
        if ((mMotionFlags & 0x100) != 0) {
            mUnk_bae = 1;
        }
        if (mAnimationIndex != PLAYER_ANIMATION_CARRY_WAIT) {
            StartAnm(PLAYER_ANIMATION_CARRY_WAIT, 0, 0, 0x800, 0);
        }
    } else {
        RefreshMoveAnimationResettingFrame(0);
    }
    AdvanceFacingWhenStopped(0);
    if (DecrementSignedHalfwordUnlessZero(&mCurrentFuncTimer) == 0) {
        mLineAttachTimer = SLOT_PLAYER_LINE_ATTACH_FRAMES;
    }
    if (DecrementSignedHalfwordUnlessZero(&mFlagClearTimer) == 0) {
        mStatusFlags &= ~PLAYER_FLAG_TINY_OUTSIDE_WATER;
    }
}

void SlotPlayer::EnterGroundMovingStep() {
    mCurrentFuncStep = SLOT_PLAYER_GROUND_STEP_MOVING;
}

BOOL SlotPlayer::AdvanceGroundMoving() {
    FlagTinyOutsideWater();
    ApproachFacingAngle(0);
    RefreshMoveAnimation(1, 0);
    CreateEmittersByContactAndSurface();
    switch (mPower) {
        case SLOT_PLAYER_STATE_POWER_GIANT:
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                if (DoesAnimationReachFrame(5) != 0 || DoesAnimationReachFrame(0x19) != 0) {
                    StartShakeOnSlotAndMatchingOther(0, mContainingRectId, mOwnerSlot);
                }
            }
            break;
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL: {
            s32 absoluteSpeed = mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed;
            if (absoluteSpeed >= 0x2c00) {
                UnlinkObjectIfLinked();
                SetCurrentFunc(HandlerForGroup5(HANDLER_ADVANCE_BLUE_SHELL_SLIDE3), 0);
                return TRUE;
            }
            break;
        }
    }
    if ((GetHorizontalDownBits() == 0 || (mContactFlags & SLOT_PLAYER_CONTACT_X_MOTION_BLOCKED) != 0) &&
        mMoveSpeed == 0) {
        EnterGroundStoppedStep();
        RefreshMoveAnimationResettingFrame(1);
    }
    return FALSE;
}

void SlotPlayer::AdvanceFacingThenGroundStep() {
    if (func_ov010_02115c30_inline(this) != 0) {
        return;
    }
    mRotation.mAngleY = ComputeFacingAngle(mFacing);
    EnterGroundStepBySpeed(0);
}

void SlotPlayer::AdvanceAnimationWithRopeWalkSound() {
    AdvanceAnimation();
    GetAnimationFrame();
    if (IsRopeWalkAnimation(this) != 0) {
        if (DoesAnimationReachFrame(0x11) != 0 || DoesAnimationReachFrame(0x2b) != 0) {
            StartSoundStacked(1, &mPos);
        }
    }
}

BOOL SlotPlayer::AdvanceGroundMove(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            if (funcArgument != 0) {
                EnterGroundStepBySpeed(*(s32 *) funcArgument);
            } else {
                EnterGroundStepBySpeed(0);
            }
            mStatusFlags |= PLAYER_FLAG_ALLOW_NET_OR_PEA_PLANT_GRAB;
            mStatusFlags |= PLAYER_FLAG_NO_SWIM_START;
            break;
        case -1:
            mStatusFlags &= ~PLAYER_FLAG_ALLOW_NET_OR_PEA_PLANT_GRAB;
            mStatusFlags &= ~PLAYER_FLAG_NO_SWIM_START;
            if (mAnimationIndex == PLAYER_ANIMATION_ROPE_WAIT_TWO) {
                StopSoundById(gRopeWaitTwoSoundIds[mTableSetIndex]);
            }
            break;
        default:
            if (TryStartCarryThrow() != 0) {
                return TRUE;
            }
            if (TryStartTransitionFromGround() != 0) {
                return TRUE;
            }
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_GROUND_STEP_STOPPED:
                    AdvanceGroundStopped();
                    break;
                case SLOT_PLAYER_GROUND_STEP_MOVING:
                    if (AdvanceGroundMoving() != 0) {
                        return TRUE;
                    }
                    break;
                case SLOT_PLAYER_GROUND_STEP_FACING:
                    AdvanceFacingThenGroundStep();
                    break;
            }
            AdvanceAnimationWithRopeWalkSound();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceSlopeRotation(s32 funcArgument) {
    PlaneVector rotatedOffset;
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep = mCurrentFuncStep + 1;
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mIsContactRefreshEnabled = 0;
            mUnk_b14 = mPos.x + mCenterOffset.x;
            mStartCenterY = mPos.y + mCenterOffset.y;
            mNegatedCenterOffsetX = -mCenterOffset.x;
            mNegatedCenterOffsetY = -mCenterOffset.y;
            mStartSlopeTiltAngle = mSlopeTiltAngle;
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mIsContactRefreshEnabled = 1;
            break;
        default: {
            mSpeedPerCall = 0;
            mMoveSpeed = 0;
            mVelocity.y = 0;
            rotatedOffset = ComputeRotatedPair(mNegatedCenterOffsetX, mNegatedCenterOffsetY,
                                               mSlopeTiltAngle - mStartSlopeTiltAngle);
            mPos.x = mUnk_b14 + rotatedOffset.mX;
            mPos.y = mStartCenterY + rotatedOffset.mY;
            if (mSlopeTiltAngle == 0) {
                SetCurrentFunc(HandlerForGroup5(HANDLER_ADVANCE_GROUND_MOVE11), 0);
                return TRUE;
            }
            break;
        }
    }
    return TRUE;
}

static inline BOOL IsGiantInJump(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

static inline BOOL IsTinyInJump(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_TINY;
}

void SlotPlayer::StartSoundAtAnimationFrameOne() {
    if (DoesAnimationReachFrame(1) != 0) {
        StartSoundStacked(0x11b, &mPos);
    }
}

void SlotPlayer::StartWallAnimationBySpeedSign() {
    s32 startFrameKind;
    s32 blendFlag;
    s32 animationSpeed;
    s32 moveSpeed = mMoveSpeed;
    startFrameKind = 1;
    blendFlag = 0;
    animationSpeed = gWallAnimationSpeeds[((moveSpeed < 0 ? -moveSpeed : moveSpeed) >> 8) & 0x1f];
    if (moveSpeed != 0) {
        switch (mPower) {
            case SLOT_PLAYER_STATE_POWER_GIANT: {
                s32 *nodeThreeTranslation = &mCharacterModel.mNodeMatrices[3].mRows[3].x;
                Vector emitterPos;
                emitterPos.x = mCharacterModel.mNodeMatrices[3].mRows[3].x;
                emitterPos.y = nodeThreeTranslation[1];
                emitterPos.z = nodeThreeTranslation[2];
                mWallFirstEmitterHandle =
                    KeepOrAddEmitterEntry(mWallFirstEmitterHandle, 0x94, emitterPos, NULL, NULL, NULL, NULL);
                emitterPos.x = mCharacterModel.mNodeMatrices[2].mRows[3].x;
                Vec3 *nodeTwoTranslation = &mCharacterModel.mNodeMatrices[2].mRows[3];
                emitterPos.y = nodeTwoTranslation->y;
                emitterPos.z = nodeTwoTranslation->z;
                mWallSecondEmitterHandle =
                    KeepOrAddEmitterEntry(mWallSecondEmitterHandle, 0x94, emitterPos, NULL, NULL, NULL, NULL);
                break;
            }
            case SLOT_PLAYER_STATE_POWER_TINY:
                break;
            default:
                mHangWallEmitterHandle =
                    KeepOrAddEmitterEntry(mHangWallEmitterHandle, 0x10d, mPos, NULL, NULL, NULL, NULL);
                break;
        }
    }
    if (moveSpeed > 0) {
        moveSpeed = 0;
        if (mAnimationIndex != PLAYER_ANIMATION_WALL_WALK_L) {
            startFrameKind = 0;
            blendFlag = 1;
        }
        StartAnm(PLAYER_ANIMATION_WALL_WALK_L, blendFlag, startFrameKind, animationSpeed, moveSpeed);
        StartSoundAtAnimationFrameOne();
    } else if (moveSpeed < 0) {
        moveSpeed = 0;
        if (mAnimationIndex != PLAYER_ANIMATION_WALL_WALK_R) {
            startFrameKind = 0;
            blendFlag = 1;
        }
        StartAnm(PLAYER_ANIMATION_WALL_WALK_R, blendFlag, startFrameKind, animationSpeed, moveSpeed);
        StartSoundAtAnimationFrameOne();
    } else {
        if (mAnimationIndex != PLAYER_ANIMATION_WALL_WAIT) {
            startFrameKind = 0;
            blendFlag = 1;
        }
        moveSpeed = 0;
        StartAnm(PLAYER_ANIMATION_WALL_WAIT, blendFlag, startFrameKind, 0x800, moveSpeed);
    }
}

BOOL SlotPlayer::AdvanceWallWalk(s32 handlerArgument) {
    switch (mCurrentFuncStep) {
        case 0: {
            mCurrentFuncStep++;
            UnlinkObjectIfLinked();
            SetAnimationFrame(0);
            mUnk_b50 = 0;
            StartWallAnimationBySpeedSign();
            mRotation.mAngleY = 0;
            AdvanceTargetSpeedScaledByInput();
            s32 currentSpeed;
            s32 targetSpeed = mTargetSpeed;
            currentSpeed = mMoveSpeed;
            if (((currentSpeed ^ targetSpeed) & 0x80000000) != 0) {
                if (currentSpeed < 0 && currentSpeed < -0x1400) {
                    mMoveSpeed = -0x1400;
                } else if (currentSpeed > 0 && currentSpeed > 0x1400) {
                    mMoveSpeed = 0x1400;
                }
            } else if (targetSpeed == 0) {
                mMoveSpeed = targetSpeed;
            } else if (targetSpeed < 0 && currentSpeed < targetSpeed) {
                mMoveSpeed = targetSpeed;
            } else if (targetSpeed > 0 && currentSpeed > targetSpeed) {
                mMoveSpeed = targetSpeed;
            }
            SetTargetSpeedFunc(AdvanceTargetSpeedScaledByInputFunc());
            break;
        }
        case -1:
            break;
        default:
            if ((mContactFlags & 0x1000000) == 0) {
                SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_GROUND_MOVE44), 0);
                return TRUE;
            }
            if (IsDownKeyDown() != 0) {
                StartSoundStacked(gWallWalkDownSoundIds[mTableSetIndex], &mPos);
                SetCurrentFunc(HandlerForGroup6(HANDLER_ADVANCE_HANG), 0);
                return TRUE;
            }
            if (IsJumpKeyPressed() != 0) {
                JumpStartParams funcArgument(0x3008, 1, 1, 0, 6);
                mFixedJumpFlag = 1;
                SetCurrentFunc(HandlerForGroup6(HANDLER_ADVANCE_FALL7), (s32) &funcArgument);
                return TRUE;
            }
            StartWallAnimationBySpeedSign();
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

void SlotPlayer::StartHangAnimationBySpeedSign() {
    s32 startFrameKind = 1;
    s32 blendFlag = 0;
    s32 animationSpeed;
    s32 moveSpeed = mMoveSpeed;
    animationSpeed = gHangAnimationSpeeds[((moveSpeed < 0 ? -moveSpeed : moveSpeed) >> 8) & 0x1f];
    if (IsGiantInJump(this) != 0) {
        animationSpeed >>= 1;
        if (animationSpeed < 0x1000) {
            animationSpeed = 0x1000;
        }
    }
    if (moveSpeed != 0) {
        switch (mPower) {
            case SLOT_PLAYER_STATE_POWER_GIANT: {
                Vector emitterPos;
                Vec3 *nodeOneTranslation = &mCharacterModel.mNodeMatrices[1].mRows[3];
                emitterPos.x = nodeOneTranslation->x;
                emitterPos.y = nodeOneTranslation->y;
                emitterPos.z = nodeOneTranslation->z;
                mHangFirstEmitterHandle =
                    KeepOrAddEmitterEntry(mHangFirstEmitterHandle, 0x93, emitterPos, NULL, NULL, NULL, NULL);
                Vec3 *nodeZeroTranslation = &mCharacterModel.mNodeMatrices[0].mRows[3];
                emitterPos.x = nodeZeroTranslation->x;
                emitterPos.y = nodeZeroTranslation->y;
                emitterPos.z = nodeZeroTranslation->z;
                mHangSecondEmitterHandle =
                    KeepOrAddEmitterEntry(mHangSecondEmitterHandle, 0x93, emitterPos, NULL, NULL, NULL, NULL);
                break;
            }
            case SLOT_PLAYER_STATE_POWER_TINY:
                break;
            default:
                mHangWallEmitterHandle =
                    KeepOrAddEmitterEntry(mHangWallEmitterHandle, 0x10d, mPos, NULL, NULL, NULL, NULL);
                break;
        }
    }
    if (moveSpeed < 0) {
        moveSpeed = 0;
        if (mAnimationIndex != PLAYER_ANIMATION_HANG_WALK_L) {
            startFrameKind = 0;
            blendFlag = 1;
        }
        StartAnm(PLAYER_ANIMATION_HANG_WALK_L, blendFlag, startFrameKind, animationSpeed, moveSpeed);
        if (DoesAnimationReachFrame(1) != 0) {
            StartSoundStacked(0x11b, &mPos);
        }
    } else if (moveSpeed > 0) {
        moveSpeed = 0;
        if (mAnimationIndex != PLAYER_ANIMATION_HANG_WALK_R) {
            startFrameKind = 0;
            blendFlag = 1;
        }
        StartAnm(PLAYER_ANIMATION_HANG_WALK_R, blendFlag, startFrameKind, animationSpeed, moveSpeed);
        if (DoesAnimationReachFrame(1) != 0) {
            StartSoundStacked(0x11b, &mPos);
        }
    } else {
        if (mAnimationIndex != PLAYER_ANIMATION_HANG_WAIT) {
            startFrameKind = 0;
            blendFlag = 1;
        }
        moveSpeed = 0;
        StartAnm(PLAYER_ANIMATION_HANG_WAIT, blendFlag, startFrameKind, 0x800, moveSpeed);
    }
}

static inline u32 GetXBlockedContactFlags(SlotPlayer *slotPlayer) {
    return slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_X_BLOCKED_MASK;
}

BOOL SlotPlayer::AdvanceHang(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            UnlinkObjectIfLinked();
            mUnk_b50 = 0;
            if (funcArgument != 0) {
                StartAnm(PLAYER_ANIMATION_JUMP_HANG, 0, 0, 0x1000, 0);
            } else {
                StartAnm(PLAYER_ANIMATION_HANG_START, 0, 0, 0x1000, 0);
            }
            mRotation.mAngleY = -0x8000;
            mStatusFlags |= PLAYER_FLAG_NO_WALL_CONTACT_HANDLER;
            SetTargetSpeedFunc(&SlotPlayer::AdvanceTargetSpeedScaledByInput);
            break;
        case -1:
            mStatusFlags &= ~PLAYER_FLAG_NO_WALL_CONTACT_HANDLER;
            break;
        default:
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0 && mPrevTopTileValue - 0x9406 <= 1) {
                mRotation.mAngleY = ComputeFacingAngle(mFacing);
                SetCurrentFunc(HandlerForGroup6(HANDLER_ADVANCE_FALL8), 0);
                return TRUE;
            }
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_HANG_STEP_START_ANIMATION: {
                    s32 isAnimationDone;
                    if (mAnimationIndex == PLAYER_ANIMATION_JUMP_HANG) {
                        if (IsAnimationAtEnd() != 0 || (u32) GetAnimationFrame() > 9) {
                            isAnimationDone = 1;
                        } else {
                            isAnimationDone = 0;
                        }
                        if (DoesAnimationReachFrame(3) != 0) {
                            CreateEmittersAtTwoJoints();
                        }
                    } else {
                        isAnimationDone = IsAnimationAtEnd();
                        if (isAnimationDone != 0) {
                            switch (mPower) {
                                case SLOT_PLAYER_STATE_POWER_GIANT: {
                                    Vector startEmitterPos;
                                    Vec3 *nodeOneTranslation = &mCharacterModel.mNodeMatrices[1].mRows[3];
                                    startEmitterPos.x = nodeOneTranslation->x;
                                    startEmitterPos.y = nodeOneTranslation->y;
                                    startEmitterPos.z = nodeOneTranslation->z;
                                    CreateEmitterAt(0x91, &startEmitterPos);
                                    Vec3 *nodeZeroTranslation = &mCharacterModel.mNodeMatrices[0].mRows[3];
                                    startEmitterPos.x = nodeZeroTranslation->x;
                                    startEmitterPos.y = nodeZeroTranslation->y;
                                    startEmitterPos.z = nodeZeroTranslation->z;
                                    CreateEmitterAt(0x91, &startEmitterPos);
                                    break;
                                }
                                case SLOT_PLAYER_STATE_POWER_TINY:
                                    break;
                                default:
                                    CreateEmitterAt(0x10c, &mPos);
                                    break;
                            }
                        }
                    }
                    if (isAnimationDone != 0) {
                        mCurrentFuncStep++;
                        StartAnm(PLAYER_ANIMATION_HANG_WAIT, 0, 0, 0x800, 0);
                    }
                    break;
                }
                case SLOT_PLAYER_HANG_STEP_UP_KEY_OR_WALL: {
                    s32 horizontalBits = GetHorizontalDownBits();
                    if (IsUpKeyDown() != 0 ||
                        (horizontalBits != 0 && (GetXBlockedContactFlags(this) &
                                                 gContactFlagByIndex[gFacingByHorizontalBits[horizontalBits]]) != 0)) {
                        mCurrentFuncStep++;
                        StartSoundStacked(gHangUpSoundIds[mTableSetIndex], &mPos);
                        StartAnm(PLAYER_ANIMATION_HANG_UP, 0, 0, IsGiantInJump(this) != 0 ? 0x1000 : 0x3000, 0);
                        switch (mPower) {
                            case SLOT_PLAYER_STATE_POWER_GIANT: {
                                Vector climbEmitterPos;
                                Vec3 *climbNodeOneTranslation = &mCharacterModel.mNodeMatrices[1].mRows[3];
                                climbEmitterPos.x = climbNodeOneTranslation->x;
                                climbEmitterPos.y = climbNodeOneTranslation->y;
                                climbEmitterPos.z = climbNodeOneTranslation->z;
                                CreateEmitterAt(0x91, &climbEmitterPos);
                                Vec3 *climbNodeZeroTranslation = &mCharacterModel.mNodeMatrices[0].mRows[3];
                                climbEmitterPos.x = climbNodeZeroTranslation->x;
                                climbEmitterPos.y = climbNodeZeroTranslation->y;
                                climbEmitterPos.z = climbNodeZeroTranslation->z;
                                CreateEmitterAt(0x91, &climbEmitterPos);
                                break;
                            }
                            case SLOT_PLAYER_STATE_POWER_TINY:
                                break;
                            default:
                                CreateEmitterAt(0x10c, &mPos);
                                break;
                        }
                    } else {
                        StartHangAnimationBySpeedSign();
                    }
                    break;
                }
                default:
                    if (IsAnimationAtEnd() != 0) {
                        StartAnm(PLAYER_ANIMATION_WALL_WAIT, 0, 0, 0x800, 0);
                        SetCurrentFunc(HandlerForGroup6(HANDLER_ADVANCE_WALL_WALK), 0);
                        return TRUE;
                    }
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::ApproachFacingAngle(s32 useFixedTable) {
    s32 anglePerCall;
    s32 targetAngle;
    s32 currentAngle;
    switch (mPower) {
        case SLOT_PLAYER_STATE_POWER_GIANT:
            anglePerCall = 0x1600;
            break;
        default:
            anglePerCall = 0x2000;
            break;
    }
    if (useFixedTable != 0) {
        targetAngle = gDefaultFacingAngles[mFacing];
    } else {
        targetAngle = ComputeFacingAngle(mFacing);
    }
    currentAngle = mRotation.mAngleY;
    if (currentAngle == targetAngle) {
        return TRUE;
    }
    if (currentAngle < targetAngle) {
        mRotation.mAngleY = currentAngle + anglePerCall;
        if (mRotation.mAngleY >= targetAngle) {
            mRotation.mAngleY = targetAngle;
            return TRUE;
        }
    } else if (currentAngle > targetAngle) {
        mRotation.mAngleY = currentAngle - anglePerCall;
        if (mRotation.mAngleY <= targetAngle) {
            mRotation.mAngleY = targetAngle;
            return TRUE;
        }
    }
    return FALSE;
}

void SlotPlayer::SetFacingAngleFromTable() {
    if ((mPreviousFacing ^ 1) == mFacing) {
        mRotation.mAngleY = gAngleYByFacing[mPreviousFacing];
    } else {
        mRotation.mAngleY = gAngleYByFacing[mFacing];
    }
}

BOOL SlotPlayer::AdvanceFacingReversal(s32 handlerArgument) {
    u32 contactFlags;
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            mFacingReversalSpeed = -mMoveSpeed;
            if (IsGiantInJump(this) == 0 && (mActionFlags & PLAYER_FLAG_CARRYING) == 0 &&
                ((contactFlags = mContactFlags) & 0x800020) == 0) {
                s32 speed = mMoveSpeed;
                s32 absoluteSpeed = speed < 0 ? -speed : speed;
                if ((contactFlags & SLOT_PLAYER_CONTACT_ICE) != 0) {
                    if ((speed <= -0x2800 && IsRightKeyDown() != 0 && mFacing == FACING_RIGHT) ||
                        (mMoveSpeed >= 0x2800 && IsLeftKeyDown() != 0 && mFacing == FACING_LEFT)) {
                        mUnk_7b1 = 1;
                        StartAnm(PLAYER_ANIMATION_TURN, 0, 0, 0x1000, 0);
                        mCurrentFuncStep++;
                    }
                } else if (absoluteSpeed >= 0x2800) {
                    mUnk_7b1 = 1;
                    StartAnm(PLAYER_ANIMATION_TURN, 0, 0, 0x1000, 0);
                    mCurrentFuncStep++;
                }
            }
            mUnk_ba5 = ((mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed) >> 11) & 15;
            mCurrentFuncTimer = 0;
            mPreviousFacing = mFacing;
            mFacing ^= 1;
            mTargetSpeed = 0;
            SetTargetSpeedFunc(0);
            break;
        case -1:
            mUnk_7b1 = 0;
            break;
        default: {
            s32 funcArgument;
            if ((mActionFlags & PLAYER_FLAG_CARRYING) != 0) {
                mUnk_bae = 1;
            }
            if (TryStartTransitionFromGround() != 0) {
                return TRUE;
            }
            s16 facingAngle = ComputeFacingAngle(mFacing);
            if (mCurrentFuncStep == SLOT_PLAYER_REVERSAL_STEP_FACING_ANGLE) {
                ApproachFacingAngle(0);
                if (mRotation.mAngleY == facingAngle) {
                    mRotation.mAngleY = facingAngle;
                    funcArgument = 1;
                    SetCurrentFunc(HandlerForGroup6(HANDLER_ADVANCE_GROUND_MOVE12), (s32) &funcArgument);
                    return TRUE;
                }
            } else {
                if (mCurrentFuncStep == SLOT_PLAYER_REVERSAL_STEP_STOPPED) {
                    if (mMoveSpeed == 0) {
                        mCurrentFuncTimer = 8;
                        mCurrentFuncStep++;
                    }
                    if (GetHorizontalDownBits() == 0) {
                        funcArgument = 0;
                        if (mMoveSpeed != 0) {
                            mFacing = mMoveSpeed < 0 ? 1 : 0;
                        }
                        mRotation.mAngleY = ComputeFacingAngle(mFacing);
                        SetCurrentFunc(HandlerForGroup6(HANDLER_ADVANCE_GROUND_MOVE13), (s32) &funcArgument);
                        return TRUE;
                    }
                } else if (mCurrentFuncStep == SLOT_PLAYER_REVERSAL_STEP_TIMER) {
                    if (DecrementSignedHalfwordUnlessZero(&mCurrentFuncTimer) == 0) {
                        mCurrentFuncStep++;
                        StartAnm(PLAYER_ANIMATION_TRNED, 0, 0, 0x4000, 0);
                        SetTargetSpeedFunc(AdvanceTargetSpeedFromInputFunc());
                    }
                } else if (IsAnimationAtEnd() != 0) {
                    SetFacingAngleFromTable();
                    funcArgument = 0;
                    SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_GROUND_MOVE56), (s32) &funcArgument);
                    return TRUE;
                }
                s32 currentSpeed = mMoveSpeed;
                if (currentSpeed != 0) {
                    if (mPower == SLOT_PLAYER_STATE_POWER_TINY &&
                        (mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
                        if (currentSpeed < 0) {
                            CreateTrackedEmittersRight();
                        } else if (currentSpeed > 0) {
                            CreateTrackedEmittersLeft();
                        }
                        StartSoundUnlessRunning(0x14c, &mPos);
                    } else {
                        if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0) {
                            CreateTripleEmittersBySpeedSign();
                        } else {
                            CreatePairEmittersBySpeedSign();
                        }
                        StartSoundUnlessRunning(0x14b, &mPos);
                    }
                }
            }
            AdvanceAnimation();
            break;
        }
    }
    return TRUE;
}

BOOL SlotPlayer::TryStartJumpOnGroundContact() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        if (TryStartSlip() != 0) {
            return TRUE;
        }
        if (IsJumpKeyPressed() != 0) {
            if ((mContactFlags & 0x1000000) != 0) {
                JumpStartParams jumpArgument(0x3008, 1, 1, 0, 6);
                mFixedJumpFlag = 1;
                StartJumpWithParams(this, &jumpArgument);
                mMotionFlags &= ~PLAYER_FLAG_FAST_RISE;
                mStatusFlags &= ~PLAYER_FLAG_ALWAYS_RISE_BANDS;
                return TRUE;
            }
            if ((mContactFlags & 0x100000) == 0) {
                if (TryStartSpinJumpWithSound() == 0) {
                    IncrementJumpStage();
                    mJumpChainTimer = SLOT_PLAYER_JUMP_CHAIN_FRAMES;
                    StartJumpWithParams(this, NULL);
                    mMotionFlags &= ~PLAYER_FLAG_FAST_RISE;
                    mStatusFlags &= ~PLAYER_FLAG_ALWAYS_RISE_BANDS;
                }
                return TRUE;
            }
        }
    }
    return FALSE;
}

void SlotPlayer::RefreshJumpChain(u8 refreshChain, s8 jumpKind) {
    if (IsGiantInJump(this) != 0) {
        mJumpStage = SLOT_PLAYER_JUMP_STAGE_FIRST;
        mJumpKind = SLOT_PLAYER_JUMP_KIND_DEFAULT;
        return;
    }
    s32 absoluteSpeed = mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed;
    if (refreshChain != 0) {
        if ((mSurfaceFlags & 1) != 0 || (mContactFlags & SLOT_PLAYER_CONTACT_SINK_DRIFT_MASK) != 0 ||
            mJumpChainTimer == 0 || (mActionFlags & PLAYER_FLAG_CARRYING) != 0 || absoluteSpeed < 0x3000) {
            mJumpStage = SLOT_PLAYER_JUMP_STAGE_FIRST;
        }
        if ((mSurfaceFlags & 1) != 0 || (mContactFlags & SLOT_PLAYER_CONTACT_SINK_DRIFT_MASK) != 0 ||
            mJumpChainTimer == 0 || (mActionFlags & PLAYER_FLAG_CARRYING) != 0) {
            mJumpKind = SLOT_PLAYER_JUMP_KIND_DEFAULT;
        }
    }
    if (jumpKind >= 0) {
        mJumpKind = jumpKind;
    }
}

void SlotPlayer::IncrementJumpStage() {
    mJumpStage = mJumpStage + 1;
    if (mJumpStage > SLOT_PLAYER_JUMP_STAGE_THIRD) {
        mJumpStage = SLOT_PLAYER_JUMP_STAGE_FIRST;
    }
}

s32 SlotPlayer::ComputeContactJumpSpeed() {
    return ScaleForTinyPower(0x3800);
}

s32 SlotPlayer::ComputeJumpSpeed() {
    s32 jumpSpeed;
    if ((mSurfaceFlags & 1) != 0) {
        s32 speedMagnitude = mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed;
        s32 speedRow = (speedMagnitude >> 11) & 15;
        if (IsGiantInJump(this) != 0) {
            jumpSpeed = gJumpSpeedAddBySpeedRow[speedRow] + 0x5000;
        } else {
            jumpSpeed = gJumpSpeedAddBySpeedRow[speedRow] + 0x3000;
        }
    } else if ((mContactFlags & SLOT_PLAYER_CONTACT_SINK_DRIFT_MASK) != 0) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_SINK_DRIFT) != 0) {
            jumpSpeed = mPowerRecord->mJumpSpeedFlagSet;
        } else {
            jumpSpeed = mPowerRecord->mJumpSpeedFlagClear;
        }
    } else {
        s32 magnitudeToCompare = mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed;
        if (magnitudeToCompare >= mPowerRecord->mRunSpeed) {
            jumpSpeed = mPowerRecord->mJumpSpeed + 0x480;
        } else {
            s32 magnitudeForRow = mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed;
            jumpSpeed = mPowerRecord->mJumpSpeed + gJumpSpeedAddBySpeedRow[(magnitudeForRow >> 11) & 15];
        }
    }
    if (IsTinyInJump(this) != 0) {
        jumpSpeed = MUL_FIXED12_ROUNDED(jumpSpeed, 0xd00);
    } else if (mSpeedTableIndex == 1) {
        jumpSpeed = MUL_FIXED12_ROUNDED(jumpSpeed, 0xd80);
    }
    return jumpSpeed;
}

void SlotPlayer::RefreshJumpVelocityY() {
    s32 jumpSpeed = ComputeJumpSpeed();
    if (IsGiantInJump(this) != 0) {
        mActionFlags |= PLAYER_FLAG_GIANT_IN_AIR;
    }
    if (mJumpStage == SLOT_PLAYER_JUMP_STAGE_THIRD) {
        jumpSpeed = MUL_FIXED12_ROUNDED(jumpSpeed, 0x10d0);
    }
    mVelocity.y = jumpSpeed;
}

void SlotPlayer::StartJumpAnimation(u8 withSound) {
    mCurrentFuncStep = SLOT_PLAYER_FALL_STEP_JUMP_ANIMATION;
    if (IsGiantInJump(this) != 0) {
        StartAnm(PLAYER_ANIMATION_BIG_JUMP_ST, 0, 0, 0x1000, 0);
    } else if ((mActionFlags & PLAYER_FLAG_CARRYING) == 0 && (mMotionFlags & PLAYER_FLAG_INVINCIBLE_JUMP) != 0) {
        StartAnm(PLAYER_ANIMATION_STAR_ROLL, 0, 0, 0x1000, 0);
    } else if (mSpeedTableIndex == 1) {
        StartAnm(PLAYER_ANIMATION_ZERO_G_JUMP, 0, 0, 0x1000, 0);
    } else {
        s32 animationId;
        s32 animationSpeed;
        switch (mJumpStage) {
            case SLOT_PLAYER_JUMP_STAGE_FIRST: {
                const u32 *animationRow = gJumpStartAnimationTable[mJumpKind];
                animationId = animationRow[0];
                animationSpeed = animationRow[1];
                break;
            }
            case SLOT_PLAYER_JUMP_STAGE_SECOND:
                animationId = 0x56;
                animationSpeed = 0x800;
                break;
            default:
                animationId = 0xb;
                animationSpeed = 0x800;
                break;
        }
        StartAnm(animationId, 0, 0, animationSpeed, 0);
    }
    if (withSound == 0) {
        return;
    }
    StartSoundByPower();
    switch (mJumpStage) {
        case SLOT_PLAYER_JUMP_STAGE_SECOND: {
            u32 soundIndex = (AdvanceRandomAndSetCaller() & 0x7fff) * 2 >> 15;
            StartSoundStacked(gJumpStage1SoundIds[mTableSetIndex][soundIndex], &mPos);
            break;
        }
        case SLOT_PLAYER_JUMP_STAGE_THIRD:
            StartSoundStacked(gJumpStage2SoundIds[mTableSetIndex], &mPos);
            break;
    }
}

static inline BOOL IsTinyInFall(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_TINY;
}

static inline BOOL IsGiantInFall(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

static inline BOOL IsReactiveObjectNotNull(ColliderObject *reactiveObject) {
    return reactiveObject != NULL;
}

void SlotPlayer::RefreshFacingAngleOrZero() {
    s32 jumpFlag;
    jumpFlag = mFixedJumpFlag;
    switch (jumpFlag) {
        case 1:
            mRotation.mAngleY = 0;
            break;

        default:
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            break;
    }
}

void SlotPlayer::AddSurfaceSpeedToMoveSpeed() {
    mMoveSpeed = mMoveSpeed + mSurfaceSpeed;
    s32 moveSpeed = mMoveSpeed;
    if (moveSpeed < 0 && (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) != 0) {
        mMoveSpeed = 0;
        return;
    }
    if (moveSpeed > 0 && (mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) != 0) {
        mMoveSpeed = 0;
    }
}

void StartJumpWithParams(SlotPlayer *player, JumpStartParams *params) {
    u8 withSound;
    u8 refreshChain;
    s8 jumpKind;
    player->FlagTinyOutsideWater();
    player->mRotation.mAngleX = 0;
    BOOL isInvincible = gInvincibleTimers[player->mOwnerSlot] != 0;
    if (isInvincible != 0) {
        player->mMotionFlags |= PLAYER_FLAG_INVINCIBLE_JUMP;
    } else {
        player->mMotionFlags &= ~PLAYER_FLAG_INVINCIBLE_JUMP;
    }
    if (params != NULL) {
        withSound = params->mWithSound;
        jumpKind = params->mJumpKind;
        refreshChain = params->mRefreshChain;
    } else {
        withSound = 1;
        jumpKind = 0;
        refreshChain = withSound;
    }
    player->RefreshJumpChain(refreshChain, jumpKind);
    if (params != NULL) {
        if (params->mForceSpeed != 0) {
            player->mVelocity.y = params->mJumpSpeed;
        } else if (params->mJumpSpeed != 0) {
            player->mVelocity.y = params->mJumpSpeed;
        } else {
            player->RefreshJumpVelocityY();
        }
    } else {
        player->RefreshJumpVelocityY();
    }
    player->StartJumpAnimation(withSound);
    player->mUnk_b72 = 0;
    player->mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
    player->RefreshFacingAngleOrZero();
    player->AddSurfaceSpeedToMoveSpeed();
    player->ClearRideIdAndFlag();
}

void SlotPlayer::ApproachFacingAngleUnlessJumpFlag() {
    if (mFixedJumpFlag == 1) {
        return;
    }
    ApproachFacingAngle(0);
}

void StartFallWithJumpParams(SlotPlayer *player, JumpStartParams *params) {
    u8 withSound;
    u8 refreshChain;
    s8 jumpKind;
    player->FlagTinyOutsideWater();
    player->mRotation.mAngleX = 0;
    player->mUnk_b50 = 1;
    BOOL isInvincible = gInvincibleTimers[player->mOwnerSlot] != 0;
    if (isInvincible != 0) {
        player->mMotionFlags |= PLAYER_FLAG_INVINCIBLE_JUMP;
    } else {
        player->mMotionFlags &= ~PLAYER_FLAG_INVINCIBLE_JUMP;
    }
    if (params != NULL) {
        withSound = params->mWithSound;
        jumpKind = params->mJumpKind;
        refreshChain = params->mRefreshChain;
    } else {
        withSound = 1;
        jumpKind = -1;
        refreshChain = withSound;
    }
    player->RefreshJumpChain(refreshChain, jumpKind);
    if (params != NULL) {
        if (params->mForceSpeed != 0) {
            player->mVelocity.y = params->mJumpSpeed;
        } else if (params->mJumpSpeed != 0) {
            player->mVelocity.y = params->mJumpSpeed;
        } else {
            player->RefreshJumpVelocityY();
        }
    } else {
        player->RefreshJumpVelocityY();
    }
    player->StartJumpAnimation(withSound);
    player->mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
    player->RefreshFacingAngleOrZero();
    player->AddSurfaceSpeedToMoveSpeed();
    player->ClearRideIdAndFlag();
}

void SlotPlayer::StartFallAnimation() {
    mUnk_b50 = 0;
    mJumpStage = SLOT_PLAYER_JUMP_STAGE_FIRST;
    mCurrentFuncStep = SLOT_PLAYER_FALL_STEP_FALL_ANIMATION;
    if (IsGiantInFall(this) != 0) {
        StartAnm(PLAYER_ANIMATION_BIG_JMP_TWO, 0, 0, 0x1000, 0);
    } else if (mSpeedTableIndex == 1 || IsTinyInFall(this) != 0) {
        StartAnm(PLAYER_ANIMATION_ZERO_G_JUMP_TWO, 1, 0, 0x1000, 0);
    } else {
        BOOL blendFlag;
        switch (mAnimationIndex) {
            case PLAYER_ANIMATION_FIRE_AT:
            case PLAYER_ANIMATION_HANG_WAIT:
            case PLAYER_ANIMATION_HANG_WALK_L:
            case PLAYER_ANIMATION_HANG_WALK_R:
                blendFlag = 1;
                break;
            default:
                blendFlag = 0;
                break;
        }
        StartAnm(PLAYER_ANIMATION_JUMP_TWO, blendFlag, 0, 0x1000, 0);
    }
    AddSurfaceSpeedToMoveSpeed();
}

void SlotPlayer::StartFacingReversalOrGroundMove(s32 blendFlag) {
    s32 moveSpeed = mMoveSpeed;
    if (moveSpeed != 0 && mTargetSpeed != 0 && ((moveSpeed ^ mTargetSpeed) & 0x80000000) != 0) {
        u8 speedFacing = (moveSpeed < 0) & 0xff;
        mRotation.mAngleY = ComputeFacingAngle(speedFacing);
        SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_FACING_REVERSAL), 0);
        return;
    }
    if (mFacing != FACING_RIGHT && mFacing == FACING_LEFT) {
        if (moveSpeed > 0) {
            mRotation.mAngleY = ComputeFacingAngle(0);
            SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_FACING_REVERSAL2), 0);
            return;
        }
    } else if (moveSpeed < 0) {
        mRotation.mAngleY = ComputeFacingAngle(1);
        SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_FACING_REVERSAL3), 0);
        return;
    }
    SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_GROUND_MOVE17), (s32) &blendFlag);
}

BOOL SlotPlayer::TryStartMonkeyOrGroundPound() {
    if (IsReactiveObjectNotNull(mLinkedObject) != 0) {
        return FALSE;
    }
    if (IsGiantInFall(this) == 0 && mVelocity.y >= 0 && (mContactFlags & 0x40000) != 0) {
        SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_MONKEY2), 0);
        return TRUE;
    }
    if ((mActionFlags & PLAYER_FLAG_THROWN_AWAY) == 0 && (mContactFlags & 0x8000001) == 0) {
        if (IsOnlyDownKeyPressed() != 0) {
            mDownPressInFallLatch = 1;
        }
        if (mDownKeyFrames >= 4 && mGateTimer == 0) {
            SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_GROUND_POUND5), 0);
            return TRUE;
        }
    }
    return FALSE;
}

void SlotPlayer::AdvanceToFallStep() {
    UpdateGravityInAir();
    if (mCurrentFuncStep != SLOT_PLAYER_FALL_STEP_JUMP_ANIMATION) {
        return;
    }
    s32 jumpStage = mJumpStage;
    if (jumpStage == SLOT_PLAYER_JUMP_STAGE_SECOND) {
        if (IsAnimationAtEnd() == 0 && (mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) == 0) {
            return;
        }
        StartAnm(PLAYER_ANIMATION_TWO_JMP_C_TWO, 0, 0, 0x800, 0);
        mCurrentFuncStep++;
        return;
    }
    if (mVelocity.y >= 0) {
        return;
    }
    if ((mMotionFlags & PLAYER_FLAG_INVINCIBLE_JUMP) == 0 && jumpStage == SLOT_PLAYER_JUMP_STAGE_FIRST) {
        if (IsGiantInFall(this) != 0) {
            StartAnm(PLAYER_ANIMATION_BIG_JMP_TWO, 0, 0, 0x1000, 0);
        } else if (mSpeedTableIndex == 1 || IsTinyInFall(this) != 0) {
            StartAnm(PLAYER_ANIMATION_ZERO_G_JUMP_TWO, 1, 0, 0x1000, 0);
        } else {
            s32 fallAnimationId;
            switch (jumpStage) {
                case SLOT_PLAYER_JUMP_STAGE_FIRST:
                    fallAnimationId = gJumpKindFallAnimationTable[mJumpKind];
                    break;
                case SLOT_PLAYER_JUMP_STAGE_SECOND:
                    fallAnimationId = 0x57;
                    break;
                default:
                    fallAnimationId = 9;
                    break;
            }
            StartAnm(fallAnimationId, 1, 0, 0x800, 0);
        }
    }
    mCurrentFuncStep++;
}

BOOL SlotPlayer::TryLandFromFall() {
    ApproachFacingAngleUnlessJumpFlag();
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        if ((mContactFlags & 0x1000000) != 0) {
            switch (mPower) {
                case SLOT_PLAYER_STATE_POWER_GIANT: {
                    Vector emitterPos;
                    Vec3 *firstJointPosition = &mCharacterModel.mNodeMatrices[3].mRows[3];
                    emitterPos.x = firstJointPosition->x;
                    emitterPos.y = firstJointPosition->y;
                    emitterPos.z = firstJointPosition->z;
                    CreateEmitterAt(0x92, &emitterPos);
                    Vec3 *secondJointPosition = &mCharacterModel.mNodeMatrices[2].mRows[3];
                    emitterPos.x = secondJointPosition->x;
                    emitterPos.y = secondJointPosition->y;
                    emitterPos.z = secondJointPosition->z;
                    CreateEmitterAt(0x92, &emitterPos);
                    break;
                }
                case SLOT_PLAYER_STATE_POWER_TINY:
                    break;
                default:
                    CreateEmitterAt(0x10c, &mPos);
                    break;
            }
            if (mFixedJumpFlag == 0) {
                StartSoundStacked(gJumpHangSoundIds[mTableSetIndex], &mPos);
                SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_HANG3), 1);
                return TRUE;
            }
            SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_WALL_WALK2), 0);
            return TRUE;
        }
        if (TryStartSquatSlipOrBlueShellSlide(0) != 0) {
            return TRUE;
        }
        switch (mPower) {
            case SLOT_PLAYER_STATE_POWER_TINY:
                if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0 &&
                    (mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
                    CreateEmitterPairWhenBelowSurface();
                }
                break;
            case SLOT_PLAYER_STATE_POWER_GIANT:
                if ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
                    CreateEmitterPairWhenSurfaceIsFar();
                }
                break;
            default:
                if ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
                    CreateEmitterPairWhenBelowSurface();
                }
                break;
        }
        mActionFlags &= ~PLAYER_FLAG_TRY_LINE_ATTACH;
        mRotation.mAngleX = 0;
        if (IsTinyInFall(this) == 0 && IsReactiveObjectNotNull(mLinkedObject) == 0 && mUnk_b50 != 0 &&
            (mContactFlags & 0x1000) != 0) {
            mIsLandingHold = 1;
            mMoveSpeed = 0;
            mCurrentFuncStep = SLOT_PLAYER_FALL_STEP_LANDED;
            StartAnm(PLAYER_ANIMATION_TWO_JUMPED, 0, 0, 0x2000, 0);
        } else {
            if (mJumpStage == SLOT_PLAYER_JUMP_STAGE_THIRD) {
                if (GetHorizontalDownBits() == 0) {
                    mMoveSpeed = 0;
                }
            }
            if (mMoveSpeed != 0) {
                if (IsGiantInFall(this) != 0) {
                    StartShakeOnSlotAndMatchingOther(1, mContainingRectId, mOwnerSlot);
                    CreateEmitterUnlessContactBits();
                }
                StartFacingReversalOrGroundMove(0);
                return TRUE;
            }
            if (IsGiantInFall(this) != 0) {
                StartAnm(PLAYER_ANIMATION_BIG_JUMP_ED, 0, 0, 0x1000, 0);
                AcceptVelocityYUnlessGuided(0);
                StartShakeOnSlotAndMatchingOther(1, mContainingRectId, mOwnerSlot);
                CreateEmitterUnlessContactBits();
            } else if ((mContactFlags & 0x800000) != 0) {
                StartAnm(PLAYER_ANIMATION_ROPE_JUMP_ED, 0, 0, 0x1000, 0);
            } else if (mSpeedTableIndex == 1) {
                StartAnm(PLAYER_ANIMATION_ZERO_G_JUMP_ED, 0, 0, 0x1000, 0);
            } else {
                s32 jumpStage = mJumpStage;
                s32 tableColumn;
                switch (jumpStage) {
                    case SLOT_PLAYER_JUMP_STAGE_FIRST:
                        tableColumn = mJumpKind;
                        break;
                    case SLOT_PLAYER_JUMP_STAGE_SECOND:
                        tableColumn = mUnk_ba2;
                        break;
                    default:
                        tableColumn = 0;
                        break;
                }
                StartAnm(gJumpStageEndAnimationTables[jumpStage][tableColumn], 0, 0, 0x1000, 0);
                if (mJumpStage == SLOT_PLAYER_JUMP_STAGE_THIRD) {
                    CreateEmitterUnlessSurfaceBit();
                }
            }
            mCurrentFuncStep = SLOT_PLAYER_FALL_STEP_LANDED;
        }
    } else {
        if (mGateTimer == 0) {
            mActionFlags |= PLAYER_FLAG_TRY_LINE_ATTACH;
        }
        if (mSpeedTableIndex == 1) {
            if (IsRunKeyDown() != 0) {
                SetAnimationSpeed(0x2000);
            } else {
                SetAnimationSpeed(0x1000);
            }
        }
    }
    AdvanceToFallStep();
    return FALSE;
}

BOOL SlotPlayer::AdvanceFallLandedStep() {
    BOOL isAnimationDone;
    ApproachFacingAngleUnlessJumpFlag();
    if (TryStartSquatSlipOrBlueShellSlide(0) != 0) {
        return TRUE;
    }
    if (mIsLandingHold != 0) {
        mMoveSpeed = 0;
        if (GetHorizontalDownBits() != 0) {
            isAnimationDone = (u32) GetAnimationFrame() >= 10;
        } else {
            isAnimationDone = IsAnimationAtEnd();
        }
    } else {
        if (mMoveSpeed != 0) {
            StartFacingReversalOrGroundMove(0);
            return TRUE;
        }
        isAnimationDone = IsAnimationAtEnd();
    }
    if (isAnimationDone == 0) {
        return FALSE;
    }
    StartFacingReversalOrGroundMove(0);
    return TRUE;
}

BOOL SlotPlayer::AdvanceFall(s32 jumpParams) {
    SlotPlayer *slotPlayer = this;
    switch (slotPlayer->mCurrentFuncStep) {
        case 0:
            slotPlayer->mStatusFlags |= PLAYER_FLAG_ALLOW_NET_OR_PEA_PLANT_GRAB;
            slotPlayer->mTargetVelocity.x = 0;
            slotPlayer->mIsLandingHold = 0;
            slotPlayer->mUnk_b54 = 0;
            if ((slotPlayer->mActionFlags & PLAYER_FLAG_CARRYING) != 0) {
                slotPlayer->mUnk_bae = 1;
            }
            if (jumpParams == 0) {
                slotPlayer->StartFallAnimation();
            } else {
                StartFallWithJumpParams(slotPlayer, (JumpStartParams *) jumpParams);
            }
            break;
        case -1:
            slotPlayer->mRotation.mAngleX = 0;
            slotPlayer->mFixedJumpFlag = 0;
            if (slotPlayer->mUnk_b50 != 0) {
                slotPlayer->mJumpChainTimer = SLOT_PLAYER_JUMP_CHAIN_FRAMES;
                slotPlayer->IncrementJumpStage();
            }
            slotPlayer->mMotionFlags &= ~(PLAYER_FLAG_WALL_JUMP_RISING | PLAYER_FLAG_FAST_RISE);
            slotPlayer->mActionFlags &= ~(PLAYER_FLAG_TRY_LINE_ATTACH | PLAYER_FLAG_GIANT_IN_AIR);
            slotPlayer->mStatusFlags &= ~(PLAYER_FLAG_ALLOW_NET_OR_PEA_PLANT_GRAB | PLAYER_FLAG_UNDERSIDE_CONTACTED |
                                          PLAYER_FLAG_ALWAYS_RISE_BANDS);
            break;
        default:
            if (IsGiantInFall(slotPlayer) != 0) {
                slotPlayer->mActionFlags |= PLAYER_FLAG_GIANT_IN_AIR;
            }
            if (slotPlayer->TryStartCarryThrow() != 0) {
                return TRUE;
            }
            if (slotPlayer->TryStartJumpOnGroundContact() != 0) {
                return TRUE;
            }
            if ((slotPlayer->mActionFlags & PLAYER_FLAG_CARRYING) != 0) {
                slotPlayer->mUnk_bae = 1;
            }
            if (slotPlayer->TryStartMonkeyOrGroundPound() != 0) {
                return TRUE;
            }
            switch (slotPlayer->mCurrentFuncStep) {
                case SLOT_PLAYER_FALL_STEP_JUMP_ANIMATION:
                case SLOT_PLAYER_FALL_STEP_FALL_ANIMATION:
                    if (slotPlayer->TryLandFromFall() != 0) {
                        return TRUE;
                    }
                    break;
                case SLOT_PLAYER_FALL_STEP_LANDED:
                    if (slotPlayer->AdvanceFallLandedStep() != 0) {
                        return TRUE;
                    }
                    break;
            }
            slotPlayer->AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceWallSlide(s32 funcArgument) {
    Vector offsetPosition;
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_WSLD, 0, 0, 0x1000, 0);
            mActionFlags |= PLAYER_FLAG_FACING_LOCKED;
            mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            mMotionFlags |= PLAYER_FLAG_WALL_SLIDE_OR_JUMP;
            mUnk_b50 = 20;
            mVerticalAcceleration = *mVerticalAccelerationTable;
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            break;
        case -1:
            mMotionFlags &= ~PLAYER_FLAG_WALL_SLIDE_OR_JUMP;
            mActionFlags &= ~PLAYER_FLAG_FACING_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            mVerticalAcceleration = *mVerticalAccelerationTable;
            break;
        default:
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                StartSwimOrGroundHandler();
                return TRUE;
            }
            if ((mFacing == FACING_RIGHT ? mWallJumpRightTimer : mWallJumpLeftTimer) == 0 ||
                (mContactFlags & SLOT_PLAYER_CONTACT_TOP) != 0) {
                SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_FALL10), 0);
                return TRUE;
            }
            if (IsJumpKeyPressed() != 0) {
                SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_WALL_JUMP), 0);
                return TRUE;
            }
            offsetPosition.x = mPos.x;
            offsetPosition.y = mPos.y + mCenterOffset.y;
            offsetPosition.z = mPos.z + 0x40000;
            CreateTrackedEmitterByFacing(&offsetPosition, mFacing);
            StartSoundUnlessRunning(0x14b, &mPos);
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceWallJump(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            mActionFlags |= PLAYER_FLAG_FACING_LOCKED;
            mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            mMotionFlags |= PLAYER_FLAG_WALL_SLIDE_OR_JUMP;
            FlagTinyOutsideWater();
            StartAnm(PLAYER_ANIMATION_WJMP, 0, 0x40000000, 0x1000, 0);
            mUnk_b50 = 3;
            mVerticalAcceleration = 0;
            mVelocity.y = 0;
            mFacing ^= 1;
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            mTargetSpeed = 0;
            mMoveSpeed = 0;
            {
                Vector offsetPosition(mPos.x - mSideBoundsThird * gSideSigns[mFacing], mPos.y, mPos.z + 0x40000);
                CreateTripleEmittersByFacing(&offsetPosition, mFacing);
            }
            mStompChainCount = 0;
            mMotionFlags &= ~PLAYER_FLAG_FAST_RISE;
            mStatusFlags &= ~PLAYER_FLAG_ALWAYS_RISE_BANDS;
            mActionFlags &= ~(PLAYER_FLAG_GIANT_IN_AIR | PLAYER_FLAG_THROWN_AWAY);
            break;
        case -1:
            mMotionFlags &= ~PLAYER_FLAG_WALL_SLIDE_OR_JUMP;
            mActionFlags &= ~PLAYER_FLAG_FACING_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            mVerticalAcceleration = *mVerticalAccelerationTable;
            break;
        default:
            mMoveSpeed = 0;
            mMoveSpeed = mPowerRecord->mWallJumpMoveSpeed * gSideSigns[mFacing];
            mTargetSpeed = mMoveSpeed;
            mMotionFlags &= ~PLAYER_FLAG_WALL_SLIDE_OR_JUMP;
            mMotionFlags |= PLAYER_FLAG_WALL_JUMP_RISING;
            JumpStartParams jumpParams(IsTinyInFall(this) != 0 ? 0x2d80 : 0x3800, 0, 1, 0, 0);
            SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_FALL25), (s32) &jumpParams);
            u32 soundIndex = (AdvanceRandomAndSetCaller() & 0x7fff) * 3 >> 15;
            StartSoundStacked(gWallJumpSoundIds[mTableSetIndex][soundIndex], &mPos);
            mWallJumpLeftTimer = 0;
            mWallJumpRightTimer = 0;
            mWallJumpRepeatTimer = SLOT_PLAYER_WALL_JUMP_REPEAT_FRAMES;
            return TRUE;
    }
    return TRUE;
}

void StartSpinJumpWithParams(SlotPlayer *player, SpinJumpStartParams *params) {
    player->mCurrentFuncStep = SLOT_PLAYER_SPIN_JUMP_STEP_SPIN;
    player->StartAnm(PLAYER_ANIMATION_SPIN_JUMP_ST, 0, 0, 0x800, 0);
    player->mJumpStage = SLOT_PLAYER_JUMP_STAGE_FIRST;
    if (params != NULL) {
        player->mVelocity.y = params->mJumpSpeed;
        if (params->mWithSound != 0) {
            player->StartSoundByPower();
        }
        player->mSpinAnglePerCall = params->mSpinAnglePerCall;
        player->mCurrentSpinAnglePerCall = params->mSpinAnglePerCall;
    } else {
        player->RefreshJumpVelocityY();
        player->StartSoundByPower();
        player->mSpinAnglePerCall = 0x1000;
        player->mCurrentSpinAnglePerCall = 0x1000;
    }
    player->mUnk_b52 = 5;
    player->mUnk_b54 = 1;
    gIsAlternateFollowActive[player->mOwnerSlot] = 1;
    player->mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
    player->FlagTinyOutsideWater();
}

static inline BOOL IsSameValue(s32 value, s32 expected) {
    return value == expected;
}

BOOL SlotPlayer::AdvanceSpinJump(s32 spinJumpParams) {
    SlotPlayer *slotPlayer = this;
    JumpStartParams funcArgument;
    SpinJumpStartParams unusedRecord;
    switch (slotPlayer->mCurrentFuncStep) {
        case 0:
            StartSpinJumpWithParams(slotPlayer, (SpinJumpStartParams *) spinJumpParams);
            slotPlayer->CreateSpinJumpEmitterPair();
            gZoomFactorCounts[slotPlayer->mOwnerSlot][2]++;
            slotPlayer->mMotionFlags |= PLAYER_FLAG_SPIN_JUMP;
            slotPlayer->mStatusFlags |= PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP;
            break;
        case -1:
            slotPlayer->SetAfterMoveFunc(0);
            slotPlayer->mMotionFlags &= ~PLAYER_FLAG_SPIN_JUMP;
            slotPlayer->mActionFlags &= ~PLAYER_FLAG_SPIN_JUMP_DIVING;
            slotPlayer->mStatusFlags &=
                ~(PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP | PLAYER_FLAG_NO_SWIM_START | PLAYER_FLAG_IGNORE_JUMP_KEY);
            if (gZoomFactorCounts[slotPlayer->mOwnerSlot][2] != 0) {
                gZoomFactorCounts[slotPlayer->mOwnerSlot][2]--;
            }
            gIsAlternateFollowActive[slotPlayer->mOwnerSlot] = 0;
            slotPlayer->RefreshCollidersByAnimation(0);
            break;
        default:
            slotPlayer->SetAfterMoveFunc(0);
            switch (slotPlayer->mCurrentFuncStep) {
                case SLOT_PLAYER_SPIN_JUMP_STEP_SPIN:
                    slotPlayer->mStatusFlags &= ~PLAYER_FLAG_NO_SWIM_START;
                    if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        if (slotPlayer->TryStartSquatSlipOrBlueShellSlide(0) != 0) {
                            return TRUE;
                        }
                        slotPlayer->mCurrentFuncStep = SLOT_PLAYER_SPIN_JUMP_STEP_END;
                        slotPlayer->mRotation.mAngleY = slotPlayer->ComputeFacingAngle(slotPlayer->mFacing);
                        slotPlayer->StartAnm(PLAYER_ANIMATION_SPIN_JUMP_END, 0, 0, 0x800, 0);
                        slotPlayer->mActionFlags &= ~PLAYER_FLAG_SPIN_JUMP_DIVING;
                        gIsAlternateFollowActive[slotPlayer->mOwnerSlot] = 0;
                    } else if (slotPlayer->mInputLockTimer == 0 &&
                               slotPlayer->IsOnlyDownKeyDownViaDirectionBits() != 0 && slotPlayer->mVelocity.y < 0) {
                        slotPlayer->mCurrentFuncStep = SLOT_PLAYER_SPIN_JUMP_STEP_SPIN_TWO;
                        slotPlayer->StartAnm(PLAYER_ANIMATION_SPIN_JUMP_TWO, 0, 0, 0x800, 0);
                        slotPlayer->SetAfterMoveFunc(HandlerForGroup8(HANDLER_CREATE_TRACKED_EMITTERS_BY_POWER));
                        slotPlayer->CreateEmitterByPower();
                        slotPlayer->mActionFlags |= PLAYER_FLAG_SPIN_JUMP_DIVING;
                        slotPlayer->mMoveSpeed = 0;
                    } else {
                        slotPlayer->mUnk_b54 = 1;
                        if (slotPlayer->mCurrentSpinAnglePerCall < slotPlayer->mSpinAnglePerCall) {
                            slotPlayer->mCurrentSpinAnglePerCall += 0x400;
                            if (slotPlayer->mCurrentSpinAnglePerCall > slotPlayer->mSpinAnglePerCall) {
                                slotPlayer->mCurrentSpinAnglePerCall = slotPlayer->mSpinAnglePerCall;
                            }
                        } else if (slotPlayer->mCurrentSpinAnglePerCall > slotPlayer->mSpinAnglePerCall) {
                            slotPlayer->mCurrentSpinAnglePerCall -= 0x400;
                            if (slotPlayer->mCurrentSpinAnglePerCall < slotPlayer->mSpinAnglePerCall) {
                                slotPlayer->mCurrentSpinAnglePerCall = slotPlayer->mSpinAnglePerCall;
                            }
                        }
                        slotPlayer->mRotation.mAngleY += slotPlayer->mCurrentSpinAnglePerCall;
                        if (!IsSameValue(slotPlayer->mAnimationIndex, 0x2f)) {
                            slotPlayer->StartAnm(PLAYER_ANIMATION_SPIN_JUMP, 0, 0, 0x800, 0);
                        }
                        slotPlayer->mActionFlags &= ~PLAYER_FLAG_SPIN_JUMP_DIVING;
                    }
                    break;
                case SLOT_PLAYER_SPIN_JUMP_STEP_SPIN_TWO: {
                    u32 isWaterContact = IsSameValue(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)
                                             ? (slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE)
                                             : (slotPlayer->mSurfaceFlags & SLOT_PLAYER_SURFACE_HEIGHT_UNDER);
                    if (isWaterContact != 0) {
                        slotPlayer->mStatusFlags &= ~PLAYER_FLAG_NO_SWIM_START;
                    } else {
                        slotPlayer->mStatusFlags |= PLAYER_FLAG_NO_SWIM_START;
                    }
                    if ((slotPlayer->mSurfaceFlags & 0x100) != 0) {
                        slotPlayer->mVelocity.y = 0;
                        slotPlayer->mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
                        break;
                    }
                    u32 contactFlags = slotPlayer->mContactFlags;
                    if ((contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 &&
                        (slotPlayer->mPrevSurfaceFlags & 0x100) == 0) {
                        if (slotPlayer->TryStartSquatSlipOrBlueShellSlide(0) != 0) {
                            return TRUE;
                        }
                        slotPlayer->mCurrentFuncStep = SLOT_PLAYER_SPIN_JUMP_STEP_END;
                        slotPlayer->mRotation.mAngleY = slotPlayer->ComputeFacingAngle(slotPlayer->mFacing);
                        slotPlayer->StartAnm(PLAYER_ANIMATION_SPIN_JUMP_END, 0, 0, 0x800, 0);
                        slotPlayer->mActionFlags &= ~PLAYER_FLAG_SPIN_JUMP_DIVING;
                        gIsAlternateFollowActive[slotPlayer->mOwnerSlot] = 0;
                    } else {
                        if ((contactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
                            s32 spinStep =
                                IsSameValue(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ? 0x400 : 0x1000;
                            if (slotPlayer->mCurrentSpinAnglePerCall < 0) {
                                slotPlayer->mCurrentSpinAnglePerCall += spinStep;
                                if (slotPlayer->mCurrentSpinAnglePerCall > 0) {
                                    slotPlayer->mCurrentSpinAnglePerCall = 0;
                                }
                            } else if (slotPlayer->mCurrentSpinAnglePerCall > 0) {
                                slotPlayer->mCurrentSpinAnglePerCall -= spinStep;
                                if (slotPlayer->mCurrentSpinAnglePerCall < 0) {
                                    slotPlayer->mCurrentSpinAnglePerCall = 0;
                                }
                            }
                        } else if (slotPlayer->mCurrentSpinAnglePerCall > 0x6000) {
                            slotPlayer->mCurrentSpinAnglePerCall -= 0x400;
                            if (slotPlayer->mCurrentSpinAnglePerCall < 0x6000) {
                                slotPlayer->mCurrentSpinAnglePerCall = 0x6000;
                            }
                        } else if (slotPlayer->mCurrentSpinAnglePerCall < 0x6000) {
                            slotPlayer->mCurrentSpinAnglePerCall += 0x400;
                            if (slotPlayer->mCurrentSpinAnglePerCall > 0x6000) {
                                slotPlayer->mCurrentSpinAnglePerCall = 0x6000;
                            }
                        }
                        slotPlayer->mRotation.mAngleY += slotPlayer->mCurrentSpinAnglePerCall;
                        if (!IsSameValue(slotPlayer->mAnimationIndex, 0x50)) {
                            slotPlayer->StartAnm(PLAYER_ANIMATION_SPIN_JUMP_TWO, 0, 0, 0x800, 0);
                        }
                        slotPlayer->SetAfterMoveFunc(HandlerForGroup8(HANDLER_CREATE_TRACKED_EMITTERS_BY_POWER2));
                        slotPlayer->StartSoundUnlessRunning(0x158, &slotPlayer->mPos);
                        slotPlayer->mActionFlags |= PLAYER_FLAG_SPIN_JUMP_DIVING;
                    }
                    break;
                }
                default:
                    if (slotPlayer->IsJumpKeyPressed() != 0) {
                        if (slotPlayer->TryStartSpinJumpWithSound() == 0) {
                            funcArgument.mJumpSpeed = 0;
                            funcArgument.mWithSound = 1;
                            funcArgument.mRefreshChain = 1;
                            funcArgument.mForceSpeed = 0;
                            slotPlayer->SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_FALL26), (s32) &funcArgument);
                        }
                        return TRUE;
                    }
                    if (slotPlayer->IsAnimationAtEnd() != 0 || slotPlayer->mMoveSpeed != 0) {
                        slotPlayer->StartSwimOrGroundHandler();
                        return TRUE;
                    }
                    if (slotPlayer->mMoveSpeed == 0 &&
                        (slotPlayer->mActionFlags & PLAYER_FLAG_DRIVEN_POS_X_AND_ANGLE) != 0) {
                        slotPlayer->AdvanceRotationAndRefreshFacing();
                    }
                    break;
            }
            slotPlayer->AdvanceAnimation();
            break;
    }
    return TRUE;
}

static inline BOOL IsGiantAtFlipStart(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

void SlotPlayer::StartGroundPoundFlip() {
    mCurrentFuncStep = mCurrentFuncStep + 1;
    if (IsGiantAtFlipStart(this) != 0) {
        StartAnm(PLAYER_ANIMATION_BIG_HIP_ST, 0, 0, 0x1000, 0);
    } else {
        StartAnm(PLAYER_ANIMATION_HIPSR, 0, 0, 0x1000, 0);
        StartSoundStacked(0x169, &mPos);
    }
    mVelocity.y = 0x1000;
}

BOOL SlotPlayer::StartGroundPoundHalt() {
    mCurrentFuncStep = SLOT_PLAYER_GROUND_POUND_STEP_HALT;
    switch (mPower) {
        case SLOT_PLAYER_STATE_POWER_GIANT:
            StartAnm(PLAYER_ANIMATION_BIG_HIP_AT, 0, 0, 0x1000, 0);
            mCurrentFuncTimer = 0;
            break;
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
            StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
            mMotionFlags |= PLAYER_FLAG_IN_BLUE_SHELL;
            mUnk_b50 = 0;
            break;
        default:
            StartAnm(PLAYER_ANIMATION_HIPAT, 0, 0, 0x1000, 0);
            mCurrentFuncTimer = 5;
            break;
    }
    mVelocity.y = 0;
    return FALSE;
}

void SlotPlayer::StartGroundPoundDive() {
    mCurrentFuncStep = SLOT_PLAYER_GROUND_POUND_STEP_DIVE;
    mVerticalAcceleration = *mVerticalAccelerationTable;
    mVerticalTarget = mVerticalTargetTable[3];
    mVelocity.y = mVerticalTarget;
    mMotionFlags |= PLAYER_FLAG_GROUND_POUND_DIVE;
}

void SlotPlayer::RefreshGroundPoundStopAnimation() {
    switch (mPower) {
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
            if (mAnimationIndex != PLAYER_ANIMATION_SHELL_IN) {
                StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
                mMotionFlags |= PLAYER_FLAG_IN_BLUE_SHELL;
            }
            break;
        case SLOT_PLAYER_STATE_POWER_GIANT:
            if (mAnimationIndex != PLAYER_ANIMATION_BIG_HIP_ED) {
                StartAnm(PLAYER_ANIMATION_BIG_HIP_ED, 0, 0, 0x1000, 0);
            }
            break;
        default:
            if (mAnimationIndex != PLAYER_ANIMATION_HIPED) {
                StartAnm(PLAYER_ANIMATION_HIPED, 0, 0, 0x1000, 0);
            }
            break;
    }
}

BOOL SlotPlayer::StopGroundPoundDive() {
    switch (mPower) {
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
            mCurrentFuncStep = SLOT_PLAYER_GROUND_POUND_STEP_STOP;
            StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
            mMotionFlags |= PLAYER_FLAG_IN_BLUE_SHELL;
            break;
        case SLOT_PLAYER_STATE_POWER_GIANT:
            mCurrentFuncStep = SLOT_PLAYER_GROUND_POUND_STEP_GIANT_STOP;
            StartAnm(PLAYER_ANIMATION_BIG_HIP_ED, 0, 0, 0x1000, 0);
            break;
        default:
            mCurrentFuncStep = SLOT_PLAYER_GROUND_POUND_STEP_STOP;
            StartAnm(PLAYER_ANIMATION_HIPED, 0, 0, 0x1000, 0);
            break;
    }
    mMotionFlags &= ~PLAYER_FLAG_GROUND_POUND_DIVE;
    mVerticalTarget = -0x4000;
    mVelocity.y = mVerticalTarget;
    return FALSE;
}

void SlotPlayer::RefreshGroundPoundFallFlag() {
    s8 power = mPower;
    if (power == 0 || power == SLOT_PLAYER_STATE_POWER_TINY) {
        mStatusFlags &= ~PLAYER_FLAG_GROUND_POUND_FALL;
    } else if (mVelocity.y < 0) {
        mStatusFlags |= PLAYER_FLAG_GROUND_POUND_FALL;
    }
}

static inline BOOL IsPowerEqualForGroundPound(SlotPlayer *slotPlayer, s32 power) {
    return slotPlayer->mPower == power;
}

BOOL SlotPlayer::AdvanceGroundPound(s32 startsAtHalt) {
    switch (mCurrentFuncStep) {
        case 0:
            mDownKeyFrames = 0;
            mDownPressInFallLatch = 0;
            mJumpStage = SLOT_PLAYER_JUMP_STAGE_FIRST;
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVerticalAcceleration = 0;
            mGroundPoundImpactCount = 0;
            if (startsAtHalt != 0) {
                StartGroundPoundHalt();
            } else {
                StartGroundPoundFlip();
            }
            SetTargetSpeedFunc(&SlotPlayer::ClearTargetSpeed);
            mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            mStatusFlags |= (PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP | PLAYER_FLAG_NO_SWIM_START);
            mStatusFlags &= ~(PLAYER_FLAG_ALLOW_NET_OR_PEA_PLANT_GRAB | PLAYER_FLAG_TINY_OUTSIDE_WATER);
            break;
        case -1:
            mVerticalTarget = -0x4000;
            mMotionFlags &= ~(PLAYER_FLAG_GROUND_POUND_DIVE | PLAYER_FLAG_IN_BLUE_SHELL);
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            mStatusFlags &=
                ~(PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP | PLAYER_FLAG_NO_SWIM_START | PLAYER_FLAG_GROUND_POUND_FALL);
            break;
        default:
            DecrementSignedHalfwordUnlessZero(&mCurrentFuncTimer);
            if ((mSurfaceFlags & SLOT_PLAYER_SURFACE_HEIGHT_UNDER) != 0) {
                mStatusFlags &= ~PLAYER_FLAG_NO_SWIM_START;
            }
            if (mCurrentFuncStep >= SLOT_PLAYER_GROUND_POUND_STEP_STOP &&
                (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                if (TryStartJump() != 0) {
                    return TRUE;
                }
            }
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_GROUND_POUND_STEP_FLIP:
                    if (IsAnimationAtEnd() != 0) {
                        StartGroundPoundHalt();
                    }
                    break;
                case SLOT_PLAYER_GROUND_POUND_STEP_HALT:
                    if (mCurrentFuncTimer == 0) {
                        StartGroundPoundDive();
                        RefreshGroundPoundFallFlag();
                    }
                    break;
                case SLOT_PLAYER_GROUND_POUND_STEP_DIVE:
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        if (IsDownKeyDown() == 0) {
                            if (!IsPowerEqualForGroundPound(this, SLOT_PLAYER_STATE_POWER_GIANT)) {
                                mStatusFlags &= ~PLAYER_FLAG_GROUND_POUND_FALL;
                            }
                        }
                        if ((mContactFlags & 0x1000000) != 0) {
                            CreateEmittersByGiantUnlessSurface();
                            SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_HANG4), 1);
                            return TRUE;
                        }
                        if (mGroundPoundImpactCount == 0 && mRideId == 0) {
                            CreateEmittersByGiantUnlessSurface();
                            switch (mPower) {
                                case SLOT_PLAYER_STATE_POWER_GIANT:
                                    StartShakeOnSlotAndMatchingOther(2, mContainingRectId, mOwnerSlot);
                                    CreateRandomViewTopObjectCreator();
                                    if (gIsGroundPoundSoundSuppressed == 0) {
                                        StartSoundStacked(0x14e, &mPos);
                                    }
                                    break;
                                case SLOT_PLAYER_STATE_POWER_TINY:
                                    if (gIsGroundPoundSoundSuppressed == 0) {
                                        StartSoundStacked(0x14f, &mPos);
                                    }
                                    break;
                                default:
                                    if (gIsGroundPoundSoundSuppressed == 0) {
                                        StartSoundStacked(0x14d, &mPos);
                                    }
                                    break;
                            }
                        }
                        if (mMainTileContact.IsOnSlideSlope() != 0) {
                            mMotionFlags &= ~PLAYER_FLAG_GROUND_POUND_DIVE;
                            if ((u32) mMainTileContact.GetSlopeClass() >= 2) {
                                mMoveSpeed = ComputeInputDirectionSpeed((u8) mMainTileContact.GetSlopeSide());
                            } else {
                                mMoveSpeed = ComputeInputDirectionSpeed((u8) mMainTileContact.GetSlopeSide()) >> 1;
                            }
                            if (IsPowerEqualForGroundPound(this, SLOT_PLAYER_STATE_POWER_BLUE_SHELL)) {
                                mMoveSpeed = mMoveSpeed < 0 ? -0x2c00 : 0x2c00;
                                SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_BLUE_SHELL_SLIDE5), 0);
                            } else {
                                SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_SLIP), 0);
                            }
                            return TRUE;
                        }
                        if (IsDownKeyDown() == 0 || (mContactFlags & 0x800000) != 0) {
                            if (StopGroundPoundDive() != 0) {
                                return TRUE;
                            }
                        } else if (mGroundPoundImpactCount > 0) {
                            if (StopGroundPoundDive() != 0) {
                                return TRUE;
                            }
                        } else {
                            mGroundPoundImpactCount++;
                            mVelocity.y = 0;
                            mVerticalAcceleration = 0;
                        }
                    } else {
                        if (IsDownKeyDown() != 0) {
                            RefreshGroundPoundFallFlag();
                        }
                        if (mCurrentFuncTimer == 0) {
                            mVerticalAcceleration = *mVerticalAccelerationTable;
                        }
                        mGroundPoundImpactCount = 0;
                        if (IsUpKeyDown() != 0) {
                            SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_FALL11), 0);
                            return TRUE;
                        }
                    }
                    break;
                case SLOT_PLAYER_GROUND_POUND_STEP_STOP:
                    if (IsDownKeyDownWrapper() == 0) {
                        if (IsPowerEqualForGroundPound(this, SLOT_PLAYER_STATE_POWER_BLUE_SHELL)) {
                            SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_BLUE_SHELL_SLIDE13), 0);
                            return TRUE;
                        }
                        if (IsAnimationAtEnd() != 0) {
                            StartAnm(PLAYER_ANIMATION_SLIPED, 0, 0, 0x1000, 0);
                            mCurrentFuncStep = SLOT_PLAYER_GROUND_POUND_STEP_END;
                            break;
                        }
                    } else if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0) {
                        StartGroundPoundDive();
                        mVelocity.y = 0;
                    }
                    RefreshGroundPoundStopAnimation();
                    {
                        u32 contactFlags = mContactFlags;
                        if ((contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                            if ((contactFlags & 0x800000) != 0) {
                                if (IsAnimationAtEnd() != 0) {
                                    StartAnm(PLAYER_ANIMATION_SLIPED, 0, 0, 0x1000, 0);
                                    mCurrentFuncStep = SLOT_PLAYER_GROUND_POUND_STEP_END;
                                    break;
                                }
                            } else if (mMainTileContact.IsOnSlideSlope() != 0) {
                                mMotionFlags &= ~PLAYER_FLAG_GROUND_POUND_DIVE;
                                mMoveSpeed = ComputeInputDirectionSpeed((u8) mMainTileContact.GetSlopeSide()) >> 1;
                                if (IsPowerEqualForGroundPound(this, SLOT_PLAYER_STATE_POWER_BLUE_SHELL)) {
                                    mMoveSpeed = mMoveSpeed < 0 ? -0x2c00 : 0x2c00;
                                    SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_BLUE_SHELL_SLIDE8), 0);
                                } else {
                                    SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_SLIP2), 0);
                                }
                                return TRUE;
                            }
                            AdvanceFacingWhenStopped(0);
                        }
                    }
                    break;
                case SLOT_PLAYER_GROUND_POUND_STEP_GIANT_STOP:
                    if ((u32) GetAnimationFrame() > 17) {
                        mCurrentFuncStep = SLOT_PLAYER_GROUND_POUND_STEP_END;
                    }
                    AdvanceFacingWhenStopped(0);
                    break;
                case 0:
                case SLOT_PLAYER_GROUND_POUND_STEP_END:
                default:
                    if (TryStartSquatSlipOrBlueShellSlide(1) != 0) {
                        return TRUE;
                    }
                    if (IsAnimationAtEnd() != 0) {
                        s32 funcArgument = 1;
                        SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_GROUND_MOVE18), (s32) &funcArgument);
                        return TRUE;
                    }
                    AdvanceFacingWhenStopped(0);
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

static inline BOOL IsObjectNotNullForSquat(ColliderObject *reactiveObject) {
    return reactiveObject != NULL;
}

static inline BOOL HasSlotPlayerGroupForSquat(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

static inline BOOL IsGiantForSquat(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

void SlotPlayer::ReadTileBitsAlongScaledSpan() {
    s32 powerScale = mPowerScale;
    s32 halfWidth = (s32) (((s64) powerScale * 0x4000 + 0x800) >> 12);
    s32 verticalOffset = (s32) (((s64) powerScale * 0x8000 + 0x800) >> 12);
    GetTileBitsAlongSpan(mPos.x - halfWidth, mPos.y + verticalOffset + 0x1000, halfWidth * 2, 0x48990000);
}

void SlotPlayer::StartSquatRise() {
    if (mAnimationIndex != PLAYER_ANIMATION_SQUAT_START) {
        StartAnm(PLAYER_ANIMATION_SQUAT_START, 0, 0, 0x1000, 0);
        SetAnimationFrame((u16) (mCharacterModel.GetAnimationFrameCount() - 1));
    }
    SetAnimationSpeed(-0x1000);
    s32 funcArgument = 1;
    SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_GROUND_MOVE16), (s32) &funcArgument);
}

BOOL SlotPlayer::StartSquatJumpOrSwim() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
        s32 funcArgument = 0;
        SetCurrentFunc(HandlerForGroup6(HANDLER_ADVANCE_SWIM3), (s32) &funcArgument);
        return TRUE;
    }
    mUnk_b76 = 0;
    RefreshJumpVelocityY();
    StartSoundByPower();
    mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
    mActionFlags |= PLAYER_FLAG_TRY_LINE_ATTACH;
    AddSurfaceSpeedToMoveSpeed();
    mRideId = 0;
    mStatusFlags &= ~PLAYER_FLAG_HORIZONTAL_INPUT_CLEARED;
    return FALSE;
}

BOOL SlotPlayer::TryStartSlipOnSlideSlope() {
    if (mMoveSpeed > 0 || (mSurfaceFlags & SLOT_PLAYER_SURFACE_LEFT_BOUND) == 0) {
        if (IsDownKeyDownWrapper() != 0 && (mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0 &&
            mMainTileContact.IsOnSlideSlope() != 0) {
            SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_SLIP12), 0);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::AdvanceSquat(s32 startVariant) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            if (startVariant == 1) {
                if (mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
                    StartAnm(PLAYER_ANIMATION_BIG_HIP_SQUAT, 0, 0, 0x1000, 0);
                } else {
                    StartAnm(PLAYER_ANIMATION_SQUAT_START, 0, 2, 0x1000, 4);
                }
            } else {
                StartAnm(PLAYER_ANIMATION_SQUAT_START, 0, 0, 0x1000, 0);
            }
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            StartSoundStacked(0x159, &mPos);
            mUnk_b76 = 0;
            mStatusFlags |= PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP;
            SetTargetSpeedFunc(UpdateTargetSpeedInAirFunc());
            break;
        case -1:
            if (mUnk_b52 != 0) {
                mUnk_b52 = 0;
            }
            mUnk_b76 = 0;
            mStatusFlags &= ~PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP;
            break;
        default:
            if (IsObjectNotNullForSquat(mLinkedObject) != 0) {
                BOOL shouldUnlink;
                if (HasSlotPlayerGroupForSquat(mLinkedObject) != 0) {
                    shouldUnlink = IsCarryKeyPressedSettingOneOrTwo();
                } else {
                    shouldUnlink = IsCarryKeyDownSettingTwo() == 0;
                }
                if (shouldUnlink != 0) {
                    UnlinkObjectIfLinked();
                }
            }
            switch (mPower) {
                case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                    SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_BLUE_SHELL_SLIDE9), 0);
                    return TRUE;
                case SLOT_PLAYER_STATE_POWER_TINY:
                    SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_GROUND_MOVE8), 0);
                    return TRUE;
            }
            if (TryStartSlip() != 0) {
                return TRUE;
            }
            if ((mContactFlags & SLOT_PLAYER_CONTACT_SINK_DRIFT_MASK) != 0) {
                StartSquatRise();
                return TRUE;
            }
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                mActionFlags &= ~PLAYER_FLAG_TRY_LINE_ATTACH;
                ReadTileBitsAlongScaledSpan();
                if ((mPrevContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0) {
                    if (IsGiantForSquat(this) != 0) {
                        StartShakeOnSlotAndMatchingOther(1, mContainingRectId, mOwnerSlot);
                    }
                    if ((mContactFlags & 0x1000000) != 0) {
                        SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_HANG2), 1);
                        return TRUE;
                    }
                }
                if ((mContactFlags & 0x1000000) != 0) {
                    SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_WALL_WALK5), 0);
                    return TRUE;
                }
                if ((mContactFlags & 0x800000) != 0) {
                    StartSquatRise();
                    return TRUE;
                }
                if (IsJumpKeyPressed() != 0) {
                    if (TryStartSpinJumpWithSound() != 0) {
                        return TRUE;
                    }
                    if (StartSquatJumpOrSwim() != 0) {
                        return TRUE;
                    }
                } else {
                    if (TryStartSlipOnSlideSlope() != 0) {
                        return TRUE;
                    }
                    if (mMoveSpeed != 0 && (mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0) {
                        if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) == 0) {
                            CreatePairEmittersBySpeedSign();
                        }
                        StartSoundUnlessRunning(0x14b, &mPos);
                    }
                    if ((mStatusFlags & PLAYER_FLAG_CARRIED_BY_JUGEM) != 0) {
                        if (IsDownKeyDownWrapper() == 0) {
                            StartSquatRise();
                            return TRUE;
                        }
                    } else if (AdvanceFacingWhenStopped(0) != 0) {
                        if (IsDownKeyDownWrapper() == 0) {
                            StartSquatRise();
                            return TRUE;
                        }
                    }
                }
                mStatusFlags &= ~PLAYER_FLAG_TINY_OUTSIDE_WATER;
            } else {
                mFlagClearTimer = 0;
                ApproachFacingAngle(0);
                if (mVelocity.y < 0) {
                    if (IsDownKeyDownWrapper() == 0) {
                        JumpStartParams funcArgument;
                        funcArgument.mJumpSpeed = mVelocity.y;
                        funcArgument.mWithSound = 0;
                        funcArgument.mRefreshChain = 1;
                        funcArgument.mForceSpeed = 0;
                        FlagTinyOutsideWater();
                        SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_FALL13), (s32) &funcArgument);
                        return TRUE;
                    }
                }
            }
            if (mCurrentFuncStep == SLOT_PLAYER_SQUAT_STEP_ANIMATION_END) {
                if (IsAnimationAtEnd() != 0) {
                    mCurrentFuncStep++;
                    StartAnm(PLAYER_ANIMATION_STOOP, 0, 0, 0x1000, 0);
                }
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

s32 SlotPlayer::ComputeBlueShellSlideTargetSpeed() {
    if (mMainTileContact.IsOnSlope() == 0) {
        return 0;
    }
    return gSideSigns[mMainTileContact.GetSlopeSide()] * 0x2c00;
}

void SlotPlayer::RefreshBlueShellSlideTargetSpeed() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        if (mMainTileContact.GetSlopeClass() != 0) {
            mCurrentFuncTimer = 8;
            mTargetSpeed = ComputeBlueShellSlideTargetSpeed();
        } else {
            mTargetSpeed = 0;
        }
    }
}

void SlotPlayer::FinishBlueShellSlide() {
    mRotation.mAngleY = ComputeFacingAngle(mFacing);
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE37), 0);
        return;
    }
    JumpStartParams funcArgument;
    funcArgument.mJumpSpeed = mVelocity.y;
    funcArgument.mWithSound = 0;
    funcArgument.mRefreshChain = 1;
    funcArgument.mForceSpeed = 0;
    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_FALL20), (s32) &funcArgument);
}

void SlotPlayer::LaunchJumpFromGround() {
    mUnk_b50 = 0;
    mJumpStage = SLOT_PLAYER_JUMP_STAGE_FIRST;
    StartSoundByPower();
    RefreshJumpVelocityY();
    mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
    mPrevContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
    mMoveSpeed += mSurfaceSpeed;
    mRideId = 0;
    mStatusFlags &= ~PLAYER_FLAG_HORIZONTAL_INPUT_CLEARED;
}

static inline s32 GetAbsoluteValueForBlueShellSlide(s32 value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}

BOOL SlotPlayer::AdvanceBlueShellSlide(s32 unusedArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_SHELL_IN, 0, 0, 0x1000, 0);
            if ((mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed) >= 0x2c00) {
                mTargetSpeed = mMoveSpeed < 0 ? -0x2c00 : 0x2c00;
            } else {
                RefreshBlueShellSlideTargetSpeed();
            }
            mDrawScaleFactor = 0xf00;
            mUnk_b50 = 8;
            mIsLandingHold = 0;
            mMotionFlags |= PLAYER_FLAG_IN_BLUE_SHELL;
            mStatusFlags |= PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP;
            SetTargetSpeedFunc(0);
            break;
        case -1:
            mMotionFlags &= ~PLAYER_FLAG_IN_BLUE_SHELL;
            mActionFlags &= ~PLAYER_FLAG_ZERO_VERTICAL_ACCELERATION;
            mStatusFlags &= ~PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP;
            mExtraFlags &= ~0x20;
            mBlueShellChainCount = 0;
            mDrawScaleFactor = 0x1000;
            break;
        default: {
            s32 absoluteMoveSpeed = mMoveSpeed;
            if (absoluteMoveSpeed < 0) {
                absoluteMoveSpeed = -absoluteMoveSpeed;
            }
            mDrawScaleFactor = 0xf00;
            if (absoluteMoveSpeed > 0x400) {
                mRotation.mAngleY += mMoveSpeed >> 1;
            }
            if (mMoveSpeed < 0) {
                mFacing = FACING_LEFT;
            } else if (mMoveSpeed > 0) {
                mFacing = FACING_RIGHT;
            }
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                if ((mContactFlags & 0x1000000) != 0) {
                    mRotation.mAngleY = ComputeFacingAngle(mFacing);
                    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_GROUND_MOVE49), 0);
                    return TRUE;
                }
                if (IsJumpKeyPressed() != 0) {
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                        s32 funcArgument = 0;
                        SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_SWIM14), (s32) &funcArgument);
                        return TRUE;
                    }
                    if (TryStartSpinJumpWithSound() != 0) {
                        return TRUE;
                    }
                    LaunchJumpFromGround();
                }
                AdvanceFacingWhenStopped(0);
                if (mMoveSpeed != 0) {
                    if (absoluteMoveSpeed > 0x400) {
                        u8 volume;
                        s32 noRunSpeed = mPowerRecord->mNoRunSpeed;
                        if (absoluteMoveSpeed <= noRunSpeed) {
                            volume = 0;
                        } else {
                            volume = (MUL_FIXED12_ROUNDED(absoluteMoveSpeed - noRunSpeed, 0x3000) >> 8) & 0xff;
                            if (volume > 0x7f) {
                                volume = 0x7f;
                            }
                        }
                        if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0) {
                            CreateTrackedEmitterPair();
                            StartSoundUnlessRunningWithVolume(0x162, &mPos, volume);
                        } else if ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
                            CreateTrackedEmittersBySpeedSign();
                            StartSoundUnlessRunning(0x14c, &mPos);
                        } else {
                            CreatePairEmittersBySpeedSign();
                            StartSoundUnlessRunningWithVolume(0x162, &mPos, volume);
                        }
                    }
                } else {
                    mBlueShellChainCount = 0;
                }
            } else if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_SWIM15), 0);
                return TRUE;
            }
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0 ||
                mMainTileContact.GetSlopeClass() == 0) {
                if (mEndCheckDelayTimer == 0) {
                    if (mMoveSpeed != 0) {
                        if (IsRunKeyDown() == 0 && IsDownKeyDown() == 0) {
                            FinishBlueShellSlide();
                            return TRUE;
                        }
                    } else if (IsDownKeyDown() == 0) {
                        FinishBlueShellSlide();
                        return TRUE;
                    }
                }
            }
            if ((mContactFlags & gContactFlagByIndex[mFacing]) != 0) {
                if (mTargetSpeed != 0 && GetAbsoluteValueForBlueShellSlide(mMoveSpeed) > 0x400) {
                    s32 reverseFactor = -1;
                    mMoveSpeed = mMoveSpeed * reverseFactor;
                    mTargetSpeed = mTargetSpeed * reverseFactor;
                    StartSoundStacked(0x16f, &mPos);
                } else {
                    mMoveSpeed = 0;
                }
            }
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                mTargetSpeed = 0;
                if ((mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed) > 0xd80) {
                    mMoveSpeed = mMoveSpeed > 0 ? 0xd80 : -0xd80;
                }
            } else if (mMoveSpeed <= 0 && (mSurfaceFlags & SLOT_PLAYER_SURFACE_LEFT_BOUND) != 0) {
                mTargetSpeed = 0;
                mMoveSpeed = 0;
                if (IsDownKeyDown() == 0) {
                    FinishBlueShellSlide();
                    return TRUE;
                }
            } else if (IsRunKeyDown() != 0) {
                if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                    if (mMainTileContact.IsOnSlope() != 0) {
                        if ((mMoveSpeed < 0 ? -mMoveSpeed : mMoveSpeed) < 0xdc0) {
                            RefreshBlueShellSlideTargetSpeed();
                        }
                    } else {
                        s32 targetSpeedMagnitude;
                        s32 moveSpeedMagnitude = mMoveSpeed;
                        targetSpeedMagnitude = mTargetSpeed;
                        if (moveSpeedMagnitude < 0) {
                            moveSpeedMagnitude = -moveSpeedMagnitude;
                        }
                        if (targetSpeedMagnitude < 0) {
                            targetSpeedMagnitude = -targetSpeedMagnitude;
                        }
                        if (moveSpeedMagnitude < targetSpeedMagnitude) {
                            RefreshBlueShellSlideTargetSpeed();
                        }
                    }
                }
            } else {
                RefreshBlueShellSlideTargetSpeed();
            }
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0) {
                if (DecrementSignedHalfwordUnlessZero(&mCurrentFuncTimer) != 0) {
                    mVerticalAcceleration = 0;
                    mActionFlags |= PLAYER_FLAG_ZERO_VERTICAL_ACCELERATION;
                } else {
                    mActionFlags &= ~PLAYER_FLAG_ZERO_VERTICAL_ACCELERATION;
                }
            }
            AdvanceAnimation();
        }
    }
    return TRUE;
}

static inline BOOL IsLinkSessionForKnockBackLight() {
    return gLinkSessionKind != 0;
}

static inline BOOL IsGiantForKnockBackLight(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

static inline BOOL IsWhiteAndRedForProjectile(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_PROJECTILE;
}

static inline BOOL IsProjectileCountAtLeastTwo(SlotPlayer *slotPlayer) {
    return gProjectileCounts[slotPlayer->mOwnerSlot] >= 2;
}

static inline u8 GetCourseTableBitForProjectile() {
    return gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP;
}

BOOL SlotPlayer::TryJumpFromGround() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 && IsJumpKeyPressed() != 0) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
            mVelocity.y = 0x1400;
        } else {
            StartSoundByPower();
            RefreshJumpVelocityY();
        }
        mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayer::AdvanceAddProjectile(s32 unusedArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_FIRE_AT, 0, 0, 0x1000, 0);
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            mProjectileFacing = mFacing;
            mStatusFlags |= PLAYER_FLAG_NO_SWIM_START;
            TryJumpFromGround();
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_TRY_LINE_ATTACH;
            mStatusFlags &= ~PLAYER_FLAG_NO_SWIM_START;
            break;
        default:
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                mActionFlags &= ~PLAYER_FLAG_TRY_LINE_ATTACH;
            } else {
                mActionFlags |= PLAYER_FLAG_TRY_LINE_ATTACH;
            }
            if (DoesAnimationReachFrame(4) != 0) {
                Vec3 *matrixRowPtr = &mCharacterModel.mNodeMatrices[1].mRows[3];
                Vector projectilePosition = *(Vector *) ((u8 *) matrixRowPtr - 4);
                projectilePosition.y -= 0x4000;
                if (GetCourseTableBitForProjectile() != 0) {
                    projectilePosition.x &= gWrapMask;
                }
                u8 direction;
                if ((mStatusFlags & PLAYER_FLAG_CARRIED_BY_JUGEM) != 0) {
                    direction = mFacing;
                } else {
                    direction = mProjectileFacing;
                }
                StartSoundStacked(0x168, &mPos);
                AddSlotProjectile(mOwnerSlot, &projectilePosition, direction);
            }
            if ((u32) GetAnimationFrame() >= 5) {
                if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                    if (TryStartJumpOrSwimStroke() != 0) {
                        return TRUE;
                    }
                    if (mMoveSpeed != 0) {
                        SetCurrentFunc(HandlerForGroup13(HANDLER_ADVANCE_GROUND_MOVE51), 0);
                        return TRUE;
                    }
                } else if ((u32) GetAnimationFrame() >= 10) {
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_FALL15), 0);
                    return TRUE;
                }
                if (IsWhiteAndRedForProjectile(this) != 0 && IsProjectileCountAtLeastTwo(this) == 0 &&
                    IsProjectileKeyPressed() != 0) {
                    SetAnimationFrame(0);
                }
            } else {
                TryJumpFromGround();
            }
            if (IsAnimationAtEnd() != 0) {
                if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                    if (mPrevFunc == AdvanceFall31Func()) {
                        s32 funcArgument = 1;
                        SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_GROUND_MOVE55), (s32) &funcArgument);
                    } else {
                        SetCurrentFunc(mPrevFunc, 0);
                    }
                    return TRUE;
                } else if (mVelocity.y <= 0) {
                    SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_FALL), 0);
                    return TRUE;
                }
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceKnockBack(s32 recordArgument) {
    KnockBackStartParams *record = (KnockBackStartParams *) recordArgument;
    SlotPlayer *slotPlayer = this;
    switch (slotPlayer->mCurrentFuncStep) {
        case 0:
            slotPlayer->mCurrentFuncStep++;
            slotPlayer->mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            if (record != NULL) {
                slotPlayer->mKnockBackVariant = record->mVariant;
                slotPlayer->mMoveSpeed = gSideSigns[slotPlayer->mFacing] *
                                         (record->mStartSpeed.mX * gKnockBackSpeedSigns[slotPlayer->mKnockBackVariant]);
                slotPlayer->mVelocity.y = record->mStartSpeed.mY;
            } else {
                slotPlayer->mKnockBackVariant = 0;
                slotPlayer->mMoveSpeed =
                    gSideSigns[slotPlayer->mFacing] * (gKnockBackSpeedSigns[slotPlayer->mKnockBackVariant] * 0x3000);
                slotPlayer->mVelocity.y = 0x4000;
            }
            slotPlayer->StartAnm(gKnockBackAnimationIds[slotPlayer->mKnockBackVariant], 0, 0, 0x800, 0);
            slotPlayer->mTargetSpeed = slotPlayer->mMoveSpeed;
            slotPlayer->mVerticalAcceleration = *slotPlayer->mVerticalAccelerationTable;
            slotPlayer->mMotionFlags |= PLAYER_FLAG_IN_KNOCK_BACK;
            slotPlayer->mKind = SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK;
            slotPlayer->mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            slotPlayer->mStatusFlags |= PLAYER_FLAG_NO_SWIM_START;
            break;
        case -1:
            slotPlayer->mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            slotPlayer->mMotionFlags &= ~PLAYER_FLAG_IN_KNOCK_BACK;
            slotPlayer->mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            slotPlayer->mStatusFlags &= ~PLAYER_FLAG_NO_SWIM_START;
            slotPlayer->mKind = SLOT_PLAYER_KIND_NONE;
            slotPlayer->mInvulnerableTimer = SLOT_PLAYER_KNOCK_INVULNERABLE_FRAMES;
            break;
        default:
            if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                slotPlayer->mTargetSpeed = 0;
            }
            switch (slotPlayer->mCurrentFuncStep) {
                case SLOT_PLAYER_KNOCK_STEP_FRAME_LIMIT:
                    slotPlayer->AdvanceAnimation();
                    if (slotPlayer->GetAnimationFrame() >=
                        gKnockBackAnimationFrameLimits[slotPlayer->mKnockBackVariant]) {
                        slotPlayer->mCurrentFuncStep++;
                    }
                    break;
                case SLOT_PLAYER_KNOCK_STEP_GROUND_SLOW:
                    if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        s32 absoluteSpeed = slotPlayer->mMoveSpeed;
                        if (absoluteSpeed < 0) {
                            absoluteSpeed = -absoluteSpeed;
                        }
                        if (absoluteSpeed < 0x800) {
                            slotPlayer->mCurrentFuncStep++;
                        }
                    }
                    break;
                default:
                    if (slotPlayer->IsAnimationAtEnd() != 0) {
                        s32 funcArgument = 1;
                        slotPlayer->SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_GROUND_MOVE61),
                                                   (s32) &funcArgument);
                        return TRUE;
                    }
                    slotPlayer->AdvanceAnimation();
                    break;
            }
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceSquatStoopThenRise(s32 unusedArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            StartAnm(PLAYER_ANIMATION_SQUAT_START, 0, 0, 0x1000, 0);
            SetAnimationSpeed(0x1000);
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mCurrentFuncTimer = 0x10;
            NopSlotPlayer();
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            break;
        default:
            ApproachFacingAngle(0);
            if (mCurrentFuncStep == SLOT_PLAYER_STOOP_STEP_ANIMATION_END) {
                if (IsAnimationAtEnd() != 0) {
                    mCurrentFuncStep++;
                    StartAnm(PLAYER_ANIMATION_STOOP, 0, 0, 0x1000, 0);
                }
            } else if (DecrementSignedHalfwordUnlessZero(&mCurrentFuncTimer) == 0) {
                StartAnm(PLAYER_ANIMATION_SQUAT_START, 0, 0, 0x1000, 0);
                SetAnimationFrame((u16) (mCharacterModel.GetAnimationFrameCount() - 1));
                SetAnimationSpeed(-0x1000);
                s32 funcArgument = 1;
                SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_GROUND_MOVE52), (s32) &funcArgument);
                return TRUE;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceKnockBackLight(s32 recordArgument) {
    PlaneVector *record = (PlaneVector *) recordArgument;
    s32 directedMoveSpeed;
    switch (mCurrentFuncStep) {
        case 0: {  // PORT: braces, a jump may not skip an initializer
            mCurrentFuncStep++;
            RemoveCoinsCreateSecondPickupCoin(0, 0);
            UnlinkObjectIfLinked();
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mStatusFlags |= PLAYER_FLAG_ALWAYS_FALL_BAND;
            mVerticalAcceleration = *mVerticalAccelerationTable;
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            BOOL isGroundedNotRising;
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 && mVelocity.y <= 0) {
                isGroundedNotRising = TRUE;
            } else {
                isGroundedNotRising = FALSE;
            }
            if (record != NULL) {
                mMoveSpeed = record->mX;
                mVelocity.y = record->mY;
            } else {
                mMoveSpeed = gSideSigns[mFacing] << 12;
                mVelocity.y = 0x2000;
            }
            mTargetSpeed = mMoveSpeed;
            s32 sideSign = gSideSigns[mFacing];
            directedMoveSpeed = sideSign * mMoveSpeed;
            sideSign = directedMoveSpeed;
            if (isGroundedNotRising != 0) {
                if (sideSign >= 0) {
                    mKnockBackVariant = 3;
                } else {
                    mKnockBackVariant = 2;
                }
                mCurrentFuncStep = SLOT_PLAYER_KNOCK_LIGHT_STEP_END;
            } else {
                if (sideSign >= 0) {
                    mKnockBackVariant = 1;
                } else {
                    mKnockBackVariant = 0;
                }
                mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
            }
            StartAnm(gKnockBackAnimationIds[mKnockBackVariant], 0, 0, 0x800, 0);
            if (IsGiantForKnockBackLight(this) == 0) {
                NopSlotPlayer();
            }
            break;
        }

        case -1:
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mStatusFlags &= ~PLAYER_FLAG_ALWAYS_FALL_BAND;
            mKind = SLOT_PLAYER_KIND_NONE;
            if (IsLinkSessionForKnockBackLight() != 0) {
                if (IsGiantForKnockBackLight(this) == 0) {
                    mInvulnerableTimer = SLOT_PLAYER_KNOCK_INVULNERABLE_FRAMES;
                }
            }
            break;

        default:
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                mTargetSpeed = 0;
            }
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_KNOCK_LIGHT_STEP_FRAME_LIMIT:
                    AdvanceAnimation();
                    if (GetAnimationFrame() >= gKnockBackAnimationFrameLimits[mKnockBackVariant]) {
                        mCurrentFuncStep++;
                    }
                    break;

                case SLOT_PLAYER_KNOCK_LIGHT_STEP_GROUND_SLOW:
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        s32 absoluteSpeed = mMoveSpeed;
                        if (absoluteSpeed < 0) {
                            absoluteSpeed = -absoluteSpeed;
                        }
                        if (absoluteSpeed < 0x800) {
                            mCurrentFuncStep++;
                        }
                    }
                    break;

                case SLOT_PLAYER_KNOCK_LIGHT_STEP_END:
                    if (IsAnimationAtEnd() != 0) {
                        s32 funcArgument = 1;
                        mMoveSpeed = 0;
                        SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_GROUND_MOVE54), (s32) (&funcArgument));
                        return TRUE;
                    }
                    AdvanceAnimation();
                    break;
            }

            break;
    }

    return TRUE;
}

static inline BOOL IsZeroForEShockDamage(s8 value) {
    return value == 0;
}

static inline BOOL IsFourForEShockDamage(s8 value) {
    return value == 4;
}

static inline BOOL IsLinkSessionForKnockBackHeavy() {
    return gLinkSessionKind != 0;
}

static inline BOOL IsGiantForKnockBackHeavy(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

BOOL SlotPlayer::AdvanceKnockBackHeavy(s32 recordArgument) {
    HeavyKnockBackParams *record = (HeavyKnockBackParams *) recordArgument;
    s32 moveSpeed;
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            UnlinkObjectIfLinked();
            mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags |= PLAYER_FLAG_HEAVY_KNOCK_BACK;
            mStatusFlags |= PLAYER_FLAG_ALWAYS_FALL_BAND;
            mVerticalAcceleration = *mVerticalAccelerationTable;
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            s32 losesUpToThreeCoins;
            if (record != NULL) {
                mMoveSpeed = record->mKnockBackVector->mX;
                mVelocity.y = record->mKnockBackVector->mY;
                losesUpToThreeCoins = record->mLosesUpToThreeCoins;
            } else {
                mMoveSpeed = gSideSigns[mFacing] << 12;
                mVelocity.y = 0x2000;
                losesUpToThreeCoins = 0;
            }
            RemoveCoinsCreateSecondPickupCoin(0, losesUpToThreeCoins);
            if (IsLinkSessionForKnockBackHeavy() != 0) {
                if (IsGiantForKnockBackHeavy(this) == 0) {
                    mSecondInvulnerableTimer = SLOT_PLAYER_KNOCK_HEAVY_SECOND_TIMER;
                }
            }
            mTargetSpeed = mMoveSpeed;
            if (gSideSigns[mFacing] * (moveSpeed = mMoveSpeed) >= 0) {
                mKnockBackVariant = 1;
            } else {
                mKnockBackVariant = 0;
            }
            StartAnm(gKnockBackAnimationIds[mKnockBackVariant], 0, 0, 0x800, 0);
            if (IsGiantForKnockBackHeavy(this) == 0) {
                NopSlotPlayer();
            }
            break;

        case -1:
            mKnockBackEndTimer = SLOT_PLAYER_KNOCK_END_TIMER_FRAMES;
            mCollider.mParams.mSecondCategoryMask &= ~2;
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_HEAVY_KNOCK_BACK;
            mStatusFlags &= ~PLAYER_FLAG_ALWAYS_FALL_BAND;
            mKind = SLOT_PLAYER_KIND_NONE;
            if (IsLinkSessionForKnockBackHeavy() != 0) {
                if (IsGiantForKnockBackHeavy(this) == 0) {
                    mInvulnerableTimer = SLOT_PLAYER_KNOCK_INVULNERABLE_FRAMES;
                }
            }
            break;

        default:
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                mTargetSpeed = 0;
            }
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_KNOCK_HEAVY_STEP_FRAME_LIMIT:
                    AdvanceAnimation();
                    if (GetAnimationFrame() >= gKnockBackAnimationFrameLimits[mKnockBackVariant]) {
                        mCurrentFuncStep++;
                    }
                    break;

                case SLOT_PLAYER_KNOCK_HEAVY_STEP_GROUND_SLOW:
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        s32 absoluteSpeed = mMoveSpeed;
                        if (absoluteSpeed < 0) {
                            absoluteSpeed = -absoluteSpeed;
                        }
                        if (absoluteSpeed < 0x800) {
                            mCurrentFuncStep++;
                        }
                    }
                    break;

                case SLOT_PLAYER_KNOCK_HEAVY_STEP_END:
                    if (IsAnimationAtEnd() != 0) {
                        s32 funcArgument = 1;
                        mMoveSpeed = 0;
                        SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE24), (s32) (&funcArgument));
                        return TRUE;
                    }
                    AdvanceAnimation();
                    break;
            }

            break;
    }

    return TRUE;
}

BOOL SlotPlayer::AdvanceGuidedThenSpinJump(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.y = 0;
            mVerticalAcceleration = 0;
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            mStatusFlags |= PLAYER_FLAG_NO_DAMAGE;
            mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_ANCHOR_X;
            mKind = SLOT_PLAYER_KIND_GUIDED;
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            mStatusFlags &= ~PLAYER_FLAG_NO_DAMAGE;
            mGuidedByObjectState.mGuided = 0;
            mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_PLAYER_XY;
            mKind = SLOT_PLAYER_KIND_NONE;
            break;
        default:
            if ((s8) mGuidedByObjectState.mContactThisCall == 0) {
                SpinJumpStartParams spinJumpParams(0x5800, 0x1000, 0);
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_SPIN_JUMP), (s32) &spinJumpParams);
                mInputLockTimer = SLOT_PLAYER_INPUT_LOCK_FRAMES;
                StartSoundStacked(0x66, &mPos);
                s32 exitSpeedLimit = mPowerRecord->mTargetSpeedNoRunKey;
                s32 exitSpeed = mGuidedByObjectState.mExitSpeed;
                if (exitSpeed < -exitSpeedLimit) {
                    exitSpeed = -exitSpeedLimit;
                } else if (exitSpeed > exitSpeedLimit) {
                    exitSpeed = exitSpeedLimit;
                }
                mMoveSpeed = exitSpeed;
            } else {
                mRotation.mAngleY = mGuidedByObjectState.mAngle;
            }
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceGuidedThenPrevFunc(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mStatusFlags |= PLAYER_FLAG_NO_SWIM_START;
            mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_ANCHOR_X;
            mKind = SLOT_PLAYER_KIND_GUIDED;
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mStatusFlags &= ~PLAYER_FLAG_NO_SWIM_START;
            mGuidedByObjectState.mGuided = 0;
            mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_PLAYER_XY;
            mKind = SLOT_PLAYER_KIND_NONE;
            break;
        default:
            if ((s8) mGuidedByObjectState.mContactThisCall != 0) {
                mRotation.mAngleY = mGuidedByObjectState.mAngle;
            } else {
                SetCurrentFunc(mPrevFunc, 0);
            }
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceEShockThenDamage(s32 unusedArgument) {
    s32 funcArgument;
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartSoundStacked(gEShockSoundIds[mTableSetIndex], &mPos);
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.y = 0;
            mRotation.mAngleY = 0;
            StartAnm(PLAYER_ANIMATION_E_SHOCK, 0, 0, 0x800, 0);
            switch (mPower) {
                case 0:
                    mCurrentFuncTimer = 30;
                    break;
                default:
                    mCurrentFuncTimer = 60;
                    break;
            }
            mKind = SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK;
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            RequestPauseOtherSlotObjects();
            break;
        case -1:
            mKind = SLOT_PLAYER_KIND_NONE;
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            mStatusFlags &= ~PLAYER_FLAG_DAMAGE_POWER_CHANGE;
            RequestResumeOtherSlotObjects();
            break;
        default:
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_E_SHOCK_STEP_COUNTDOWN:
                    DecrementSignedHalfwordUnlessZero(&mCurrentFuncTimer);
                    if (mCurrentFuncTimer > 1) {
                        CreateCenterEmitters();
                    }
                    mMoveSpeed = 0;
                    mVerticalAcceleration = 0;
                    mVerticalTarget = 0;
                    if (mCurrentFuncTimer == 0) {
                        funcArgument = 1;
                        SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_GROUND_MOVE3), (s32) &funcArgument);
                        s8 power = mPower;
                        if (IsZeroForEShockDamage(power) || IsFourForEShockDamage(power)) {
                            SetActionFunc(HandlerForGroup10(HANDLER_ADVANCE_DEATH), 0);
                        } else {
                            mStatusFlags |= PLAYER_FLAG_DAMAGE_POWER_CHANGE;
                            RequestPowerOneForListedPowers();
                            mInvulnerableTimer = SLOT_PLAYER_POWER_LOSS_INVULNERABLE;
                        }
                        return TRUE;
                    }
                    break;
                case SLOT_PLAYER_E_SHOCK_STEP_LANDING_FIRST:
                case SLOT_PLAYER_E_SHOCK_STEP_LANDING_SECOND:
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        mCurrentFuncStep++;
                        StartAnm(PLAYER_ANIMATION_E_DAMAGE_TWO, 0, 0, 0x800, 0);
                    }
                    break;
                default:
                    if (IsAnimationAtEnd() != 0) {
                        funcArgument = 1;
                        SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE25), (s32) &funcArgument);
                        mInvulnerableTimer = SLOT_PLAYER_POWER_LOSS_INVULNERABLE;
                        return TRUE;
                    }
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceEShockThenTiny(s32 unusedArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.y = 0;
            mRotation.mAngleY = 0;
            StartAnm(PLAYER_ANIMATION_E_SHOCK, 0, 0, 0x800, 0);
            mKind = SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK;
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            mActionFlags |= PLAYER_FLAG_KEEP_ANGLE_Y;
            break;
        case -1:
            mKind = SLOT_PLAYER_KIND_NONE;
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            mActionFlags &= ~PLAYER_FLAG_KEEP_ANGLE_Y;
            break;
        default:
            mMoveSpeed = 0;
            mVerticalAcceleration = 0;
            mVerticalTarget = 0;
            CreateCenterEmitters();
            if ((mActionFlags & PLAYER_FLAG_KEEP_ANGLE_Y) == 0) {
                mRotation.mAngleY = ComputeFacingAngle(mFacing);
                s32 funcArgument = 1;
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE26), (s32) &funcArgument);
                mInvulnerableTimer = SLOT_PLAYER_POWER_LOSS_INVULNERABLE;
                TryRequestPower(SLOT_PLAYER_STATE_POWER_TINY);
                gUnreadSlotValues[mOwnerSlot] = 0x168;
                return TRUE;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceEShockUntilFlagClear(s32 unusedArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.y = 0;
            mRotation.mAngleY = 0;
            StartAnm(PLAYER_ANIMATION_E_SHOCK, 0, 0, 0x800, 0);
            StartSoundStacked(gEShockSoundIds[mTableSetIndex], &mPos);
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            mStatusFlags |= PLAYER_FLAG_E_SHOCK;
            break;
        case -1:
            mKind = SLOT_PLAYER_KIND_NONE;
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            break;
        default:
            mMoveSpeed = 0;
            mVerticalAcceleration = 0;
            mVerticalTarget = 0;
            if ((mStatusFlags & PLAYER_FLAG_E_SHOCK) == 0) {
                mRotation.mAngleY = ComputeFacingAngle(mFacing);
                s32 funcArgument = 1;
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE27), (s32) &funcArgument);
                return TRUE;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceBuried(s32 unusedArgument) {
    s32 funcArgument;
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartSoundStacked(gBuriedSoundIds[mTableSetIndex], &mPos);
            StartAnm(PLAYER_ANIMATION_BURIED_ST, 0, 0, 0x1000, 0);
            mActionFlags |= (PLAYER_FLAG_CONTROL_LOCKED | PLAYER_FLAG_FACING_LOCKED | PLAYER_FLAG_SKIP_GRAVITY |
                             PLAYER_FLAG_SKIP_VERTICAL_TARGET);
            mStatusFlags |= PLAYER_FLAG_BURIED;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVerticalTarget = -0x4000;
            mVerticalAcceleration = -0x580;
            if (mVelocity.y > 0) {
                mVelocity.y = 0;
            }
            break;
        case -1:
            mActionFlags &= ~(PLAYER_FLAG_CONTROL_LOCKED | PLAYER_FLAG_FACING_LOCKED | PLAYER_FLAG_SKIP_GRAVITY |
                              PLAYER_FLAG_SKIP_VERTICAL_TARGET);
            mStatusFlags &= ~PLAYER_FLAG_BURIED;
            break;
        default:
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_BURIED_STEP_ANIMATION_END:
                    if (IsAnimationAtEnd() != 0) {
                        mCurrentFuncStep++;
                        StartAnm(PLAYER_ANIMATION_BURIED, 1, 0, 0x1000, 0);
                        mCurrentFuncTimer = 0xb4;
                    }
                    break;
                case SLOT_PLAYER_BURIED_STEP_COUNTDOWN:
                    if (GetPressedDirectionJumpRunBits() != 0) {
                        mCurrentFuncTimer -= 7;
                    } else {
                        mCurrentFuncTimer -= 1;
                    }
                    if (mCurrentFuncTimer < 0) {
                        mCurrentFuncTimer = 0;
                    }
                    if (mCurrentFuncTimer == 0 && (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        mCurrentFuncStep++;
                        StartAnm(PLAYER_ANIMATION_BURIED_ED, 1, 0, 0x1000, 0);
                        mStatusFlags &= ~PLAYER_FLAG_BURIED;
                    }
                    break;
                default:
                    if (IsAnimationAtEnd() != 0) {
                        funcArgument = 1;
                        SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE28), (s32) &funcArgument);
                        return TRUE;
                    }
                    if ((u32) GetAnimationFrame() > 15) {
                        if (GetHorizontalDownBits() != 0) {
                            funcArgument = 1;
                            SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE29), (s32) &funcArgument);
                            return TRUE;
                        }
                        if (TryStartTransitionFromGround() != 0) {
                            return TRUE;
                        }
                    }
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceBuriedDamage(s32 unusedArgument) {
    s32 step = mCurrentFuncStep;
    s32 funcArgument;
    if (step != -1) {
        if (step == 0) {
            mCurrentFuncStep = step + 1;
            StartAnm(PLAYER_ANIMATION_BURIED_DAMAGE, 1, 0, 0x1000, 0);
        } else {
            if (IsAnimationAtEnd() != 0) {
                funcArgument = 1;
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE30), (s32) &funcArgument);
                return TRUE;
            }
            if ((u32) GetAnimationFrame() > 20) {
                if (GetHorizontalDownBits() != 0) {
                    funcArgument = 1;
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE31), (s32) &funcArgument);
                    return TRUE;
                }
                if (TryStartTransitionFromGround() != 0) {
                    return TRUE;
                }
            }
            AdvanceAnimation();
        }
    }
    return TRUE;
}

void SlotPlayer::StartSequenceForCurrentSlot(s32 sequenceId) {
    if (mOwnerSlot != gCurrentSlot || coop_others_play(mOwnerSlot)) {  // PORT: coop
        return;
    }
    ResumeAndStartSeqAtNormalTempo(sequenceId);
}

s32 SlotPlayer::ComputeInputDirectionSpeed(s32 unusedArgument) {
    if (mMainTileContact.IsOnSlope() != 0) {
        if (mSpeedTableIndex == 1) {
            return mPowerRecord->mRunSpeedTableOne * gSideSigns[mMainTileContact.GetSlopeSide()];
        }
        return gSideSigns[mMainTileContact.GetSlopeSide()] << 14;
    }
    return 0;
}

BOOL SlotPlayer::IsLeftRightOrUpKeyDownOnGround() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        if (mEndCheckDelayTimer == 0) {
            switch (mMainTileContact.GetSlopeClass()) {
                case 0:
                    if (IsDownKeyDown() == 0) {
                        if ((mDownBits & (SLOT_PLAYER_STATE_KEY_LEFT | SLOT_PLAYER_STATE_KEY_RIGHT |
                                          SLOT_PLAYER_STATE_KEY_UP)) != 0) {
                            return TRUE;
                        }
                    }
                    break;
                case SLOPE_CLASS_STEEPEST:
                    break;
                default:
                    if (mMainTileContact.GetSlopeClass() != SLOPE_CLASS_STEEPEST) {
                        if (IsDownKeyDown() == 0) {
                            u16 downBits = mDownBits;
                            if ((downBits & gSlopeSideKeyMasks[mMainTileContact.GetSlopeSide()]) != 0 ||
                                IsUpKeyDown() != 0) {
                                return TRUE;
                            }
                        }
                    }
                    break;
            }
        }
    }
    return FALSE;
}

void StartReversalByKeyOrGroundMove(SlotPlayer *slotPlayer, s32 funcArgument) {
    if (slotPlayer->IsLeftKeyDown() != 0 && slotPlayer->mFacing != FACING_LEFT && slotPlayer->mMoveSpeed > 0) {
        slotPlayer->mFacing = FACING_LEFT;
        slotPlayer->mRotation.mAngleY = slotPlayer->ComputeFacingAngle(0);
        slotPlayer->SetCurrentFunc(SlotPlayer::HandlerForGroup10(HANDLER_ADVANCE_FACING_REVERSAL4), 0);
    } else if (slotPlayer->IsRightKeyDown() != 0 && slotPlayer->mFacing != FACING_RIGHT && slotPlayer->mMoveSpeed < 0) {
        slotPlayer->mFacing = FACING_RIGHT;
        slotPlayer->mRotation.mAngleY = slotPlayer->ComputeFacingAngle(1);
        slotPlayer->SetCurrentFunc(SlotPlayer::HandlerForGroup10(HANDLER_ADVANCE_FACING_REVERSAL5), 0);
    } else {
        slotPlayer->SetCurrentFunc(SlotPlayer::HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE32), (s32) &funcArgument);
    }
}

void SlotPlayer::StartSlipedAnimation() {
    mCurrentFuncStep++;
    mMoveSpeed = 0;
    mTargetSpeed = 0;
    StartAnm(PLAYER_ANIMATION_SLIPED, 0, 0, 0x1000, 0);
    StartSoundStacked(0x11d, &mPos);
}

static inline BOOL IsSameValueForSlip(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL IsSmallMagnitudeForSlip(s32 value) {
    s32 absoluteValue = value < 0 ? -value : value;
    return absoluteValue < 0x800;
}

static inline BOOL HasSlopeSideChangeForSlip(SlotPlayer *slotPlayer) {
    return (u8) (slotPlayer->mMainTileContact.mSlopeSideChangeFlags & 1) != 0;
}

static inline s32 ComputeFixed12ProductForSlip(s32 firstFactor, s32 secondFactor) {
    return MUL_FIXED12_ROUNDED(firstFactor, secondFactor);
}

BOOL SlotPlayer::AdvanceSlip(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mUnk_7af++;
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_SLIP, 0, 0, 0x1000, 0);
            mTargetSpeed = ComputeInputDirectionSpeed(mFacing);
            mCurrentFuncTimer = 8;
            UnlinkObjectIfLinked();
            mActionFlags |= PLAYER_FLAG_SLIPPING;
            mSlipChainCount = 0;
            SetTargetSpeedFunc(0);
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_SLIPPING;
            mActionFlags &= ~PLAYER_FLAG_ZERO_VERTICAL_ACCELERATION;
            mSlipChainCount = 0;
            mEndCheckDelayTimer = 0;
            break;
        default: {
            BOOL isFacingAtTarget = ApproachFacingAngle(0);
            u32 contactFlags = mContactFlags;
            if ((contactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                if ((contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_SQUAT6), 1);
                } else {
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_SWIM5), 0);
                }
                return TRUE;
            }
            if ((contactFlags & 0x100000) == 0) {
                if (TryStartJumpOrSwimStroke() != 0) {
                    return TRUE;
                }
                if (isFacingAtTarget != 0) {
                    if (IsLeftRightOrUpKeyDownOnGround() != 0) {
                        StartReversalByKeyOrGroundMove(this, 0);
                        return TRUE;
                    }
                }
            }
            if (mCurrentFuncStep == SLOT_PLAYER_SLIP_STEP_SLIP_ANIMATION) {
                if (!IsSameValueForSlip(mPower, SLOT_PLAYER_STATE_POWER_GIANT) && mMoveSpeed <= 0 &&
                    (mSurfaceFlags & SLOT_PLAYER_SURFACE_LEFT_BOUND) != 0) {
                    StartSlipedAnimation();
                } else {
                    s32 moveSpeed = mMoveSpeed;
                    BOOL isSlowAndSlopeSideChanged = IsSmallMagnitudeForSlip(moveSpeed);
                    if (isSlowAndSlopeSideChanged) {
                        isSlowAndSlopeSideChanged = HasSlopeSideChangeForSlip(this);
                    }
                    if (isSlowAndSlopeSideChanged) {
                        StartSlipedAnimation();
                    } else if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        s32 noRunSpeed = mPowerRecord->mNoRunSpeed;
                        if (moveSpeed < 0) {
                            moveSpeed = -moveSpeed;
                        }
                        u8 volume;
                        if (moveSpeed <= noRunSpeed) {
                            volume = 0;
                        } else {
                            volume = MUL_FIXED12_ROUNDED(moveSpeed - noRunSpeed, 0x3000) >> 8;
                            if (volume > 0x7f) {
                                volume = 0x7f;
                            }
                        }
                        StartSoundUnlessRunningWithVolume(0x11c, &mPos, volume);
                        if (mMoveSpeed != 0) {
                            if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0) {
                                CreateTrackedEmitterPair();
                            } else if (mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
                                CreateSingleEmitterBySpeedSign();
                            } else {
                                CreatePairEmittersBySpeedSign();
                            }
                        }
                        if (mMainTileContact.GetSlopeClass() != 0) {
                            mActionFlags |= PLAYER_FLAG_SLIPPING;
                            mUnk_b50 = 8;
                            mTargetSpeed = ComputeInputDirectionSpeed(mFacing);
                        } else {
                            mCurrentFuncTimer = 0;
                            mTargetSpeed = 0;
                            if (mMoveSpeed != 0) {
                                mActionFlags |= PLAYER_FLAG_SLIPPING;
                            } else {
                                mActionFlags &= ~PLAYER_FLAG_SLIPPING;
                                if (IsSameValueForSlip(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                                    StartSlipedAnimation();
                                } else if (IsDownKeyDownWrapper() == 0) {
                                    StartSlipedAnimation();
                                }
                            }
                        }
                    } else {
                        if (IsJumpKeyPressed() != 0 || IsAnyDirectionPressed() != 0) {
                            SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_FALL16), 0);
                            return TRUE;
                        }
                        mActionFlags |= PLAYER_FLAG_SLIPPING;
                        if ((mPrevContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                            s32 savedMoveSpeed = mMoveSpeed;
                            if ((mContactFlags & 0x80000) != 0) {
                                mMoveSpeed = savedMoveSpeed;
                                mTargetSpeed = mMoveSpeed;
                                s32 absoluteSavedSpeed = savedMoveSpeed;
                                if (absoluteSavedSpeed < 0) {
                                    absoluteSavedSpeed = -absoluteSavedSpeed;
                                }
                                mVelocity.y = ComputeFixedScaleByIndex(absoluteSavedSpeed, mSlopeClass);
                                if (mMoveFromPrevPos.y < 0) {
                                    mVelocity.y *= -1;
                                }
                            } else {
                                const s16 *sineTable = FX_SinCosTable_;
                                mMoveSpeed = ComputeFixed12ProductForSlip(
                                    savedMoveSpeed, sineTable[((u16) mContactSlopeAngle >> 4) * 2 + 1]);
                                mTargetSpeed = mMoveSpeed;
                                mVelocity.y = ComputeFixed12ProductForSlip(
                                    (savedMoveSpeed < 0 ? -savedMoveSpeed : savedMoveSpeed),
                                    sineTable[((u16) mContactSlopeAngle >> 4) * 2]);
                            }
                        }
                        if (DecrementSignedHalfwordUnlessZero(&mCurrentFuncTimer) != 0) {
                            mVerticalAcceleration = 0;
                            mActionFlags |= PLAYER_FLAG_ZERO_VERTICAL_ACCELERATION;
                        } else {
                            mActionFlags &= ~PLAYER_FLAG_ZERO_VERTICAL_ACCELERATION;
                        }
                    }
                }
                Vec3 *nodePosition = &mCharacterModel.mNodeMatrices[2].mRows[3];
                (Vec3 &) mUnk_734 = *nodePosition;
                const BoundsRect *bounds;
                switch (mPower) {
                    case 0:
                        bounds = &gSecondColliderBoundsPower0;
                        break;
                    default:
                        bounds = &gSecondColliderBoundsDefault;
                        break;
                }
                s32 scaledOffsetY = MUL_FIXED12_ROUNDED(bounds->mOffsetY, mPowerScale);
                mSecondCollider.mParams.mOffsetX =
                    gSideSigns[mFacing] * MUL_FIXED12_ROUNDED(bounds->mOffsetX, mPowerScale);
                mSecondCollider.mParams.mOffsetY = scaledOffsetY;
                s32 scaledHalfHeight = MUL_FIXED12_ROUNDED(bounds->mHalfHeight, mPowerScale);
                mSecondCollider.mParams.mHalfWidth = MUL_FIXED12_ROUNDED(bounds->mHalfWidth, mPowerScale);
                mSecondCollider.mParams.mHalfHeight = scaledHalfHeight;
                mSecondCollider.mParams.mSecondCategory = 5;
                ScanSecondColliderOnPlayerDepth();
                if (IsSameValueForSlip(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                    mSecondCollider.ProbeTilesInRect(0x6500000, mFacing, mOwnerSlot, 0);
                }
            } else {
                if (IsAnimationAtEnd() != 0) {
                    StartReversalByKeyOrGroundMove(this, 1);
                    return TRUE;
                }
            }
            AdvanceAnimation();
            break;
        }
    }
    return TRUE;
}

static inline BOOL HasSlotPlayerGroupForCarryStart(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

static inline BOOL IsObjectNotNullForCarryStart(ColliderObject *reactiveObject) {
    return reactiveObject != NULL;
}

static inline BOOL IsCurrentFuncEqualForCarryStart(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return slotPlayer->mCurrentFunc == compareFunc;
}

static inline s32 GetAbsoluteValueForCarryStart(s32 value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}

static inline BOOL IsCurrentFuncEqualForLinkCarry(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return slotPlayer->mCurrentFunc == compareFunc;
}

void SlotPlayer::StartSwimOrGroundHandler() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
        mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
        mVelocity.y = 0x1000;
        SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_SWIM6), 0);
        return;
    }
    SetCurrentFunc(&SlotPlayer::AdvanceGroundMove, 0);
}

void SlotPlayer::LinkObjectAndStartCarry(ColliderObject *linkTarget, s32 carryMode) {
    LinkObject(linkTarget);
    mActionFlags |= PLAYER_FLAG_CARRYING;
    if (carryMode != 0) {
        mMotionFlags |= 0x100;
        mMotionFlags |= 0x200;
        mMotionFlags |= PLAYER_FLAG_CARRY_THROW_TRIGGERED;
        StartSecondAnimation(1);
    } else {
        mMotionFlags &= ~PLAYER_FLAG_CARRY_THROW_TRIGGERED;
        mMotionFlags &= ~0x100;
        mMotionFlags &= ~0x200;
        StartSecondAnimation(0);
    }
    if (IsCurrentFuncEqualForLinkCarry(this, HandlerForGroup15(HANDLER_ADVANCE_SWIM17)) != 0) {
        SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_PADDLE_CARRY), carryMode);
        return;
    }
    if (mMoveSpeed != 0) {
        return;
    }
    SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CARRY_START), carryMode);
}

BOOL SlotPlayer::TryStartCarryThrow() {
    if ((mActionFlags & PLAYER_FLAG_CARRYING) == 0) {
        return FALSE;
    }
    {
        if ((mMotionFlags & 0x100) == 0) {
            BOOL isThrowTriggered;
            if (HasSlotPlayerGroupForCarryStart(mLinkedObject) != 0) {
                u8 firstKeySetting = gKeySetting;
                if (firstKeySetting == 0 || firstKeySetting == 3) {
                    isThrowTriggered = IsCarryKeyDownSettingOneOrTwo() == 0;
                } else {
                    isThrowTriggered = IsCarryKeyPressedSettingOneOrTwo();
                }
            } else {
                u8 secondKeySetting = gKeySetting;
                if (secondKeySetting == 0 || (u32) ((secondKeySetting + 0xfd) & 0xff) <= 1) {
                    isThrowTriggered = IsCarryKeyDownSettingTwo() == 0;
                } else {
                    isThrowTriggered = IsCarryKeyPressedSettingTwo();
                }
            }
            if (isThrowTriggered != 0) {
                mMotionFlags |= PLAYER_FLAG_CARRY_THROW_TRIGGERED;
                if (IsObjectNotNullForCarryStart(mLinkedObject) != 0) {
                    u16 linkedKind = mLinkedObject->mKindNumber;
                    if ((linkedKind == 0x23 || linkedKind == 0xed) &&
                        GetAbsoluteValueForCarryStart(mMoveSpeed) < 0x1000 &&
                        IsCurrentFuncEqualForCarryStart(this, HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE34)) != 0) {
                        UnlinkObject();
                    } else {
                        SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_CARRY_THROW), 0);
                        return TRUE;
                    }
                }
            }
        }
    }
    return FALSE;
}

BOOL SlotPlayer::AdvanceCarryStart(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step != -1) {
        if (step == 0) {
            mCurrentFuncStep = step + 1;
            StartAnm(PLAYER_ANIMATION_CARRY_START, 0, 0, 0x1000, 0);
            SetAnimationFrame(6);
            mMotionFlags &= ~PLAYER_FLAG_CARRY_THROW_TRIGGERED;
            mMotionFlags &= ~0x100;
            mMotionFlags &= ~0x200;
        } else {
            if (IsAnimationAtEnd() != 0) {
                StartSwimOrGroundHandler();
                return TRUE;
            }
            AdvanceAnimation();
            ApproachFacingAngle(0);
        }
    }
    return TRUE;
}

static inline BOOL IsObjectNotNullForCarryThrow(ColliderObject *reactiveObject) {
    return reactiveObject != NULL;
}

static inline BOOL IsReactiveGroupForCarryThrow(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
}

static inline BOOL IsGiantForPaddleStroke(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

BOOL SlotPlayer::AdvancePaddleCarry(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_PADDLE_CARRY, 0, 0, 0x1000, 0);
            mStatusFlags |= PLAYER_FLAG_NO_SWIM_START;
            break;
        case -1:
            mStatusFlags &= ~PLAYER_FLAG_NO_SWIM_START;
            break;
        default:
            if (IsAnimationAtEnd() != 0) {
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_SWIM7), 0);
                return TRUE;
            }
            AdvanceAnimation();
            ApproachFacingAngle(0);
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceCarryThrow(s32 unusedArgument) {
    switch (mCurrentFuncStep) {
        case 0: {  // PORT: braces, a jump may not skip an initializer
            mCurrentFuncStep++;
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0 &&
                (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0) {
                StartAnm(PLAYER_ANIMATION_SWIM_THROW, 0, 0, 0x1000, 0);
                mThrowAnimationFrame = 12;
            } else {
                StartAnm(PLAYER_ANIMATION_CARRY_THROW, 0, 0, 0x1000, 0);
                mThrowAnimationFrame = 5;
            }
            mCarryThrowFacing = mFacing;
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            u32 soundIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 2) >> 15;
            StartSoundStacked(gCarryThrowSoundIds[mTableSetIndex][soundIndex], &mPos);
            mStatusFlags |= PLAYER_FLAG_NO_SWIM_START;
            break;
        }
        case -1:
            UnlinkObject();
            mMotionFlags &= ~0x100;
            mMotionFlags &= ~0x200;
            mMotionFlags &= ~PLAYER_FLAG_CARRY_THROW_TRIGGERED;
            mStatusFlags &= ~PLAYER_FLAG_NO_SWIM_START;
            break;
        default:
            if (IsAnimationAtEnd() != 0) {
                mActionFlags &= ~PLAYER_FLAG_CARRYING;
                if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                    StartSwimOrGroundHandler();
                } else if (mVelocity.y < 0) {
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_FALL17), 0);
                } else {
                    JumpStartParams funcArgument;
                    funcArgument.mJumpSpeed = mVelocity.y;
                    funcArgument.mWithSound = 0;
                    funcArgument.mRefreshChain = 1;
                    funcArgument.mForceSpeed = 0;
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_FALL18), (s32) &funcArgument);
                }
                return TRUE;
            }
            if (IsJumpKeyPressed() != 0 && (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                RefreshJumpVelocityY();
                StartSoundByPower();
                mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
            }
            if (GetAnimationFrame() >= mThrowAnimationFrame) {
                ColliderObject *linkedObject = mLinkedObject;
                if (IsObjectNotNullForCarryThrow(linkedObject)) {
                    if (IsReactiveGroupForCarryThrow(linkedObject)) {
                        ReactiveObject *thrownObject = (ReactiveObject *) linkedObject;
                        thrownObject->mThrowRequestBits |= 1 | REACTIVE_THROW_REQUEST_SLIDE_AFTER;
                        thrownObject->mUnk_32c = 0x3900;
                        thrownObject->mThrowVelocityY = 0;
                        thrownObject->mThrowFacing = mCarryThrowFacing;
                    }
                    TryUnlinkObject(this, mLinkedObject);
                    mMotionFlags &= ~0x100;
                }
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

void SlotPlayer::PlaceAtSlotObject() {
    s32 otherSlot = (s8) mInitialOwnerSlot;
    if (otherSlot == mOwnerSlot) {
        return;
    }
    if (otherSlot >= 2) {
        return;
    }
    SlotPlayer *otherObject = GetObjectBySlot(otherSlot);
    Vector *otherPositionPtr = &otherObject->mPos;
    Vector otherPosition;
    otherPosition.x = otherPositionPtr->x;
    otherPosition.y = otherPositionPtr->y;
    otherPosition.z = otherPositionPtr->z;
    gScratchMatrix = otherObject->mAttachMatrix;
    Vector *offsetPtr = &otherObject->mAttachOffset;
    ConcatTranslationMatrix(&gScratchMatrix, offsetPtr->x, offsetPtr->y, offsetPtr->z);
    s32 placedDepth = otherPosition.z + gScratchMatrix.mRows[3].z;
    s32 placedVertical = otherPosition.y + gScratchMatrix.mRows[3].y;
    s32 placedHorizontal = otherPosition.x + gScratchMatrix.mRows[3].x;
    mPos.x = placedHorizontal;
    mPos.y = placedVertical;
    mPos.z = placedDepth;
    Rotation *otherRotation = &otherObject->mRotation;
    mRotation.mAngleX = otherRotation->mAngleX;
    mRotation.mAngleY = otherRotation->mAngleY;
    mRotation.mAngleZ = otherRotation->mAngleZ;
    mFacing = otherObject->mFacing;
}

void SlotPlayer::StartSwimWaitAnimation(s32 blendFlag) {
    mCurrentFuncStep = SLOT_PLAYER_SWIM_STEP_WAIT;
    StartAnm(PLAYER_ANIMATION_SWIM_WAIT, blendFlag, 0, 0x1000, 0);
}

void SlotPlayer::StartPaddleStroke(s32 blendFlag) {
    mCurrentFuncStep = SLOT_PLAYER_SWIM_STEP_PADDLE_ONE;
    StartAnm(PLAYER_ANIMATION_PADDLE_ONE, blendFlag, 0, 0x1000, 0);
    StartSoundStacked(0x153, &mPos);
    if (IsGiantForPaddleStroke(this) == 0) {
        return;
    }
    if ((mSurfaceFlags & SLOT_PLAYER_SURFACE_UNDERSIDE_UNDER) != 0) {
        return;
    }
    if (gSurfaceInitValueBySlot[mOwnerSlot] != 1) {
        return;
    }
    Vector emitterPos;
    Vec3 *jointPosition = &mCharacterModel.mNodeMatrices[4].mRows[3];
    s32 positionX = jointPosition->x;
    emitterPos.x = positionX;
    emitterPos.y = jointPosition->y;
    emitterPos.z = jointPosition->z;
    AddSurfaceRipple(positionX, 3);
}

void SlotPlayer::StartSwimAnimation(s32 blendFlag) {
    mCurrentFuncStep = SLOT_PLAYER_SWIM_STEP_SWIM;
    StartAnm(PLAYER_ANIMATION_SWIM, blendFlag, 0, 0x1000, 0);
}

void SlotPlayer::StartPaddleTwoAnimation() {
    mCurrentFuncStep = SLOT_PLAYER_SWIM_STEP_PADDLE_TWO;
    StartAnm(PLAYER_ANIMATION_PADDLE_TWO, 0, 0, 0x1000, 0);
}

void SlotPlayer::StartPaddleCarryAnimationOnce() {
    if (mCurrentFuncStep == SLOT_PLAYER_SWIM_STEP_PADDLE_CARRY) {
        return;
    }
    mCurrentFuncStep = SLOT_PLAYER_SWIM_STEP_PADDLE_CARRY;
    StartAnm(PLAYER_ANIMATION_PADDLE_CARRY, 0, 0, 0x1000, 0);
}

BOOL SlotPlayer::IsBlockedAboveAlongSpan() {
    s32 testHeight = mPos.y + mTopBoundsThird + 0x68000;
    for (s32 horizontalOffset = mTopBoundsFirst; horizontalOffset < mTopBoundsSecond; horizontalOffset += 0x10000) {
        if (IsSolidOrInsideAnyBounds(mPos.x + horizontalOffset, testHeight) != 0) {
            return TRUE;
        }
    }
    return IsSolidOrInsideAnyBounds(mPos.x + mTopBoundsSecond, testHeight);
}

void SlotPlayer::CreateSurfaceEmitters() {
    Vector emitterPos(mCharacterModel.mNodeMatrices[4].mRows[3].x, mSurfacePosY, mPos.z);
    if (mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        if (mMoveSpeed < 0) {
            mSurfaceThreeNegativeEmitterHandle =
                KeepOrAddEmitterEntry(mSurfaceThreeNegativeEmitterHandle, 0x5e, emitterPos, NULL, NULL, NULL, NULL);
        } else if (mMoveSpeed > 0) {
            mSurfaceThreePositiveEmitterHandle =
                KeepOrAddEmitterEntry(mSurfaceThreePositiveEmitterHandle, 0x5f, emitterPos, NULL, NULL, NULL, NULL);
        }
    } else {
        if (mMoveSpeed < 0) {
            mSurfaceNegativeEmitterHandle =
                KeepOrAddEmitterEntry(mSurfaceNegativeEmitterHandle, 0x60, emitterPos, NULL, NULL, NULL, NULL);
        } else if (mMoveSpeed > 0) {
            mSurfacePositiveEmitterHandle =
                KeepOrAddEmitterEntry(mSurfacePositiveEmitterHandle, 0x61, emitterPos, 0, 0, 0, 0);
        }
    }
}

static inline BOOL IsSameValueForSwim(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL HasLinkedObjectForSwim(SlotPlayer *slotPlayer) {
    return slotPlayer->mLinkedObject != NULL;
}

BOOL SlotPlayer::AdvanceSwim(s32 funcArgument) {
    mStompChainCount = 0;
    switch (mCurrentFuncStep) {
        case 0:
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                if ((mPrevContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0) {
                    mStatusFlags |= 0x80000;
                }
            }
            mIsPaddleStrokePending = 0;
            mIsJumpKeyLatched = 0;
            if ((mActionFlags & PLAYER_FLAG_CARRYING) != 0) {
                StartPaddleCarryAnimationOnce();
                if (funcArgument != 0) {
                    if (*(s32 *) funcArgument == 1) {
                        mVelocity.y = 0;
                    } else {
                        mVelocity.y = 0x1400;
                    }
                }
            } else if (funcArgument != 0) {
                if (*(s32 *) funcArgument == 1) {
                    mVelocity.y = 0;
                    if (IsJumpKeyDown() != 0) {
                        StartSwimAnimation(1);
                    } else {
                        StartSwimWaitAnimation(1);
                    }
                } else {
                    mVelocity.y = 0x1400;
                    if (IsJumpKeyDown() != 0) {
                        StartSwimAnimation(1);
                    } else {
                        StartPaddleStroke(1);
                    }
                }
            } else {
                if (IsJumpKeyDown() != 0) {
                    StartSwimAnimation(1);
                } else {
                    StartSwimWaitAnimation(1);
                }
            }
            mStatusFlags |= (PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP | PLAYER_FLAG_NO_SWIM_START | 0x8000000);
            mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
            break;

        case -1:
            mStatusFlags &= ~(PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP | PLAYER_FLAG_NO_SWIM_START | 0x8080000);
            break;

        default: {
            if (TryStartCarryThrow() != 0) {
                return TRUE;
            }
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0 &&
                (mSurfaceFlags & SLOT_PLAYER_SURFACE_UNDERSIDE_UNDER) == 0) {
                CreateSurfaceEmitters();
            }
            BOOL canStartJump;
            if ((mActionFlags & PLAYER_FLAG_CARRYING) != 0) {
                if (mPos.y + mCenterOffset.y > mSurfacePosY - 0x10000) {
                    if (mIsJumpKeyLatched == 0) {
                        mIsJumpKeyLatched = IsJumpKeyPressed();
                    }
                } else {
                    mIsJumpKeyLatched = 0;
                }
                if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0 && mVelocity.y >= 0 &&
                    mIsJumpKeyLatched != 0) {
                    canStartJump = 1;
                } else {
                    canStartJump = 0;
                }
                StartPaddleCarryAnimationOnce();
            } else {
                mIsJumpKeyLatched = 0;
                if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0 && mVelocity.y >= 0) {
                    canStartJump = 1;
                } else {
                    canStartJump = 0;
                }
            }
            u32 groundContact = mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
            if (groundContact == 0 && canStartJump != 0) {
                JumpStartParams jumpParams;
                switch (mPower) {
                    case SLOT_PLAYER_STATE_POWER_TINY:
                        jumpParams.mJumpSpeed = 0x2a00;
                        break;

                    case SLOT_PLAYER_STATE_POWER_GIANT:
                        jumpParams.mJumpSpeed = (mSpeedTableIndex == 1) ? (0x37b0) : (0x4200);
                        break;

                    default:
                        jumpParams.mJumpSpeed = (mSpeedTableIndex == 1) ? (0x2f40) : (0x3800);
                        break;
                }

                canStartJump = 1;
                jumpParams.mWithSound = canStartJump;
                jumpParams.mForceSpeed = 0;
                jumpParams.mRefreshChain = canStartJump;
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_FALL19), (s32) (&jumpParams));
                mStatusFlags |= PLAYER_FLAG_ALWAYS_RISE_BANDS;
                mStatusFlags |= PLAYER_FLAG_SWIM_EXIT_RISE;
                return canStartJump;
            }
            if ((gCourseSetupFlags & 8) == 0 && groundContact != 0) {
                s32 nextFuncArgument;
                if (IsSameValueForSwim(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                    if (IsBlockedAboveAlongSpan() == 0) {
                        CreateEmitterPairWhenSurfaceIsFar();
                        nextFuncArgument = 1;
                        SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE35), (s32) (&nextFuncArgument));
                        return TRUE;
                    }
                } else {
                    CreateEmitterPairWhenBelowSurface();
                    nextFuncArgument = 1;
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE36), (s32) (&nextFuncArgument));
                    return TRUE;
                }
            }
            ApproachFacingAngle(0);
            if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                if (IsJumpKeyPressed() != 0) {
                    if ((gCourseSetupFlags & 8) != 0) {
                        mVelocity.y -= 0x1400;
                        if (mVelocity.y < -0x2000) {
                            mVelocity.y = -0x2000;
                        }
                    } else {
                        mVelocity.y += 0x1400;
                        if (mVelocity.y > 0x2000) {
                            mVelocity.y = 0x2000;
                        }
                    }
                    StartSoundStacked(0x153, &mPos);
                    mIsPaddleStrokePending = 1;
                }
                if ((mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0) {
                    if ((mSurfaceFlags & 4) != 0) {
                        mVelocity.y = -0x1e00;
                    }
                }
            }
            u32 savedFlags = mStatusFlags;
            if ((savedFlags & 0x80000) != 0) {
                if (mVelocity.y >= -0x400) {
                    mStatusFlags = savedFlags & ~0x80000;
                }
            }
            if (mIsPaddleStrokePending != 0) {
                if (mAnimationIndex == PLAYER_ANIMATION_PADDLE_ONE) {
                    if ((u32) GetAnimationFrame() > 9) {
                        SetAnimationFrame(0);
                        mIsPaddleStrokePending = 0;
                    }
                } else {
                    StartPaddleStroke(0);
                    mIsPaddleStrokePending = 0;
                }
            }
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_SWIM_STEP_WAIT:
                    if (IsJumpKeyDown() != 0) {
                        StartSwimAnimation(0);
                    }
                    break;

                case SLOT_PLAYER_SWIM_STEP_PADDLE_ONE:
                    if (IsAnimationAtEnd() != 0) {
                        if (IsJumpKeyDown() != 0) {
                            StartSwimAnimation(0);
                        } else {
                            StartPaddleTwoAnimation();
                        }
                    }
                    break;

                case SLOT_PLAYER_SWIM_STEP_SWIM:
                    SetAnimationSpeed((IsSameValueForSwim(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) ? (0x800) : (0x1000));
                    if (IsJumpKeyDown() == 0) {
                        StartPaddleTwoAnimation();
                    }
                    break;

                case SLOT_PLAYER_SWIM_STEP_PADDLE_TWO:
                    if (IsAnimationAtEnd() != 0) {
                        StartSwimWaitAnimation(0);
                    }
                    break;

                case SLOT_PLAYER_SWIM_STEP_PADDLE_CARRY:
                    if (!HasLinkedObjectForSwim(this)) {
                        if (IsJumpKeyDown() != 0) {
                            StartSwimAnimation(0);
                        } else {
                            StartSwimWaitAnimation(0);
                        }
                    }
                    break;
            }

            AdvanceAnimation();
            break;
        }
    }

    return TRUE;
}

static inline BOOL IsBodyFlagsClearForNetMove(SlotPlayer *slotPlayer) {
    if (slotPlayer->mIsOnNet != 0) {
        return (slotPlayer->mContactFlags & 0x3c0) == 0;
    }
    return (slotPlayer->mSurfaceFlags & SLOT_PLAYER_SURFACE_BODY_TILE_MASK) == 0;
}

static inline BOOL IsSameValueForRotationStop(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL IsFuncDifferentForNetWait(SlotPlayerFn *firstFunc, SlotPlayerFn *secondFunc) {
    return *firstFunc != *secondFunc;
}

static inline BOOL IsFuncSameForNetWait(SlotPlayerFn *firstFunc, SlotPlayerFn *secondFunc) {
    return !IsFuncDifferentForNetWait(firstFunc, secondFunc);
}

BOOL SlotPlayer::IsNetOrPeaPlantWaitElseSetFlag() {
    SlotPlayerFn netOrPeaPlantWaitFunc = HandlerForGroup10(HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION2);
    if (IsFuncSameForNetWait(&mCurrentFunc, &netOrPeaPlantWaitFunc)) {
        return TRUE;
    }
    mStatusFlags |= PLAYER_FLAG_REQUEST_NET_WAIT;
    return FALSE;
}

BOOL SlotPlayer::StartRotationAroundPoint(Vector *center) {
    SlotPlayerFn netOrPeaPlantWaitFunc = HandlerForGroup10(HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION3);
    if (!IsFuncSameForNetWait(&mCurrentFunc, &netOrPeaPlantWaitFunc)) {
        SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION8), 0);
    }
    mPos.z = 0;
    mRotationCenter.x = center->x;
    mRotationCenter.y = center->y;
    mRotationCenter.z = center->z;
    mRotationAngle = (u16) mRotation.mAngleY;
    mCenterOffsetX = mPos.x - mRotationCenter.x;
    mCenterOffsetZ = mPos.z - mRotationCenter.z;
    return TRUE;
}

static inline s32 ComputeFixed12ProductForRotation(s32 firstFactor, s32 secondFactor) {
    return MUL_FIXED12_ROUNDED(firstFactor, secondFactor);
}

void SlotPlayer::PlaceRotatedAroundCenter(s32 angleOffset, s32 drawScaleFactor, s32 modelVerticalOffset) {
    s32 firstFactor = FX_SinIdx((u16) angleOffset);
    s32 secondFactor = FX_CosIdx((u16) angleOffset);
    mRotation.mAngleY = mRotationAngle + angleOffset;
    s32 rotatedHorizontal = ComputeFixed12ProductForRotation(secondFactor, mCenterOffsetX) +
                            ComputeFixed12ProductForRotation(firstFactor, mCenterOffsetZ);
    s32 rotatedDepth = ComputeFixed12ProductForRotation(secondFactor, mCenterOffsetZ) -
                       ComputeFixed12ProductForRotation(firstFactor, mCenterOffsetX);
    mPos.x = mRotationCenter.x + rotatedHorizontal;
    mPos.z = mRotationCenter.z + rotatedDepth;
    mDrawScaleFactor = drawScaleFactor;
    mModelVerticalOffset = modelVerticalOffset;
}

void SlotPlayer::PlaceAtPositionWithAngle(s32 angleOffset, s32 drawScaleFactor, Vector *newPosition) {
    mRotation.mAngleY = mRotationAngle + angleOffset;
    mPos.x = newPosition->x;
    mPos.y = newPosition->y;
    mPos.z = newPosition->z;
    mDrawScaleFactor = drawScaleFactor;
}

void SlotPlayer::StopRotationAroundPoint(s32 angleOffset) {
    s32 funcArgument = 0;
    mRotationAngle = (u16) (mRotationAngle + angleOffset);
    mRotation.mAngleY = mRotationAngle;
    mDrawScaleFactor = 0x1000;
    mModelVerticalOffset = 0;
    if (IsSameValueForRotationStop(mRotationAngle, 0x8000)) {
        mCollider.mDepthFilter = 0;
        mMainTileContact.mDepthFilter = 0;
        mMainLineAttachment.mLayer = 0;
    } else if (IsSameValueForRotationStop(mRotationAngle, 0)) {
        mCollider.mDepthFilter = 1;
        mMainTileContact.mDepthFilter = 1;
        mMainLineAttachment.mLayer = 1;
    }
    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE), (s32) &funcArgument);
}

void SlotPlayer::StartSoundByBodyOnNet() {
    if (mMainTileContact.mBodyOnNet == 1) {
        StartSoundStacked(0xf2, &mPos);
    } else {
        StartSoundStacked(0, &mPos);
    }
}

void SlotPlayer::StartSoundByBodyOnNetAtFrames(s32 tableIndex) {
    if (DoesAnimationReachFrame(gBodyOnNetSoundFrames[tableIndex][0]) != 0 ||
        DoesAnimationReachFrame(gBodyOnNetSoundFrames[tableIndex][1]) != 0) {
        StartSoundByBodyOnNet();
    }
}

void SlotPlayer::RefreshNotTinyFlag() {
    BOOL isTiny = mPower == SLOT_PLAYER_STATE_POWER_TINY;
    if (isTiny != 0) {
        mStatusFlags &= ~PLAYER_FLAG_NO_JUMP_OR_SWIM;
    } else {
        mStatusFlags |= PLAYER_FLAG_NO_JUMP_OR_SWIM;
    }
}

BOOL SlotPlayer::AdvanceNetOrPeaPlantMove(s32 funcArgument) {
    s32 directionDownBits = GetDirectionDownBits();
    s32 waitAnimationId =
        (mMainTileContact.mBodyOnNet == 1) ? PLAYER_ANIMATION_NET_WAIT : PLAYER_ANIMATION_PEA_PLANT_WAIT;
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            mMotionFlags |= PLAYER_FLAG_ON_NET_OR_PEA_PLANT;
            mVerticalAcceleration = 0;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mRotation.mAngleY = mRotationAngle;
            mPos.z = 0;
            if (mMainTileContact.mBodyOnNet == 1) {
                mIsOnNet = 1;
                StartAnm(waitAnimationId, 0, 0, 0x800, 0);
                mCurrentFuncStep++;
            } else {
                mIsOnNet = 0;
                if (funcArgument == 0) {
                    StartAnm(PLAYER_ANIMATION_PEA_PLANT_ST, 0, 0, 0x1000, 0);
                    StartSoundByBodyOnNet();
                } else {
                    StartAnm(waitAnimationId, 0, 0, 0x800, 0);
                    mCurrentFuncStep++;
                }
            }
            mActionFlags |= (PLAYER_FLAG_SKIP_GRAVITY | PLAYER_FLAG_KEEP_POS_Z);
            RefreshNotTinyFlag();
            gIsAlternateFollowActive[mOwnerSlot] = 1;
            break;
        case -1:
            mVerticalAcceleration = *mVerticalAccelerationTable;
            mMotionFlags &= ~PLAYER_FLAG_ON_NET_OR_PEA_PLANT;
            mActionFlags &= ~(PLAYER_FLAG_SKIP_GRAVITY | PLAYER_FLAG_KEEP_POS_Z);
            mStatusFlags &= ~PLAYER_FLAG_NO_JUMP_OR_SWIM;
            gIsAlternateFollowActive[mOwnerSlot] = 0;
            break;
        default:
            RefreshNotTinyFlag();
            if (IsBodyFlagsClearForNetMove(this) != 0 ||
                ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 && IsUpKeyDown() == 0)) {
                mRotation.mAngleY = ComputeFacingAngle(mFacing);
                s32 groundMoveArgument = 0;
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE38), (s32) &groundMoveArgument);
                return TRUE;
            }
            if (mMainTileContact.mBodyOnNet == 1 && IsRunKeyPressed() != 0) {
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_NET_ATTACK2), 0);
                return TRUE;
            }
            s32 verticalSpeed = (IsRunKeyDown() != 0) ? 0x1800 : 0x1000;
            mVelocity.y = 0;
            if ((directionDownBits & SLOT_PLAYER_STATE_KEY_UP) != 0) {
                mVelocity.y = verticalSpeed;
            } else if ((directionDownBits & SLOT_PLAYER_STATE_KEY_DOWN) != 0) {
                mVelocity.y = -verticalSpeed;
            }
            mMoveSpeed = 0;
            if (mMainTileContact.mBodyOnNet == 1) {
                s32 horizontalSpeed = (IsRunKeyDown() != 0) ? 0x1400 : 0xe00;
                if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) == 0 &&
                    (directionDownBits & SLOT_PLAYER_STATE_KEY_LEFT) != 0) {
                    mMoveSpeed = -horizontalSpeed;
                } else if ((mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) == 0 &&
                           (directionDownBits & SLOT_PLAYER_STATE_KEY_RIGHT) != 0) {
                    mMoveSpeed = horizontalSpeed;
                }
            } else {
                s32 horizontalSpeed = (IsRunKeyDown() != 0) ? 0xb00 : 0x800;
                if ((directionDownBits & (SLOT_PLAYER_STATE_KEY_UP | SLOT_PLAYER_STATE_KEY_DOWN)) == 0) {
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) == 0 &&
                        (directionDownBits & SLOT_PLAYER_STATE_KEY_LEFT) != 0) {
                        mMoveSpeed = -horizontalSpeed;
                    } else if ((mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) == 0 &&
                               (directionDownBits & SLOT_PLAYER_STATE_KEY_RIGHT) != 0) {
                        mMoveSpeed = horizontalSpeed;
                    }
                }
            }
            if (mCurrentFuncStep == SLOT_PLAYER_NET_OR_PEA_STEP_PLANT_START) {
                if (IsAnimationAtEnd() != 0) {
                    mCurrentFuncStep++;
                    StartAnm(waitAnimationId, 0, 0, 0x800, 0);
                }
            } else if (mVelocity.x != 0 || mVelocity.y != 0) {
                s32 animationSpeed;
                if (IsRunKeyDown() != 0) {
                    if (mVelocity.y < 0) {
                        animationSpeed = 0x1e00;
                    } else {
                        animationSpeed = -0x1e00;
                    }
                } else {
                    if (mVelocity.y < 0) {
                        animationSpeed = 0x1800;
                    } else {
                        animationSpeed = -0x1800;
                    }
                }
                if (mMoveFromPrevPos.x != 0 || mMoveFromPrevPos.y != 0) {
                    StartSoundByBodyOnNetAtFrames(mIsOnNet);
                }
                s32 animationId;
                if (mMainTileContact.mBodyOnNet == 1) {
                    animationId = (mVelocity.y != 0) ? 0x70 : 0x75;
                } else {
                    animationId = PLAYER_ANIMATION_PEA_PLANT;
                }
                StartAnm(animationId, 0, 0, animationSpeed, 0);
            } else {
                StartAnm(waitAnimationId, 0, 0, 0x800, 0);
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

void SlotPlayer::StartNetOrPeaPlantWaitAnimation() {
    if (mMainTileContact.mBodyOnNet == 1) {
        StartAnm(PLAYER_ANIMATION_NET_WAIT, 0, 0, 0x800, 0);
        return;
    }
    StartAnm(PLAYER_ANIMATION_PEA_PLANT_WAIT, 0, 0, 0x800, 0);
}

BOOL SlotPlayer::AdvanceNetOrPeaPlantWaitAnimation(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            mMotionFlags |= PLAYER_FLAG_ON_NET_OR_PEA_PLANT;
            if (funcArgument == 0) {
                mCurrentFuncStep++;
                StartNetOrPeaPlantWaitAnimation();
            }
            mVerticalAcceleration = 0;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mIsContactRefreshEnabled = 0;
            mActionFlags |= (PLAYER_FLAG_SKIP_GRAVITY | PLAYER_FLAG_KEEP_POS_Z);
            mStatusFlags |= PLAYER_FLAG_NO_JUMP_OR_SWIM;
            gIsAlternateFollowActive[mOwnerSlot] = 1;
            break;
        case -1:
            mVerticalAcceleration = *mVerticalAccelerationTable;
            mMotionFlags &= ~PLAYER_FLAG_ON_NET_OR_PEA_PLANT;
            mIsContactRefreshEnabled = 1;
            RefreshContactFlags(0);
            mActionFlags &= ~(PLAYER_FLAG_SKIP_GRAVITY | PLAYER_FLAG_KEEP_POS_Z);
            mStatusFlags &= ~PLAYER_FLAG_NO_JUMP_OR_SWIM;
            gIsAlternateFollowActive[mOwnerSlot] = 0;
            break;
        default:
            if (mCurrentFuncStep == SLOT_PLAYER_NET_OR_PEA_STEP_PLANT_START && IsAnimationAtEnd() != 0) {
                StartNetOrPeaPlantWaitAnimation();
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceNetAttack(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            mIsNetAttackRepeat = 0;
            mMotionFlags |= PLAYER_FLAG_ON_NET_OR_PEA_PLANT;
            StartAnm(PLAYER_ANIMATION_NET_ATTACK, 0, 0, 0x1000, 0);
            mVerticalAcceleration = 0;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mPos.z = 0;
            mCenterOffsetX = mPos.x - mRotationCenter.x;
            mCenterOffsetZ = mPos.z - mRotationCenter.z;
            mActionFlags |= (PLAYER_FLAG_SKIP_GRAVITY | PLAYER_FLAG_KEEP_POS_Z);
            RefreshNotTinyFlag();
            gIsAlternateFollowActive[mOwnerSlot] = 1;
            break;
        case -1:
            mVerticalAcceleration = *mVerticalAccelerationTable;
            mMotionFlags &= ~PLAYER_FLAG_ON_NET_OR_PEA_PLANT;
            mActionFlags &= ~(PLAYER_FLAG_SKIP_GRAVITY | PLAYER_FLAG_KEEP_POS_Z);
            mStatusFlags &= ~PLAYER_FLAG_NO_JUMP_OR_SWIM;
            gIsAlternateFollowActive[mOwnerSlot] = 0;
            break;
        default:
            RefreshNotTinyFlag();
            u32 animationFrame = GetAnimationFrame();
            s32 colliderOffsetX = MUL_FIXED12_ROUNDED(gNetAttackBounds[0], mPowerScale);
            s32 colliderOffsetY = MUL_FIXED12_ROUNDED(gNetAttackBounds[1], mPowerScale);
            if (IsRunKeyPressed() != 0) {
                mIsNetAttackRepeat = 1;
            }
            if (DoesAnimationReachFrame(3) != 0) {
                Vector emitterPos;
                Vec3 *jointRow = &mCharacterModel.mNodeMatrices[0].mRows[3];
                s32 jointX = jointRow->x;
                emitterPos.x = jointX;
                emitterPos.y = jointRow->y;
                emitterPos.z = jointRow->z;
                if (GetTileBitsAtWrappedPos(jointX, emitterPos.y, 0x4000000) != 0) {
                    CreateEmitterPairAtPoint(&emitterPos);
                    StartSoundStacked(0xf3, &mPos);
                }
            }
            if (animationFrame >= 11) {
                if ((mStatusFlags & PLAYER_FLAG_REQUEST_NET_WAIT) != 0) {
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION4), 1);
                    return TRUE;
                }
                if (GetDirectionDownBits() != 0) {
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE2), 0);
                    return TRUE;
                }
            }
            if (IsAnimationAtEnd() != 0) {
                if ((mStatusFlags & PLAYER_FLAG_REQUEST_NET_WAIT) != 0) {
                    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION7), 0);
                } else {
                    SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE6), 0);
                }
                return TRUE;
            }
            if (animationFrame < 24) {
                mSecondCollider.mParams.mOffsetX = colliderOffsetX;
                mSecondCollider.mParams.mOffsetY = colliderOffsetY;
                s32 powerScale = mPowerScale;
                mSecondCollider.mParams.mHalfWidth = MUL_FIXED12_ROUNDED(gNetAttackBounds[2], powerScale);
                mSecondCollider.mParams.mHalfHeight = MUL_FIXED12_ROUNDED(gNetAttackBounds[3], powerScale);
                mSecondCollider.mParams.mSecondCategory = COLLIDER_SECOND_CATEGORY_NET_ATTACK;
                mNetAttackChainCount = 0;
                ScanSecondColliderOnOtherDepth();
            }
            if ((mStatusFlags & PLAYER_FLAG_REQUEST_NET_WAIT) == 0 && animationFrame >= 23 && mIsNetAttackRepeat != 0) {
                SetAnimationFrame(0);
                mIsNetAttackRepeat = 0;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

static inline u32 GetSlotPlayerDownBits(SlotPlayer *slotPlayer) {
    return slotPlayer->mDownBits;
}

BOOL SlotPlayer::AdvancePush(s32 unusedArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_PUSH, 1, 0, 0x800, 0);
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            mKind = SLOT_PLAYER_KIND_PUSH;
            break;

        case -1:
            mKind = SLOT_PLAYER_KIND_NONE;
            break;

        default:
            if (TryStartJump() != 0) {
                mWallContactFrames = 0;
                return TRUE;
            }
            if (mWallContactFrames == 0 || (gDownBitByFacing[mFacing] & GetSlotPlayerDownBits(this)) == 0) {
                s32 funcArgument = 1;
                SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_GROUND_MOVE), (s32) (&funcArgument));
                return TRUE;
            }
            s32 animationSpeed = mMoveSpeed;
            if (animationSpeed < 0) {
                animationSpeed = -animationSpeed;
            }
            animationSpeed = (s32) ((s64) animationSpeed * 0x1000 + 0x800 >> 12);
            if (animationSpeed < 0x800) {
                animationSpeed = 0x800;
            }
            StartAnm(PLAYER_ANIMATION_PUSH, 0, 1, animationSpeed, 0);
            AdvanceAnimation();
            break;
    }

    return TRUE;
}

BOOL SlotPlayer::AdvanceAnimationZeroAndSkipMovement(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0x800, 0);
            mStatusFlags |= PLAYER_FLAG_SKIP_MOVEMENT;
            break;
        case -1:
            mStatusFlags &= ~PLAYER_FLAG_SKIP_MOVEMENT;
            break;
        default:
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceMonkeyStartAndWaitRight(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_MONKEY_START, 0, 0, 0x800, 0);
            mStatusFlags |= PLAYER_FLAG_SKIP_MOVEMENT;
            break;
        case -1:
            mStatusFlags &= ~PLAYER_FLAG_SKIP_MOVEMENT;
            break;
        default:
            if (mCurrentFuncStep == SLOT_PLAYER_MONKEY_STEP_START && IsAnimationAtEnd() != 0) {
                mCurrentFuncStep++;
                StartAnm(PLAYER_ANIMATION_MONKEY_WAIT_R, 0, 0, 0x800, 0);
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceShootPose(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_SHOOT, 0, 0, 0x800, 0);
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags |= PLAYER_FLAG_FACING_LOCKED;
            mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            mActionFlags |= PLAYER_FLAG_SKIP_COLLIDER;
            mActionFlags |= PLAYER_FLAG_KEEP_POS_Z;
            mActionFlags |= PLAYER_FLAG_HIDDEN;
            mIsVisible = 0;
            mIsContactRefreshEnabled = 0;
            mKind = SLOT_PLAYER_KIND_SHOOT_OR_APPROACH;
            mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_ANCHOR_XY;
            mMoveSpeed = 0;
            mVelocity.y = 0;
            mVerticalAcceleration = 0;
            SetTargetSpeedFunc(0);
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_FACING_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            mActionFlags &= ~PLAYER_FLAG_SKIP_COLLIDER;
            mActionFlags &= ~PLAYER_FLAG_KEEP_POS_Z;
            mActionFlags &= ~PLAYER_FLAG_HIDDEN;
            mIsContactRefreshEnabled = 1;
            mKind = SLOT_PLAYER_KIND_NONE;
            break;
        default:
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

static inline BOOL IsInvincibleForShootFlight(SlotPlayer *slotPlayer) {
    return gInvincibleTimers[slotPlayer->mOwnerSlot] != 0;
}

BOOL SlotPlayer::AdvanceShootFlight(s32 actionArgument) {
    ShootFlightLaunchArgs *record = (ShootFlightLaunchArgs *) actionArgument;
    switch (mCurrentFuncStep) {
        case 0: {
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_SHOOT, 0, 0, 0x800, 0);
            mIsContactRefreshEnabled = 0;
            mSecondInvulnerableTimer = SLOT_PLAYER_SHOOT_FLIGHT_SECOND_TIMER;
            mNoGiveTimer = SLOT_PLAYER_SHOOT_FLIGHT_NO_GIVE_FRAMES;
            mActionFlags |= (PLAYER_FLAG_CONTROL_LOCKED | PLAYER_FLAG_FACING_LOCKED | PLAYER_FLAG_SKIP_GRAVITY |
                             PLAYER_FLAG_KEEP_POS_Z | PLAYER_FLAG_NO_DEATH_BELOW_VIEW | PLAYER_FLAG_NO_LANDING_SOUND);
            mStatusFlags |= (PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP | PLAYER_FLAG_NO_WALL_CONTACT_HANDLER);
            mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_PLAYER_XY;
            gIsAlternateFollowActive[mOwnerSlot] = 1;
            mIsQuarterAngleLaunch = 0;
            s32 launchSpeed;
            s32 launchVerticalSpeed;
            if (record != NULL) {
                s32 angleIndex = (record->mAngleX >> 4) * 2;
                launchSpeed = MUL_FIXED12_ROUNDED(record->mSpeed, FX_SinCosTable_[angleIndex + 1]);
                launchVerticalSpeed = MUL_FIXED12_ROUNDED(record->mSpeed, FX_SinCosTable_[angleIndex]);
                if (record->mAngleY < 0) {
                    launchSpeed *= -1;
                }
                mDoesHoldVertically = record->mUseVerticalHold;
                if ((s16) record->mAngleX == 0x4000) {
                    mIsQuarterAngleLaunch = 1;
                }
                if (mDoesHoldVertically != 0) {
                    mCurrentFuncTimer = record->mVerticalHoldFrameCount;
                } else {
                    mCurrentFuncTimer = 0;
                }
            } else {
                launchSpeed = MUL_FIXED12_ROUNDED(FX_SinCosTable_[0x401], 0x4000);
                launchVerticalSpeed = MUL_FIXED12_ROUNDED(FX_SinCosTable_[0x400], 0x4000);
                mDoesHoldVertically = 1;
                mCurrentFuncTimer = 0x3c;
            }
            mMoveSpeed = launchSpeed;
            mTargetSpeed = launchSpeed;
            mVelocity.y = launchVerticalSpeed;
            mVerticalAcceleration = 0;
            mWallHitDelayTimer = 4;
            mContactRefreshDelayTimer = 8;
            if (mRotation.mAngleY < 0) {
                mFacing = FACING_LEFT;
            } else {
                mFacing = FACING_RIGHT;
            }
            if (mIsQuarterAngleLaunch != 0) {
                mRotation.mAngleY = 0;
            } else {
                mRotation.mAngleY = ComputeFacingAngle(mFacing);
            }
            SetTargetSpeedFunc(0);
            break;
        }
        case -1:
            mIsContactRefreshEnabled = 1;
            mActionFlags &= ~(PLAYER_FLAG_CONTROL_LOCKED | PLAYER_FLAG_FACING_LOCKED | PLAYER_FLAG_SKIP_GRAVITY |
                              PLAYER_FLAG_KEEP_POS_Z | PLAYER_FLAG_NO_DEATH_BELOW_VIEW | PLAYER_FLAG_NO_LANDING_SOUND);
            mStatusFlags &= ~(PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP | PLAYER_FLAG_NO_WALL_CONTACT_HANDLER);
            gIsAlternateFollowActive[mOwnerSlot] = 0;
            if (gZoomFactorCounts[mOwnerSlot][3] != 0) {
                gZoomFactorCounts[mOwnerSlot][3]--;
            }
            mRotation.mAngleX = 0;
            break;
        default: {
            s32 funcArgument;
            if (mVelocity.y <= 0) {
                mActionFlags &= ~PLAYER_FLAG_NO_DEATH_BELOW_VIEW;
            } else {
                Vector emitterPos = mPos;
                mTrackedEmitterHandles[8] =
                    KeepOrAddEmitterEntry(mTrackedEmitterHandles[8], 0x9a, emitterPos, NULL, NULL, NULL, NULL);
            }
            if ((u16) (mCollider.mContactCategoryBits & 1) != 0 &&
                IsInvincibleForShootFlight(GetObjectBySlot((s8) (mOwnerSlot ^ 1)))) {
                funcArgument = 0;
                SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_GROUND_MOVE60), (s32) &funcArgument);
                return TRUE;
            }
            if (mIsQuarterAngleLaunch != 0 && mVelocity.y <= 0) {
                if ((mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0) {
                    StopSoundById(gDeathAndShootStopSoundIds[mTableSetIndex]);
                }
                SetCurrentFunc(&SlotPlayer::AdvanceFall, 0);
                return TRUE;
            }
            if (DecrementSignedHalfwordUnlessZero(&mContactRefreshDelayTimer) == 0) {
                mIsContactRefreshEnabled = 1;
                mActionFlags &= ~PLAYER_FLAG_KEEP_POS_Z;
            }
            DecrementSignedHalfwordUnlessZero(&mWallHitDelayTimer);
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_SHOOT_FLIGHT_LANDING:
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        mCurrentFuncStep++;
                        StartAnm(PLAYER_ANIMATION_SLPBK, 0, 0, 0x800, 0);
                    }
                    break;
                case SLOT_PLAYER_SHOOT_FLIGHT_JUMP_OR_SWIM:
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                        s32 absoluteSpeed = mMoveSpeed;
                        if (absoluteSpeed < 0) {
                            absoluteSpeed = -absoluteSpeed;
                        }
                        if (absoluteSpeed < 0x1000) {
                            if (TryStartJumpOrSwimStroke() != 0) {
                                return TRUE;
                            }
                        }
                    }
                    if (mMoveSpeed == 0) {
                        mCurrentFuncStep++;
                        StartAnm(PLAYER_ANIMATION_LOST, 0, 0, 0x2000, 0);
                    } else {
                        CreatePairEmittersBySpeedSign();
                        StartSoundUnlessRunning(0x14b, &mPos);
                    }
                    break;
                default:
                    if (IsAnimationAtEnd() != 0) {
                        funcArgument = 0;
                        SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE39), (s32) &funcArgument);
                        return TRUE;
                    }
                    break;
            }
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                mTargetSpeed = 0;
                mRotation.mAngleX = 0;
                gIsAlternateFollowActive[mOwnerSlot] = 0;
            } else {
                s32 absoluteSpeedForPitch = mMoveSpeed;
                if (absoluteSpeedForPitch < 0) {
                    absoluteSpeedForPitch = -absoluteSpeedForPitch;
                }
                mRotation.mAngleX = ComputeAngleFromComponents(mVelocity.y, absoluteSpeedForPitch);
                if (mWallHitDelayTimer == 0 && (mContactFlags & SLOT_PLAYER_CONTACT_X_MOTION_BLOCKED) != 0) {
                    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_FALL29), 0);
                    return TRUE;
                }
            }
            if (mDoesHoldVertically != 0) {
                if (DecrementSignedHalfwordUnlessZero(&mCurrentFuncTimer) != 0) {
                    mVerticalAcceleration = 0;
                } else {
                    mVerticalAcceleration = mVerticalAccelerationTable[2];
                }
            } else {
                mVerticalAcceleration = mVerticalAccelerationTable[2];
            }
            AdvanceAnimation();
            break;
        }
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceApproachTargetPosAndFlag(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0, 0);
            mActionFlags |= (PLAYER_FLAG_CONTROL_LOCKED | PLAYER_FLAG_FACING_LOCKED | PLAYER_FLAG_SKIP_GRAVITY |
                             PLAYER_FLAG_KEEP_POS_Z | PLAYER_FLAG_SKIP_COLLIDER);
            mIsContactRefreshEnabled = 0;
            mKind = SLOT_PLAYER_KIND_SHOOT_OR_APPROACH;
            mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_ANCHOR_XY;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.y = 0;
            mVerticalAcceleration = 0;
            mPos.z = mTargetPos.z;
            StartSoundStacked(0x16a, &mPos);
            SetTargetSpeedFunc(0);
            break;
        case -1:
            mActionFlags &= ~(PLAYER_FLAG_CONTROL_LOCKED | PLAYER_FLAG_FACING_LOCKED | PLAYER_FLAG_SKIP_GRAVITY |
                              PLAYER_FLAG_KEEP_POS_Z | PLAYER_FLAG_APPROACH_DONE | PLAYER_FLAG_SKIP_COLLIDER);
            mIsContactRefreshEnabled = 1;
            mKind = SLOT_PLAYER_KIND_NONE;
            break;
        default:
            if (mCurrentFuncStep == SLOT_PLAYER_APPROACH_TARGET_POS_STEP_X) {
                if (ApproachTargetPosX(0x800) != 0) {
                    mCurrentFuncStep++;
                }
            } else if (ApproachTargetPosYWithOffset(0x800, -0x20000) != 0) {
                mActionFlags |= PLAYER_FLAG_APPROACH_DONE;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

BOOL SlotPlayer::AdvanceApproachTargetVerticalOnly(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mCurrentFuncStep++;
            StartAnm(PLAYER_ANIMATION_WAIT, 0, 0, 0, 0);
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags |= PLAYER_FLAG_FACING_LOCKED;
            mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            mActionFlags |= PLAYER_FLAG_SKIP_COLLIDER;
            mActionFlags |= PLAYER_FLAG_KEEP_POS_Z;
            mIsContactRefreshEnabled = 0;
            mKind = SLOT_PLAYER_KIND_SHOOT_OR_APPROACH;
            mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_ANCHOR_XY;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mVelocity.y = 0;
            mVerticalAcceleration = 0;
            mPos.z = mTargetPos.z;
            StartSoundStacked(0x16a, &mPos);
            SetTargetSpeedFunc(0);
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_FACING_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            mActionFlags &= ~PLAYER_FLAG_APPROACH_DONE;
            mActionFlags &= ~PLAYER_FLAG_SKIP_COLLIDER;
            mActionFlags &= ~PLAYER_FLAG_KEEP_POS_Z;
            mIsContactRefreshEnabled = 1;
            mKind = SLOT_PLAYER_KIND_NONE;
            mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_PLAYER_XY;
            break;
        default:
            if (ApproachTargetPosYWithOffset(0x800, 0) != 0) {
                StartFacingReversalOrGroundMove(0);
                return TRUE;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

void SlotPlayer::StartMonkeyStartAnimation() {
    mCurrentFuncStep = SLOT_PLAYER_MONKEY_STEP_START;
    StartAnm(PLAYER_ANIMATION_MONKEY_START, 0, 0, 0x800, 0);
    StartSoundStacked(gMonkeyStartSoundIds[mTableSetIndex], &mPos);
    StartSoundStacked(2, &mPos);
}

void SlotPlayer::AdvanceMonkeyStartStep(s32 horizontalDownBits) {
    mMoveSpeed = 0;
    if (IsAnimationAtEnd() != 0) {
        if (horizontalDownBits != 0) {
            StartMonkeyRightToLeftAnimation();
        } else {
            StartMonkeyWaitRightAnimation();
        }
    } else if (horizontalDownBits != 0) {
        StartMonkeyRightToLeftAnimation();
    }
}

void SlotPlayer::StartMonkeyWaitRightAnimation() {
    mCurrentFuncStep = SLOT_PLAYER_MONKEY_STEP_WAIT_RIGHT;
    StartAnm(PLAYER_ANIMATION_MONKEY_WAIT_R, 0, 0, 0x800, 0);
}

void SlotPlayer::AdvanceMonkeyWaitRightStep(s32 horizontalDownBits) {
    mMoveSpeed = 0;
    if (horizontalDownBits == 0) {
        return;
    }
    StartMonkeyRightToLeftAnimation();
}

void SlotPlayer::StartMonkeyWaitLeftAnimation() {
    mCurrentFuncStep = SLOT_PLAYER_MONKEY_STEP_WAIT_LEFT;
    StartAnm(PLAYER_ANIMATION_MONKEY_WAIT_L, 0, 0, 0x800, 0);
}

void SlotPlayer::AdvanceMonkeyWaitLeftStep(s32 horizontalDownBits) {
    mMoveSpeed = 0;
    if (horizontalDownBits == 0) {
        return;
    }
    StartMonkeyLeftToRightAnimation();
}

void SlotPlayer::RefreshMonkeyMoveSpeed() {
    if (IsRunKeyDown() != 0) {
        mMoveSpeed = gSideSigns[mFacing] * 0x1200;
        mTargetSpeed = mMoveSpeed;
        SetAnimationSpeed(0x1800);
    } else {
        mMoveSpeed = gSideSigns[mFacing] * 0xe00;
        mTargetSpeed = mMoveSpeed;
        SetAnimationSpeed(0x1000);
    }
}

void SlotPlayer::StartMonkeyRightToLeftAnimation() {
    mCurrentFuncStep = SLOT_PLAYER_MONKEY_STEP_RIGHT_TO_LEFT;
    StartAnm(PLAYER_ANIMATION_MONKEY_R_TO_L, 0, 0, 0x1000, 0);
    RefreshMonkeyMoveSpeed();
    StartSoundStacked(2, &mPos);
}

void SlotPlayer::AdvanceMonkeyRightToLeftStep(s32 horizontalDownBits) {
    RefreshMonkeyMoveSpeed();
    if (IsAnimationAtEnd() == 0) {
        return;
    }
    if (horizontalDownBits != 0) {
        StartMonkeyLeftToRightAnimation();
    } else {
        StartMonkeyWaitLeftAnimation();
    }
}

void SlotPlayer::StartMonkeyLeftToRightAnimation() {
    mCurrentFuncStep = SLOT_PLAYER_MONKEY_STEP_LEFT_TO_RIGHT;
    StartAnm(PLAYER_ANIMATION_MONKEY_L_TO_R, 0, 0, 0x1000, 0);
    RefreshMonkeyMoveSpeed();
    StartSoundStacked(2, &mPos);
}

void SlotPlayer::AdvanceMonkeyLeftToRightStep(s32 horizontalDownBits) {
    RefreshMonkeyMoveSpeed();
    if (IsAnimationAtEnd() == 0) {
        return;
    }
    if (horizontalDownBits != 0) {
        StartMonkeyRightToLeftAnimation();
    } else {
        StartMonkeyWaitRightAnimation();
    }
}

BOOL SlotPlayer::AdvanceMonkey(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mActionFlags |= (PLAYER_FLAG_CONTROL_LOCKED | PLAYER_FLAG_SKIP_GRAVITY | PLAYER_FLAG_IN_MONKEY);
            mStatusFlags |= PLAYER_FLAG_NO_JUMP_OR_SWIM;
            mVelocity.y = 0;
            mVerticalAcceleration = 0;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            StartMonkeyStartAnimation();
            break;
        case -1:
            mActionFlags &= ~(PLAYER_FLAG_CONTROL_LOCKED | PLAYER_FLAG_SKIP_GRAVITY | PLAYER_FLAG_IN_MONKEY);
            mStatusFlags &= ~PLAYER_FLAG_NO_JUMP_OR_SWIM;
            break;
        default:
            if ((mContactFlags & 0x40000) == 0 || IsDownKeyDown() != 0) {
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_FALL23), 0);
                return TRUE;
            }
            ApproachFacingAngle(0);
            s32 horizontalDownBits = mDownBits & (SLOT_PLAYER_STATE_KEY_LEFT | SLOT_PLAYER_STATE_KEY_RIGHT);
            if (horizontalDownBits == 0) {
                mMoveSpeed = 0;
                mTargetSpeed = 0;
            }
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_MONKEY_STEP_START:
                    AdvanceMonkeyStartStep(horizontalDownBits);
                    break;
                case SLOT_PLAYER_MONKEY_STEP_WAIT_RIGHT:
                    AdvanceMonkeyWaitRightStep(horizontalDownBits);
                    break;
                case SLOT_PLAYER_MONKEY_STEP_WAIT_LEFT:
                    AdvanceMonkeyWaitLeftStep(horizontalDownBits);
                    break;
                case SLOT_PLAYER_MONKEY_STEP_RIGHT_TO_LEFT:
                    AdvanceMonkeyRightToLeftStep(horizontalDownBits);
                    break;
                case SLOT_PLAYER_MONKEY_STEP_LEFT_TO_RIGHT:
                    AdvanceMonkeyLeftToRightStep(horizontalDownBits);
                    break;
            }
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

void SlotPlayer::StartSoundAtFrameZeroAndTen() {
    if (DoesAnimationReachFrame(0) != 0 || DoesAnimationReachFrame(10) != 0) {
        StartSoundStacked(0, &mPos);
    }
}

void SlotPlayer::StartTreeStartAnimationAndFlag() {
    mCurrentFuncStep = SLOT_PLAYER_TREE_STEP_START;
    StartAnm(PLAYER_ANIMATION_TREE_START, 0, 0, 0x800, 0);
    mActionFlags |= PLAYER_FLAG_FACING_LOCKED;
}

void SlotPlayer::AdvanceTreeStartUntilAnimationEnd() {
    if (IsAnimationAtEnd() == 0) {
        return;
    }
    StartTreeWaitOrRopeSwing();
}

void SlotPlayer::StartTreeWaitOrRopeSwing() {
    mCurrentFuncStep = SLOT_PLAYER_TREE_STEP_WAIT;
    if (mLineKind == 1) {
        StartAnm(PLAYER_ANIMATION_ROPE_SWING, 1, 0, 0, 0);
    } else {
        StartAnm(PLAYER_ANIMATION_TREE_WAIT, 1, 0, 0x800, 0);
        mActionFlags &= ~PLAYER_FLAG_FACING_LOCKED;
    }
    mUnk_b14 = 0;
}

BOOL SlotPlayer::AdvanceTreeOrRopeWaitStep() {
    if ((mLineEndBits & 4) == 0) {
        if (IsOnlyUpKeyDown() != 0) {
            if ((mLineAdvanceResult & 5) == 0) {
                StartTreeClimbUpAnimation();
            }
        } else if (IsOnlyDownKeyDown() != 0) {
            if ((mLineAdvanceResult & 8) == 0) {
                StartTreeClimbDownAnimation();
            }
        }
        if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 && GetHorizontalDownBits() != 0) {
            SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_GROUND_MOVE40), 0);
            return TRUE;
        }
    }
    if (mLineKind == 1) {
        SetAnimationFrame((mSignedLineValue >> 9) & 0x7f);
    }
    return FALSE;
}

void SlotPlayer::StartTreeClimbUpAnimation() {
    mCurrentFuncStep = SLOT_PLAYER_TREE_STEP_CLIMB_UP;
    StartAnm(PLAYER_ANIMATION_TREE_CLIMB, 0, 0, 0x1800, 0);
    mUnk_b14 = 0x1000;
}

void SlotPlayer::AdvanceTreeOrRopeClimbUpStep() {
    if ((mLineEndBits & 4) != 0) {
        StartTreeWaitOrRopeSwing();
        return;
    }
    StartSoundAtFrameZeroAndTen();
    if (IsRunKeyDown() != 0) {
        mUnk_b14 = 0x1800;
        SetAnimationSpeed(0x1e00);
    } else {
        mUnk_b14 = 0x1000;
        SetAnimationSpeed(0x1800);
    }
    if (IsOnlyDownKeyDown() != 0) {
        StartTreeClimbDownAnimation();
        return;
    }
    if ((mLineAdvanceResult & 5) != 0 || IsOnlyUpKeyDown() == 0) {
        StartTreeWaitOrRopeSwing();
    }
}

void SlotPlayer::StartTreeClimbDownAnimation() {
    mCurrentFuncStep = SLOT_PLAYER_TREE_STEP_CLIMB_DOWN;
    StartAnm(PLAYER_ANIMATION_TREE_CLIMB, 0, 0, -0x1800, 0);
    mUnk_b14 = -0x1000;
}

BOOL SlotPlayer::AdvanceTreeOrRopeClimbDownStep() {
    if ((mLineEndBits & 4) != 0) {
        StartTreeWaitOrRopeSwing();
    } else {
        StartSoundAtFrameZeroAndTen();
        if (IsRunKeyDown() != 0) {
            mUnk_b14 = -0x1800;
            SetAnimationSpeed(-0x1e00);
        } else {
            mUnk_b14 = -0x1000;
            SetAnimationSpeed(-0x1800);
        }
        if (IsOnlyUpKeyDown() != 0) {
            StartTreeClimbUpAnimation();
        } else if ((mLineAdvanceResult & 8) != 0 || IsOnlyDownKeyDown() == 0) {
            StartTreeWaitOrRopeSwing();
        }
    }
    return FALSE;
}

BOOL SlotPlayer::AdvanceRotationToFacingLimit() {
    if (mFacing == FACING_LEFT) {
        mRotation.mAngleY += 0x800;
        s16 upperRotationLimit = gFacingRotationAngles[0];
        if (mRotation.mAngleY >= upperRotationLimit) {
            mRotation.mAngleY = upperRotationLimit;
            return TRUE;
        }
    } else {
        mRotation.mAngleY -= 0x800;
        s16 lowerRotationLimit = gFacingRotationAngles[1];
        if (mRotation.mAngleY <= lowerRotationLimit) {
            mRotation.mAngleY = lowerRotationLimit;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::AdvanceTreeOrRopeClimb(s32 funcArgument) {
    Line *holderRecord = mLineRider.mLine;
    mLineEndBits = 0;
    mLineKind = 0;
    mSignedLineValue = 0;
    if (holderRecord != NULL) {
        mLineEndBits = holderRecord->mEndBits;
        mLineKind = holderRecord->mUnk_25;
        if (mFacing == FACING_LEFT) {
            mRotation.mAngleX = -mLineRider.GetLineAngle();
            mSignedLineValue = -holderRecord->mUnk_1e;
        } else {
            mRotation.mAngleX = mLineRider.GetLineAngle();
            mSignedLineValue = holderRecord->mUnk_1e;
        }
    }
    switch (mCurrentFuncStep) {
        case 0:
            if (funcArgument != 0) {
                StartTreeWaitOrRopeSwing();
            } else {
                StartTreeStartAnimationAndFlag();
            }
            mActionFlags |= PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags |= PLAYER_FLAG_SKIP_GRAVITY;
            mVelocity.y = 0;
            mVerticalAcceleration = 0;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            mUnk_b14 = 0;
            mIsRidingLine = 1;
            mLineAdvanceResult = 0;
            if (mLineKind != 1) {
                mFacing ^= 1;
            } else {
                mRotation.mAngleY = gFacingRotationAngles[mFacing];
                mActionFlags |= PLAYER_FLAG_FACING_LOCKED;
            }
            mViewCenterKind = SLOT_PLAYER_VIEW_APPROACH_PLAYER_XY_FAST;
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_CONTROL_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_FACING_LOCKED;
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            if (mIsRidingLine != 0) {
                mLineRider.RemoveFromLine();
                mGateTimer = 0;
            }
            if (mLineKind != 1) {
                mFacing ^= 1;
            }
            mRotation.mAngleX = 0;
            break;
        default:
            if ((mLineAdvanceResult & 2) != 0) {
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_FALL22), 0);
                return TRUE;
            }
            if (mCurrentFuncStep != SLOT_PLAYER_TREE_STEP_START && mLineKind == 0) {
                AdvanceRotationToFacingLimit();
            }
            if (IsJumpKeyPressed() != 0) {
                if ((mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0) {
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_FALL24), 0);
                    return TRUE;
                }
                JumpStartParams fallArgument;
                fallArgument.mJumpSpeed = 0;
                if (mLineKind == 1) {
                    s32 leapSpeed = (s32) (((s64) (*(Vector *) (s32) &mMoveDelta).x * 0x1800 + 0x800) >> 12);
                    if (IsLeftKeyDown() != 0) {
                        leapSpeed -= 0x1800;
                    } else if (IsRightKeyDown() != 0) {
                        leapSpeed += 0x1800;
                    }
                    if (leapSpeed < 0) {
                        if (leapSpeed < -0x4000) {
                            leapSpeed = -0x4000;
                        } else if (leapSpeed > -0x800) {
                            leapSpeed = -0x800;
                        }
                    } else if (leapSpeed > 0) {
                        if (leapSpeed > 0x4000) {
                            leapSpeed = 0x4000;
                        } else if (leapSpeed < 0x800) {
                            leapSpeed = 0x800;
                        }
                    } else {
                        leapSpeed = mPowerRecord->mNoRunSpeed * gSideSigns[mFacing];
                    }
                    mMoveSpeed = leapSpeed;
                    fallArgument.mJumpSpeed = 0x2000;
                    mNoGravityTimer = SLOT_PLAYER_NO_GRAVITY_FRAMES;
                    if (leapSpeed * gSideSigns[mFacing] < 0) {
                        mFacing ^= 1;
                    }
                } else {
                    fallArgument.mJumpSpeed = 0x3800;
                    s32 horizontalBits = GetHorizontalDownBits();
                    if (horizontalBits != 0) {
                        mFacing = gFacingByHorizontalBits[horizontalBits];
                        mMoveSpeed = mPowerRecord->mNoRunSpeed * gSideSigns[mFacing];
                    } else {
                        mMoveSpeed = mPowerRecord->mNoRunSpeed * gSideSigns[mFacing];
                    }
                    mFacing ^= 1;
                    mRotation.mAngleY = gFacingRotationAngles[mFacing];
                }
                fallArgument.mWithSound = 1;
                fallArgument.mRefreshChain = 1;
                fallArgument.mForceSpeed = 1;
                SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_FALL4), (s32) &fallArgument);
                return TRUE;
            }
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_TREE_STEP_START:
                    AdvanceTreeStartUntilAnimationEnd();
                    break;
                case SLOT_PLAYER_TREE_STEP_WAIT:
                    if (AdvanceTreeOrRopeWaitStep() != 0) {
                        return TRUE;
                    }
                    break;
                case SLOT_PLAYER_TREE_STEP_CLIMB_UP:
                    AdvanceTreeOrRopeClimbUpStep();
                    break;
                case SLOT_PLAYER_TREE_STEP_CLIMB_DOWN:
                    if (AdvanceTreeOrRopeClimbDownStep() != 0) {
                        return TRUE;
                    }
                    break;
            }
            mLineAdvanceResult = mLineRider.AdvanceAlongLine(mUnk_b14);
            AdvanceAnimation();
            break;
    }
    return TRUE;
}

static inline BOOL IsInvincibleForGiantContact(SlotPlayer *slotPlayer) {
    return gInvincibleTimers[slotPlayer->mOwnerSlot] != 0;
}

static inline BOOL IsSameValueForGiantContact(s32 value, s32 expected) {
    return value == expected;
}

void SlotPlayer::StartTreeStartWithGravity() {
    mCurrentFuncStep = SLOT_PLAYER_TREE_STEP_START;
    mVerticalAcceleration = *mVerticalAccelerationTable;
    mVerticalTarget = 0;
    StartAnm(PLAYER_ANIMATION_TREE_START, 0, 0, 0x800, 0);
}

void SlotPlayer::AdvanceTreeStartStep() {
    if (IsAnimationAtEnd() == 0) {
        return;
    }
    StartTreeWaitStep();
}

void SlotPlayer::StartTreeWaitStep() {
    mCurrentFuncStep = SLOT_PLAYER_TREE_STEP_WAIT;
    mVerticalAcceleration = *mVerticalAccelerationTable;
    mVerticalTarget = 0;
}

void SlotPlayer::AdvanceTreeWaitStep() {
    if (IsDownKeyDown() != 0) {
        StartTreeClimbDownStep();
        return;
    }
    if (IsUpKeyDown() == 0) {
        return;
    }
    StartTreeClimbUpStep();
}

void SlotPlayer::StartTreeClimbUpStep() {
    mCurrentFuncStep = SLOT_PLAYER_TREE_STEP_CLIMB_UP;
    mVerticalTarget = 0x1000;
}

void SlotPlayer::AdvanceTreeClimbUpStep() {
    if (DoesAnimationReachFrame(0) != 0) {
        StartSoundStacked(0x160, &mPos);
    }
    if (IsRunKeyDown() != 0) {
        mVerticalTarget = 0x1800;
    } else {
        mVerticalTarget = 0x1000;
    }
    if (IsDownKeyDown() != 0) {
        StartTreeClimbDownStep();
        return;
    }
    if (IsUpKeyDown() != 0) {
        return;
    }
    StartTreeWaitStep();
}

void SlotPlayer::StartTreeClimbDownStep() {
    mCurrentFuncStep = SLOT_PLAYER_TREE_STEP_CLIMB_DOWN;
    mVerticalTarget = -0x2000;
}

void SlotPlayer::AdvanceTreeClimbDownStep() {
    if (IsUpKeyDown() != 0) {
        StartTreeClimbUpStep();
        return;
    }
    if (mVelocity.y != 0) {
        return;
    }
    StartTreeWaitStep();
}

BOOL SlotPlayer::AdvanceFacingAngleToOpposite() {
    u8 facingIndex = mFacing;
    s16 previousAngle = mRotation.mAngleY;
    if (facingIndex == 1) {
        s16 targetAngle = ComputeFacingAngle(0);
        mRotation.mAngleY = mRotation.mAngleY - 0x2000;
        if (previousAngle >= targetAngle && mRotation.mAngleY <= targetAngle) {
            mRotation.mAngleY = targetAngle;
            return TRUE;
        }
    } else {
        s16 targetAngle = ComputeFacingAngle(1);
        mRotation.mAngleY = mRotation.mAngleY + 0x2000;
        if (previousAngle <= targetAngle && mRotation.mAngleY >= targetAngle) {
            mRotation.mAngleY = targetAngle;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::AdvanceTreeClimb(s32 funcArgument) {
    switch (mCurrentFuncStep) {
        case 0:
            mRotation.mAngleY = ComputeFacingAngle(mFacing);
            mFacing = mFacing ^ 1;
            mUnk_b14 = (mPos.x & 0xffff0000) + 0x8000;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mMoveSpeed = 0;
            mTargetSpeed = 0;
            StartTreeStartWithGravity();
            mActionFlags |= (PLAYER_FLAG_SKIP_GRAVITY | PLAYER_FLAG_KEEP_POS_Z | PLAYER_FLAG_SKIP_VERTICAL_TARGET);
            mKind = SLOT_PLAYER_KIND_TREE_CLIMB;
            SetTargetSpeedFunc(0);
            break;
        case -1:
            mActionFlags &= ~PLAYER_FLAG_SKIP_GRAVITY;
            mActionFlags &= ~PLAYER_FLAG_KEEP_POS_Z;
            mActionFlags &= ~PLAYER_FLAG_SKIP_VERTICAL_TARGET;
            mTreeClimbEndTimer = SLOT_PLAYER_TREE_CLIMB_END_FRAMES;
            break;
        default: {
            u32 contactFlags = mContactFlags;
            if ((contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                mRotation.mAngleY = ComputeFacingAngle(mFacing);
                SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_GROUND_MOVE4), 0);
                return TRUE;
            }
            if ((contactFlags & 0x10000000) == 0) {
                mRotation.mAngleY = ComputeFacingAngle(mFacing);
                SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_FALL5), 0);
                return TRUE;
            }
            if (IsJumpKeyPressed() != 0) {
                JumpStartParams jumpStartParams;
                mRotation.mAngleY = ComputeFacingAngle(mFacing);
                jumpStartParams.mJumpSpeed = 0;
                jumpStartParams.mForceSpeed = 0;
                jumpStartParams.mWithSound = 1;
                jumpStartParams.mRefreshChain = 1;
                SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_FALL3), (s32) &jumpStartParams);
                mMoveSpeed = mPowerRecord->mNoRunSpeed * gSideSigns[mFacing];
                return TRUE;
            }
            mPos.x = mUnk_b14;
            if (mVelocity.y < 0) {
                StartSoundUnlessRunning(0x15f, &mPos);
            }
            if (mCurrentFuncStep != SLOT_PLAYER_TREE_STEP_START) {
                AdvanceFacingAngleToOpposite();
                if (mVelocity.y < 0) {
                    StartAnm(PLAYER_ANIMATION_TREE_POSE, 1, 0, 0x800, 0);
                } else if (mVelocity.y > 0) {
                    StartAnm(PLAYER_ANIMATION_TREE_CLIMB, 0, 0, 0x1000, 0);
                    if (IsRunKeyDown() != 0) {
                        SetAnimationSpeed(0x1e00);
                    } else {
                        SetAnimationSpeed(0x1800);
                    }
                } else {
                    StartAnm(PLAYER_ANIMATION_TREE_WAIT, 1, 0, 0x800, 0);
                }
            }
            switch (mCurrentFuncStep) {
                case SLOT_PLAYER_TREE_STEP_START:
                    AdvanceTreeStartStep();
                    break;
                case SLOT_PLAYER_TREE_STEP_WAIT:
                    AdvanceTreeWaitStep();
                    break;
                case SLOT_PLAYER_TREE_STEP_CLIMB_UP:
                    AdvanceTreeClimbUpStep();
                    break;
                case SLOT_PLAYER_TREE_STEP_CLIMB_DOWN:
                    AdvanceTreeClimbDownStep();
                    break;
            }
            AdvanceAnimation();
            break;
        }
    }
    return TRUE;
}

void CreateEmittersAtThis(Vector &pos) {
    CreateEmitterAt(0x5c, &pos);
    CreateEmitterAt(0x5d, &pos);
}

s32 SlotPlayer::ComputeContactSide(SlotPlayer *other) {
    Vector *thisPos = &mPos;
    Vector *otherPos = &other->mPos;
    s32 otherVerticalPosition = otherPos->y;
    s32 thisVerticalPosition = thisPos->y;
    if (thisVerticalPosition != otherVerticalPosition && gContactHalfOverlapRow < gContactHalfOverlapRowLimit) {
        if (thisVerticalPosition < otherVerticalPosition) {
            return SLOT_PLAYER_CONTACT_SIDE_Y_LESS;
        }
        return SLOT_PLAYER_CONTACT_SIDE_Y_GREATER;
    }
    if (thisPos->x < otherPos->x) {
        return SLOT_PLAYER_CONTACT_SIDE_X_LESS;
    }
    return SLOT_PLAYER_CONTACT_SIDE_X_NOT_LESS;
}

void SlotPlayer::StartJumpAfterContact(s32 *speedPtr) {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0) {
        return;
    }
    if (speedPtr != NULL) {
        s32 speed = *speedPtr;
        if (speed > 0x4000) {
            speed = 0x4000;
        }
        TryAddPosY(speed);
    }
    mJumpStage = SLOT_PLAYER_JUMP_STAGE_FIRST;
    mJumpKind = SLOT_PLAYER_JUMP_KIND_AFTER_CONTACT;
    if (TryJumpWithSpeedKeepingShell(ComputeContactJumpSpeed(), 8, 1, 0, 0) == 0) {
        return;
    }
    StartSoundStacked(0x6e, &mPos);
}

void SlotPlayer::ShoveWithSpeedX(s32 *speedPtr, s32 shoveArgument, s32 createEmitters) {
    PlaneVector record(*speedPtr, ScaleForTinyPower(0x3000));
    TryKnockBackHeavy(&record, shoveArgument);
    if (createEmitters != 0) {
        CreateEmittersAtThis(gContactPosition);
    }
}

void SlotPlayer::ShoveBothOpposite(SlotPlayer *other, s32 *colliderEntryPtr) {
    s32 speed;
    if (*colliderEntryPtr < 0) {
        speed = 0x2000;
    } else {
        speed = -0x2000;
    }
    other->ShoveWithSpeedX(&speed, 0, 1);
    speed = speed * 0xffffffff;
    ShoveWithSpeedX(&speed, 0, 0);
}

void SlotPlayer::ShoveSameSign(s32 *colliderEntryPtr, s32 shoveArgument) {
    s32 speed = *colliderEntryPtr < 0 ? -0x2000 : 0x2000;
    ShoveWithSpeedX(&speed, shoveArgument, 1);
}

void SlotPlayer::ShoveOppositeSign(s32 *colliderEntryPtr, s32 shoveArgument) {
    s32 speed = *colliderEntryPtr < 0 ? 0x2000 : -0x2000;
    ShoveWithSpeedX(&speed, shoveArgument, 1);
}

void SlotPlayer::ShoveOtherAndStartOwnJump(SlotPlayer *other, s32 *colliderEntryPtr) {
    if (GetBlueShellSlideKind(other) == 1) {
        s32 speed;
        if (*colliderEntryPtr < 0) {
            speed = 0x2c00;
        } else {
            speed = -0x2c00;
        }
        other->TryApplyBlueShellSlideSpeed(speed, 1);
    } else {
        other->ShoveOppositeSign(colliderEntryPtr, 0);
    }
    StartJumpAfterContact(NULL);
}

void SlotPlayer::ShoveSelfAndStartOtherJump(SlotPlayer *other, s32 *colliderEntryPtr) {
    if (GetBlueShellSlideKind(this) == 1) {
        s32 speed;
        if (*colliderEntryPtr < 0) {
            speed = -0x2c00;
        } else {
            speed = 0x2c00;
        }
        TryApplyBlueShellSlideSpeed(speed, 1);
    } else {
        ShoveSameSign(colliderEntryPtr, 0);
    }
    other->StartJumpAfterContact(NULL);
}

void SlotPlayer::ShoveSelfUnlessOtherSlides(SlotPlayer *other, s32 *colliderEntryPtr) {
    s32 speed;
    if (*colliderEntryPtr < 0) {
        speed = 0x2c00;
    } else {
        speed = -0x2c00;
    }
    if (other->TryApplyBlueShellSlideSpeed(speed, 0) != 0) {
        return;
    }
    if (*colliderEntryPtr < 0) {
        speed = -0x2000;
    } else {
        speed = 0x2000;
    }
    ShoveWithSpeedX(&speed, 0, 1);
}

void SlotPlayer::ShoveOtherUnlessSelfSlides(SlotPlayer *other, s32 *colliderEntryPtr) {
    s32 speed;
    if (*colliderEntryPtr < 0) {
        speed = -0x2c00;
    } else {
        speed = 0x2c00;
    }
    if (TryApplyBlueShellSlideSpeed(speed, 0) != 0) {
        return;
    }
    if (*colliderEntryPtr < 0) {
        speed = 0x2000;
    } else {
        speed = -0x2000;
    }
    other->ShoveWithSpeedX(&speed, 0, 1);
}

void SlotPlayer::DamageOtherAndReverseSpeed(SlotPlayer *other, s32 unusedShoveSpeed) {
    other->TryTakeDamage(this, 0x2000, 0x4000, 1);
    mMoveSpeed = -mMoveSpeed;
    mTargetSpeed = -mTargetSpeed;
    mVelocity.y = 0x3000;
    mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
}

BOOL SlotPlayer::IsDiveState() {
    u32 stateFlags = mMotionFlags;
    if ((stateFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
        return TRUE;
    }
    BOOL bothBitsSet;
    if ((stateFlags & PLAYER_FLAG_SPIN_JUMP) != 0 && (mActionFlags & PLAYER_FLAG_SPIN_JUMP_DIVING) != 0) {
        bothBitsSet = TRUE;
    } else {
        bothBitsSet = FALSE;
    }
    return bothBitsSet != 0;
}

BOOL SlotPlayer::ResolveContactWhenGiant(SlotPlayer *other, s32 *colliderEntryPtr) {
    if (!IsSameValueForGiantContact(other->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        if (IsInvincibleForGiantContact(other)) {
            other->ShoveOppositeSign(colliderEntryPtr, 0);
        } else {
            other->TryTakeDamage(this, 0, 0x4000, 0);
        }
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayer::TryResolveContactByInvincibility(SlotPlayer *other, s32 *colliderEntryPtr) {
    if (IsInvincibleForGiantContact(this)) {
        if (IsSameValueForGiantContact(other->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            ShoveSameSign(colliderEntryPtr, 0);
            return TRUE;
        }
        if (IsInvincibleForGiantContact(other)) {
            ShoveBothOpposite(other, colliderEntryPtr);
            return TRUE;
        }
        other->TryTakeDamage(this, 0, 0x4000, 0);
        return TRUE;
    }
    if (!IsInvincibleForGiantContact(other)) {
        return FALSE;
    }
    this->TryTakeDamage(other, 0, 0x4000, 0);
    return TRUE;
}

BOOL SlotPlayer::ResolveContactWhenTiny(SlotPlayer *other, s32 *colliderEntryPtr) {
    if (TryResolveContactByInvincibility(other, colliderEntryPtr) != 0) {
        return TRUE;
    }
    switch (other->mPower) {
        case SLOT_PLAYER_STATE_POWER_TINY:
            switch (gContactSide) {
                case SLOT_PLAYER_CONTACT_SIDE_Y_GREATER:
                    if (IsDiveState() != 0) {
                        other->TryTakeDamage(this, 0, 0x4000, 0);
                        return TRUE;
                    }
                    break;
                case SLOT_PLAYER_CONTACT_SIDE_Y_LESS:
                    if (other->IsDiveState() != 0) {
                        this->TryTakeDamage(other, 0, 0x4000, 0);
                        return TRUE;
                    }
                    break;
            }
            break;
        case SLOT_PLAYER_STATE_POWER_GIANT:
            this->TryTakeDamage(other, 0, 0x4000, 0);
            return TRUE;
        default:
            switch (gContactSide) {
                case SLOT_PLAYER_CONTACT_SIDE_Y_GREATER:
                    if (IsDiveState() != 0) {
                        other->ShoveOppositeSign(colliderEntryPtr, 1);
                        return TRUE;
                    }
                    StartJumpAfterContact(NULL);
                    return TRUE;
                case SLOT_PLAYER_CONTACT_SIDE_Y_LESS:
                    if (other->IsDiveState() != 0) {
                        this->TryTakeDamage(other, 0, 0x4000, 0);
                        return TRUE;
                    }
                    break;
            }
            s32 slideKind = GetBlueShellSlideKind(other);
            if (slideKind != 1 && slideKind == 2) {
                s32 shoveSpeed;
                if (*colliderEntryPtr < 0) {
                    shoveSpeed = -0x2c00;
                } else {
                    shoveSpeed = 0x2c00;
                }
                other->DamageOtherAndReverseSpeed(this, shoveSpeed);
            } else {
                ShoveSelfUnlessOtherSlides(other, colliderEntryPtr);
            }
            return TRUE;
    }
    return FALSE;
}

static inline BOOL IsInvincibleForRegularContact(SlotPlayer *slotPlayer) {
    return gInvincibleTimers[slotPlayer->mOwnerSlot] != 0;
}

BOOL SlotPlayer::ResolveContactWhenRegular(SlotPlayer *other, s32 *colliderEntryPtr) {
    if (TryResolveContactByInvincibility(other, colliderEntryPtr) != 0) {
        return TRUE;
    }
    switch (other->mPower) {
        case SLOT_PLAYER_STATE_POWER_TINY: {  // PORT: braces, a jump may not skip an initializer
            if (IsInvincibleForRegularContact(other)) {
                this->TryTakeDamage(other, 0, 0x4000, 0);
                return TRUE;
            }
            switch (gContactSide) {
                case SLOT_PLAYER_CONTACT_SIDE_Y_LESS:
                    if (other->IsDiveState() != 0) {
                        ShoveSameSign(colliderEntryPtr, 1);
                        return TRUE;
                    }
                    other->StartJumpAfterContact(NULL);
                    return TRUE;
                case SLOT_PLAYER_CONTACT_SIDE_Y_GREATER:
                    if (IsDiveState() != 0) {
                        other->TryTakeDamage(this, 0, 0x4000, 0);
                        return TRUE;
                    }
                    break;
            }
            s32 slideKind = GetBlueShellSlideKind(this);
            if (slideKind != 1 && slideKind == 2) {
                s32 shoveSpeedFirst;
                if (*colliderEntryPtr < 0) {
                    shoveSpeedFirst = 0x2c00;
                } else {
                    shoveSpeedFirst = -0x2c00;
                }
                DamageOtherAndReverseSpeed(other, shoveSpeedFirst);
            } else {
                ShoveOtherUnlessSelfSlides(other, colliderEntryPtr);
            }
            return TRUE;
        }
        case SLOT_PLAYER_STATE_POWER_GIANT:
            this->TryTakeDamage(other, 0, 0x4000, 0);
            return TRUE;
        default:
            if (IsInvincibleForRegularContact(other)) {
                this->TryTakeDamage(other, 0, 0x4000, 0);
                return TRUE;
            }
            switch (gContactSide) {
                case SLOT_PLAYER_CONTACT_SIDE_Y_LESS:
                    if (other->IsDiveState() != 0) {
                        ShoveSameSign(colliderEntryPtr, 1);
                        return TRUE;
                    }
                    switch (GetBlueShellSlideKind(this)) {
                        case 1:
                        case 2:
                            ShoveSelfAndStartOtherJump(other, colliderEntryPtr);
                            return TRUE;
                    }
                    switch (GetBlueShellSlideKind(other)) {
                        case 2: {
                            s32 shoveSpeedSecond;
                            if (*colliderEntryPtr < 0) {
                                shoveSpeedSecond = -0x2c00;
                            } else {
                                shoveSpeedSecond = 0x2c00;
                            }
                            other->DamageOtherAndReverseSpeed(this, shoveSpeedSecond);
                            return TRUE;
                        }
                        case 1:
                            ShoveSelfUnlessOtherSlides(other, colliderEntryPtr);
                            return TRUE;
                    }
                    break;
                case SLOT_PLAYER_CONTACT_SIDE_Y_GREATER:
                    if (IsDiveState() != 0) {
                        other->ShoveOppositeSign(colliderEntryPtr, 1);
                        return TRUE;
                    }
                    switch (GetBlueShellSlideKind(this)) {
                        case 2:
                            if (GetBlueShellSlideKind(other) != 0) {
                                ShoveOtherAndStartOwnJump(other, colliderEntryPtr);
                            } else {
                                s32 shoveSpeedThird;
                                if (*colliderEntryPtr < 0) {
                                    shoveSpeedThird = 0x2c00;
                                } else {
                                    shoveSpeedThird = -0x2c00;
                                }
                                DamageOtherAndReverseSpeed(other, shoveSpeedThird);
                            }
                            return TRUE;
                        case 1:
                            switch (GetBlueShellSlideKind(other)) {
                                case 1:
                                case 2:
                                    ShoveOtherAndStartOwnJump(other, colliderEntryPtr);
                                    break;
                                default:
                                    other->ShoveOppositeSign(colliderEntryPtr, 0);
                                    break;
                            }
                            return TRUE;
                        default:
                            switch (GetBlueShellSlideKind(other)) {
                                case 1:
                                case 2:
                                    ShoveOtherAndStartOwnJump(other, colliderEntryPtr);
                                    return TRUE;
                            }
                            break;
                    }
                    break;
                default:
                    switch (GetBlueShellSlideKind(this)) {
                        case 2:
                            switch (GetBlueShellSlideKind(other)) {
                                case 1:
                                case 2:
                                    ShoveBothOpposite(other, colliderEntryPtr);
                                    return TRUE;
                                default: {
                                    s32 shoveSpeedFourth;
                                    if (*colliderEntryPtr < 0) {
                                        shoveSpeedFourth = 0x2c00;
                                    } else {
                                        shoveSpeedFourth = -0x2c00;
                                    }
                                    DamageOtherAndReverseSpeed(other, shoveSpeedFourth);
                                    return TRUE;
                                }
                            }
                        case 1:
                            switch (GetBlueShellSlideKind(other)) {
                                case 1:
                                case 2:
                                    ShoveBothOpposite(other, colliderEntryPtr);
                                    return TRUE;
                                default:
                                    ShoveOtherUnlessSelfSlides(other, colliderEntryPtr);
                                    return TRUE;
                            }
                        default:
                            switch (GetBlueShellSlideKind(other)) {
                                case 2: {
                                    s32 shoveSpeedFifth;
                                    if (*colliderEntryPtr < 0) {
                                        shoveSpeedFifth = -0x2c00;
                                    } else {
                                        shoveSpeedFifth = 0x2c00;
                                    }
                                    other->DamageOtherAndReverseSpeed(this, shoveSpeedFifth);
                                    return TRUE;
                                }
                                case 1:
                                    ShoveSelfUnlessOtherSlides(other, colliderEntryPtr);
                                    return TRUE;
                            }
                            break;
                    }
                    break;
            }
            break;
    }
    return FALSE;
}

static inline BOOL IsInvincibleForPowerContact(SlotPlayer *slotPlayer) {
    return gInvincibleTimers[slotPlayer->mOwnerSlot] != 0;
}

BOOL SlotPlayer::ResolveContactByPower(SlotPlayer *other, s32 *colliderEntryPtr) {
    PlaneVector unusedPlaneVector;
    if (IsInvincibleForPowerContact(this) && IsInvincibleForPowerContact(other)) {
        ShoveBothOpposite(other, colliderEntryPtr);
        return TRUE;
    }
    switch (mPower) {
        case SLOT_PLAYER_STATE_POWER_TINY:
            return ResolveContactWhenTiny(other, colliderEntryPtr);
        case SLOT_PLAYER_STATE_POWER_GIANT:
            return ResolveContactWhenGiant(other, colliderEntryPtr);
        default:
            return ResolveContactWhenRegular(other, colliderEntryPtr);
    }
}

static inline BOOL IsSameValueForSlotContact(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL HasInvulnerableTimerForContact(SlotPlayer *slotPlayer) {
    return slotPlayer->mInvulnerableTimer != 0 || slotPlayer->mSecondInvulnerableTimer != 0;
}

static inline BOOL IsInvincibleForSlotContact(SlotPlayer *slotPlayer) {
    return gInvincibleTimers[slotPlayer->mOwnerSlot] != 0;
}

void SlotPlayer::ResolveSlotObjectContact(Collider *self, Collider *otherCollider) {
    SlotPlayer *firstObject = (SlotPlayer *) self->mOwner;
    SlotPlayer *secondObject = (SlotPlayer *) otherCollider->mOwner;
    if (!IsSameValueForSlotContact(secondObject->mGroup, 1)) {
        otherCollider->mContactSlot = firstObject->mOwnerSlot;
    }
    if (firstObject->mOwnerSlot != 0) {
        return;
    }
    if (!IsSameValueForSlotContact(secondObject->mGroup, 1)) {
        return;
    }
    if (otherCollider->mParams.mCategory != 0) {
        return;
    }
    if (!coop_contact(firstObject, secondObject)) return;  // PORT: coop
    s32 firstHalfOverlapColumn = self->mHalfOverlapColumns[0];
    s32 secondHalfOverlapColumn = otherCollider->mHalfOverlapColumns[0];
    s32 firstHalfOverlapRow = self->mHalfOverlapRows[0];
    s32 secondHalfOverlapRow = otherCollider->mHalfOverlapRows[0];
    Vector *firstVelocity;
    s32 firstMoveSpeed;
    s32 secondMoveSpeed;
    s32 firstKind;
    Vector *secondVelocity;
    PlaneVector knockBackVector;
    PlaneVector *boxCenter = &self->mBoxCenter;
    PlaneVector contactCenter(*boxCenter);
    Vector *firstPos = &firstObject->mPos;
    Vector *secondPos = &secondObject->mPos;
    s32 contactZ = firstObject->mPos.z;
    gContactPosition.x = contactCenter.mX;
    gContactPosition.y = contactCenter.mY;
    gContactPosition.z = contactZ;
    if ((firstObject->mStatusFlags & PLAYER_FLAG_NO_SLOT_CONTACT) != 0 ||
        (secondObject->mStatusFlags & PLAYER_FLAG_NO_SLOT_CONTACT) != 0) {
        return;
    }
    if (!((IsSameValueForSlotContact(firstObject->mKind, 0) ||
           IsSameValueForSlotContact(firstObject->mKind, SLOT_PLAYER_KIND_PUSH) ||
           IsSameValueForSlotContact(firstObject->mKind, SLOT_PLAYER_KIND_TREE_CLIMB)) &&
          (IsSameValueForSlotContact(secondObject->mKind, 0) ||
           IsSameValueForSlotContact(secondObject->mKind, SLOT_PLAYER_KIND_PUSH) ||
           IsSameValueForSlotContact(secondObject->mKind, SLOT_PLAYER_KIND_TREE_CLIMB)))) {
        return;
    }
    if (HasInvulnerableTimerForContact(firstObject) || HasInvulnerableTimerForContact(secondObject)) {
        return;
    }
    gContactHalfOverlapRow = firstHalfOverlapRow < 0 ? -firstHalfOverlapRow : firstHalfOverlapRow;
    if (firstHalfOverlapRow > secondHalfOverlapRow) {
        gContactHalfOverlapRowLimit = MUL_FIXED12_ROUNDED(firstObject->mPowerRecord->mScale, 0x4000);
    } else {
        gContactHalfOverlapRowLimit = MUL_FIXED12_ROUNDED(secondObject->mPowerRecord->mScale, 0x4000);
    }
    gContactSide = firstObject->ComputeContactSide(secondObject);
    if ((u16) (self->mPrevContactCategoryBits & 1) == 0) {
        if (firstObject->ResolveContactByPower(secondObject, &firstHalfOverlapColumn) != 0) {
            return;
        }
    }
    firstVelocity = &firstObject->mVelocity;
    firstKind = firstObject->mKind;
    secondVelocity = &secondObject->mVelocity;
    if (IsSameValueForSlotContact(firstKind, SLOT_PLAYER_KIND_TREE_CLIMB) &&
        IsSameValueForSlotContact(secondObject->mKind, SLOT_PLAYER_KIND_TREE_CLIMB)) {
        if (firstPos->y < secondPos->y) {
            s32 secondVelocityY = secondVelocity->y;
            if (secondVelocityY < 0) {
                s32 firstVelocityY = firstVelocity->y;
                if (firstVelocityY < 0) {
                    if (secondVelocityY < firstVelocityY) {
                        secondVelocity->y = firstVelocityY;
                    }
                } else {
                    secondVelocity->y = 0;
                }
            }
        } else {
            s32 firstVelocityY = firstVelocity->y;
            if (firstVelocityY < 0) {
                s32 secondVelocityY = secondVelocity->y;
                if (secondVelocityY < 0) {
                    if (firstVelocityY < secondVelocityY) {
                        firstVelocity->y = secondVelocityY;
                    }
                } else {
                    firstVelocity->y = 0;
                }
            }
        }
        firstObject->TryAddPosY(firstHalfOverlapRow);
        secondObject->TryAddPosY(secondHalfOverlapRow);
    } else {
        s32 horizontalSpeed;
        switch (gContactSide) {
            case SLOT_PLAYER_CONTACT_SIDE_Y_LESS:
                if (secondVelocity->y < 0) {
                    s32 shoveArgument;
                    if (secondObject->IsDiveState() != 0) {
                        shoveArgument = 1;
                        horizontalSpeed = firstHalfOverlapColumn < 0 ? -0x2000 : 0x2000;
                    } else {
                        shoveArgument = 0;
                        horizontalSpeed = firstHalfOverlapColumn < 0 ? -0x1000 : 0x1000;
                    }
                    if (!(IsSameValueForSlotContact(firstObject->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ||
                          IsInvincibleForSlotContact(firstObject))) {
                        firstObject->ShoveWithSpeedX(&horizontalSpeed, shoveArgument, 1);
                    }
                    if ((secondObject->mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) == 0) {
                        if (secondHalfOverlapRow > 0x4000) {
                            secondHalfOverlapRow = 0x4000;
                        }
                        secondObject->TryAddPosY(secondHalfOverlapRow);
                        secondObject->mJumpStage = SLOT_PLAYER_JUMP_STAGE_FIRST;
                        secondObject->mJumpKind = SLOT_PLAYER_JUMP_KIND_AFTER_CONTACT;
                        if (secondObject->TryJumpWithSpeed(0x3800, 8, 1, 0, 0) != 0) {
                            secondObject->StartSoundStacked(0x6e, &secondObject->mPos);
                        }
                    }
                }
                break;
            case SLOT_PLAYER_CONTACT_SIDE_Y_GREATER:
                if (firstVelocity->y < 0) {
                    s32 shoveArgument;
                    if (firstObject->IsDiveState() != 0) {
                        shoveArgument = 1;
                        horizontalSpeed = firstHalfOverlapColumn < 0 ? 0x2000 : -0x2000;
                    } else {
                        shoveArgument = 0;
                        horizontalSpeed = firstHalfOverlapColumn < 0 ? 0x1000 : -0x1000;
                    }
                    if (!(IsSameValueForSlotContact(secondObject->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ||
                          IsInvincibleForSlotContact(secondObject))) {
                        secondObject->ShoveWithSpeedX(&horizontalSpeed, shoveArgument, 1);
                    }
                    if ((secondObject->mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) == 0) {
                        if (firstHalfOverlapRow > 0x4000) {
                            firstHalfOverlapRow = 0x4000;
                        }
                        firstObject->TryAddPosY(firstHalfOverlapRow);
                        firstObject->mJumpStage = SLOT_PLAYER_JUMP_STAGE_FIRST;
                        firstObject->mJumpKind = SLOT_PLAYER_JUMP_KIND_AFTER_CONTACT;
                        if (firstObject->TryJumpWithSpeed(0x3800, 8, 1, 0, 0) != 0) {
                            firstObject->StartSoundStacked(0x6e, &firstObject->mPos);
                        }
                    }
                }
                break;
            default: {
                firstMoveSpeed = firstObject->mMoveSpeed;
                secondMoveSpeed = secondObject->mMoveSpeed;
                if (firstHalfOverlapColumn < 0) {
                    s32 firstMinusSecondSpeed = firstMoveSpeed - secondMoveSpeed;
                    BOOL isFirstInvincible = IsInvincibleForSlotContact(firstObject);
                    if (!(isFirstInvincible || IsInvincibleForSlotContact(secondObject) ||
                          IsSameValueForSlotContact(firstKind, SLOT_PLAYER_KIND_PUSH) ||
                          IsSameValueForSlotContact(secondObject->mKind, SLOT_PLAYER_KIND_PUSH) ||
                          firstMinusSecondSpeed < 0x4c00)) {
                        knockBackVector.SetXY(-0x2000, 0x3000);
                        firstObject->KnockBackOrNudgeHeavy(&knockBackVector);
                        knockBackVector.mX = 0x2000;
                        secondObject->KnockBackOrNudgeHeavy(&knockBackVector);
                        CreateEmittersAtThis(gContactPosition);
                    } else if (!(isFirstInvincible || IsInvincibleForSlotContact(secondObject) ||
                                 IsSameValueForSlotContact(firstKind, SLOT_PLAYER_KIND_PUSH) ||
                                 IsSameValueForSlotContact(secondObject->mKind, SLOT_PLAYER_KIND_PUSH) ||
                                 firstMinusSecondSpeed <= 0x1800)) {
                        s32 knockBackSpeed = firstMinusSecondSpeed < 0x3e00 ? 0x1800 : 0x2000;
                        horizontalSpeed = knockBackSpeed;
                        knockBackVector.SetXY(-knockBackSpeed, 0x3000);
                        firstObject->KnockBackOrNudgeLight(&knockBackVector);
                        knockBackVector.mX = horizontalSpeed;
                        secondObject->KnockBackOrNudgeLight(&knockBackVector);
                        CreateEmittersAtThis(gContactPosition);
                    } else if (firstMoveSpeed > 0 && secondMoveSpeed > 0) {
                        if (firstObject->mTargetSpeed > 0 && firstMoveSpeed > secondMoveSpeed &&
                            firstMoveSpeed > 0x1800) {
                            firstObject->AcceptSpeedInsideTarget(secondMoveSpeed + 0x100);
                        }
                    } else if (firstMoveSpeed < 0 && secondMoveSpeed < 0) {
                        if (secondObject->mTargetSpeed < 0 && secondMoveSpeed < firstMoveSpeed &&
                            secondMoveSpeed < -0x1800) {
                            secondObject->AcceptSpeedInsideTarget(firstMoveSpeed - 0x100);
                        }
                    } else if (firstMoveSpeed == 0 && secondMoveSpeed < 0) {
                        secondObject->mActionFlags |= 0x10000;
                        if (!IsSameValueForSlotContact(secondObject->mKind, SLOT_PLAYER_KIND_PUSH)) {
                            secondObject->mMoveSpeed = 0;
                        }
                    } else if (secondMoveSpeed == 0 && firstMoveSpeed > 0) {
                        firstObject->mActionFlags |= 0x10000;
                        if (!IsSameValueForSlotContact(firstObject->mKind, SLOT_PLAYER_KIND_PUSH)) {
                            firstObject->mMoveSpeed = 0;
                        }
                    }
                } else if (firstHalfOverlapColumn > 0) {
                    s32 secondMinusFirstSpeed = secondMoveSpeed - firstMoveSpeed;
                    BOOL isFirstInvincible = IsInvincibleForSlotContact(firstObject);
                    if (!(isFirstInvincible || IsInvincibleForSlotContact(secondObject) ||
                          IsSameValueForSlotContact(firstKind, SLOT_PLAYER_KIND_PUSH) ||
                          IsSameValueForSlotContact(secondObject->mKind, SLOT_PLAYER_KIND_PUSH) ||
                          secondMinusFirstSpeed < 0x4c00)) {
                        knockBackVector.SetXY(0x2000, 0x3000);
                        firstObject->KnockBackOrNudgeHeavy(&knockBackVector);
                        knockBackVector.mX = -0x2000;
                        secondObject->KnockBackOrNudgeHeavy(&knockBackVector);
                        CreateEmittersAtThis(gContactPosition);
                    } else if (!(isFirstInvincible || IsInvincibleForSlotContact(secondObject) ||
                                 IsSameValueForSlotContact(firstKind, SLOT_PLAYER_KIND_PUSH) ||
                                 IsSameValueForSlotContact(secondObject->mKind, SLOT_PLAYER_KIND_PUSH) ||
                                 secondMinusFirstSpeed <= 0x1800)) {
                        s32 knockBackSpeed = secondMinusFirstSpeed < 0x3e00 ? 0x1800 : 0x2000;
                        horizontalSpeed = knockBackSpeed;
                        knockBackVector.SetXY(knockBackSpeed, 0x3000);
                        firstObject->KnockBackOrNudgeLight(&knockBackVector);
                        knockBackVector.mX = -horizontalSpeed;
                        secondObject->KnockBackOrNudgeLight(&knockBackVector);
                        CreateEmittersAtThis(gContactPosition);
                    } else if (firstMoveSpeed < 0 && secondMoveSpeed < 0) {
                        if (firstObject->mTargetSpeed < 0 && firstMoveSpeed < secondMoveSpeed &&
                            firstMoveSpeed < -0x1800) {
                            firstObject->AcceptSpeedInsideTarget(secondMoveSpeed - 0x100);
                        }
                    } else if (firstMoveSpeed > 0 && secondMoveSpeed > 0) {
                        if (secondObject->mTargetSpeed > 0 && secondMoveSpeed > firstMoveSpeed &&
                            secondMoveSpeed > 0x1800) {
                            secondObject->AcceptSpeedInsideTarget(firstMoveSpeed + 0x100);
                        }
                    } else if (firstMoveSpeed == 0 && secondMoveSpeed > 0) {
                        secondObject->mActionFlags |= 0x10000;
                        if (!IsSameValueForSlotContact(secondObject->mKind, SLOT_PLAYER_KIND_PUSH)) {
                            secondObject->mMoveSpeed = 0;
                        }
                    } else if (secondMoveSpeed == 0 && firstMoveSpeed < 0) {
                        firstObject->mActionFlags |= 0x10000;
                        if (!IsSameValueForSlotContact(firstObject->mKind, SLOT_PLAYER_KIND_PUSH)) {
                            firstObject->mMoveSpeed = 0;
                        }
                    }
                }
                if (firstHalfOverlapColumn < 0) {
                    firstHalfOverlapColumn += 0x800;
                    if (firstHalfOverlapColumn > 0) {
                        firstHalfOverlapColumn = 0;
                    }
                } else if (firstHalfOverlapColumn > 0) {
                    firstHalfOverlapColumn -= 0x800;
                    if (firstHalfOverlapColumn < 0) {
                        firstHalfOverlapColumn = 0;
                    }
                }
                if (TryAddPosXAndFlagDirection(firstObject, firstHalfOverlapColumn) != 0) {
                    firstObject->mWallContactFrames = SLOT_PLAYER_WALL_CONTACT_PUSH_FRAMES;
                }
                if (secondHalfOverlapColumn < 0) {
                    secondHalfOverlapColumn += 0x800;
                    if (secondHalfOverlapColumn > 0) {
                        secondHalfOverlapColumn = 0;
                    }
                } else if (secondHalfOverlapColumn > 0) {
                    secondHalfOverlapColumn -= 0x800;
                    if (secondHalfOverlapColumn < 0) {
                        secondHalfOverlapColumn = 0;
                    }
                }
                if (TryAddPosXAndFlagDirection(secondObject, secondHalfOverlapColumn) != 0) {
                    secondObject->mWallContactFrames = SLOT_PLAYER_WALL_CONTACT_PUSH_FRAMES;
                }
                firstObject->mActionFlags |= 0x8000;
                secondObject->mActionFlags |= 0x8000;
                break;
            }
        }
    }
}

static inline BOOL IsSameValueForAdvanceVelocity(s32 value, s32 expected) {
    return value == expected;
}

void NopContactCallback(Collider *self, Collider *otherCollider) {}

void SlotPlayer::SetNopContactCallback() {
    mSecondCollider.mParams.mContactCallback = NopContactCallback;
}

void SlotPlayer::AdvanceVelocity() {
    if (mMainTileContact.mSlopeFollowActive != 0) {
        s32 moveSpeed = mMoveSpeed;
        if (moveSpeed < 0) {
            s32 nextMoveSpeed = mTargetSpeed;
            if (moveSpeed < nextMoveSpeed) {
                s32 steppedSpeed = moveSpeed + mSpeedPerCall;
                if (steppedSpeed <= nextMoveSpeed) {
                    nextMoveSpeed = steppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            } else if (moveSpeed > nextMoveSpeed) {
                s32 steppedSpeed = moveSpeed - mSpeedPerCall;
                if (steppedSpeed >= nextMoveSpeed) {
                    nextMoveSpeed = steppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            }
        } else {
            s32 nextMoveSpeed = mTargetSpeed;
            if (moveSpeed < nextMoveSpeed) {
                s32 steppedSpeed = moveSpeed + mSpeedPerCall;
                if (steppedSpeed <= nextMoveSpeed) {
                    nextMoveSpeed = steppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            } else if (moveSpeed > nextMoveSpeed) {
                s32 steppedSpeed = moveSpeed - mSpeedPerCall;
                if (steppedSpeed >= nextMoveSpeed) {
                    nextMoveSpeed = steppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            }
        }
        mVelocity.x = mMoveSpeed;
        s32 slopeAngleIndex = (u16) mMainTileContact.mSlopeAngle >> 4;
        s32 velocityX = mVelocity.x;
        s32 slopeStepX = MUL_FIXED12_ROUNDED(velocityX, FX_SinCosTable_[slopeAngleIndex * 2 + 1]);
        s32 slopeStepY = MUL_FIXED12_ROUNDED(velocityX, FX_SinCosTable_[slopeAngleIndex * 2]);
        Vector slopeStep(slopeStepX, slopeStepY, mVelocity.z);
        AddPosVector(&slopeStep);
        return;
    }
    if ((mActionFlags & PLAYER_FLAG_SLIPPING) != 0) {
        s32 moveSpeed = mMoveSpeed;
        if (moveSpeed < 0) {
            s32 nextMoveSpeed = mTargetSpeed;
            if (moveSpeed < nextMoveSpeed) {
                s32 steppedSpeed = moveSpeed + mSpeedPerCall;
                if (steppedSpeed <= nextMoveSpeed) {
                    nextMoveSpeed = steppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            } else if (moveSpeed > nextMoveSpeed) {
                s32 steppedSpeed = moveSpeed - mSpeedPerCall;
                if (steppedSpeed >= nextMoveSpeed) {
                    nextMoveSpeed = steppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            }
        } else {
            s32 nextMoveSpeed = mTargetSpeed;
            if (moveSpeed < nextMoveSpeed) {
                s32 steppedSpeed = moveSpeed + mSpeedPerCall;
                if (steppedSpeed <= nextMoveSpeed) {
                    nextMoveSpeed = steppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            } else if (moveSpeed > nextMoveSpeed) {
                s32 steppedSpeed = moveSpeed - mSpeedPerCall;
                if (steppedSpeed >= nextMoveSpeed) {
                    nextMoveSpeed = steppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            }
        }
    } else {
        s32 moveSpeed = mMoveSpeed;
        if (moveSpeed < 0) {
            if (moveSpeed < mTargetSpeed) {
                s32 brakeScale;
                if ((mSurfaceFlags & 1) != 0) {
                    brakeScale = 0x1000;
                } else {
                    brakeScale = mMainTileContact.LookupSlopeBrakeScale(1);
                }
                if (mMainTileContact.IsOnSlope() != 0 && mMainTileContact.IsUphillToward(1) == 0) {
                    brakeScale = MUL_FIXED12_ROUNDED(brakeScale, mMainTileContact.LookupSlopeClassScale());
                }
                s32 scaledSpeedPerCall = MUL_FIXED12_ROUNDED(mSpeedPerCall, brakeScale);
                s32 scaledSteppedSpeed = mMoveSpeed + scaledSpeedPerCall;
                s32 nextMoveSpeed = mTargetSpeed;
                if (scaledSteppedSpeed <= nextMoveSpeed) {
                    nextMoveSpeed = scaledSteppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            } else if (moveSpeed > mTargetSpeed) {
                s32 accelerationScale = mMainTileContact.LookupSlopeAccelerationScale(1);
                s32 scaledSpeedPerCall = MUL_FIXED12_ROUNDED(mSpeedPerCall, accelerationScale);
                s32 scaledSteppedSpeed = mMoveSpeed - scaledSpeedPerCall;
                s32 nextMoveSpeed = mTargetSpeed;
                if (scaledSteppedSpeed >= nextMoveSpeed) {
                    nextMoveSpeed = scaledSteppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            }
        } else {
            if (moveSpeed < mTargetSpeed) {
                s32 accelerationScale = mMainTileContact.LookupSlopeAccelerationScale(0);
                s32 scaledSpeedPerCall = MUL_FIXED12_ROUNDED(mSpeedPerCall, accelerationScale);
                s32 scaledSteppedSpeed = mMoveSpeed + scaledSpeedPerCall;
                s32 nextMoveSpeed = mTargetSpeed;
                if (scaledSteppedSpeed <= nextMoveSpeed) {
                    nextMoveSpeed = scaledSteppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            } else if (moveSpeed > mTargetSpeed) {
                s32 brakeScale;
                if ((mSurfaceFlags & 1) != 0) {
                    brakeScale = 0x1000;
                } else {
                    brakeScale = mMainTileContact.LookupSlopeBrakeScale(0);
                }
                if (mMainTileContact.IsOnSlope() != 0 && mMainTileContact.IsUphillToward(0) == 0) {
                    brakeScale = MUL_FIXED12_ROUNDED(brakeScale, mMainTileContact.LookupSlopeClassScale());
                }
                s32 scaledSpeedPerCall = MUL_FIXED12_ROUNDED(mSpeedPerCall, brakeScale);
                s32 scaledSteppedSpeed = mMoveSpeed - scaledSpeedPerCall;
                s32 nextMoveSpeed = mTargetSpeed;
                if (scaledSteppedSpeed >= nextMoveSpeed) {
                    nextMoveSpeed = scaledSteppedSpeed;
                }
                mMoveSpeed = nextMoveSpeed;
            }
        }
    }
    mVelocity.x = mMoveSpeed;
    if (!(IsSameValueForAdvanceVelocity(mIsContactRefreshEnabled, 1) &&
          (mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0 &&
          mMainTileContact.GetBestTileType() == TILE_TYPE_SINK_DRIFT)) {
        s32 nextVelocityY = mVerticalTarget;
        s32 velocityY = mVelocity.y;
        if (velocityY < nextVelocityY) {
            s32 steppedVelocityY = velocityY - mVerticalAcceleration;
            if (steppedVelocityY <= nextVelocityY) {
                nextVelocityY = steppedVelocityY;
            }
            mVelocity.y = nextVelocityY;
        } else if (velocityY > nextVelocityY) {
            s32 steppedVelocityY = velocityY + mVerticalAcceleration;
            if (steppedVelocityY >= nextVelocityY) {
                nextVelocityY = steppedVelocityY;
            }
            mVelocity.y = nextVelocityY;
        }
    }
    u8 isVelocityXNegative = 0;
    if (mVelocity.x < 0) {
        isVelocityXNegative = 1;
    }
    u32 slopeDirectionAngle = mMainTileContact.GetSlopeDirectionAngle(isVelocityXNegative);
    AdvancePosAlongAngle(slopeDirectionAngle);
}

static inline BOOL IsSameValueForAcceptVelocity(s32 value, s32 expected) {
    return value == expected;
}

SlotPlayer::SlotPlayer() {
    mFirstTobira = NULL;
    mSecondTobira = NULL;
    gIsAimRequested = 0;
    gIsSurpriseRequested = 0;
}

SlotPlayer::~SlotPlayer() {
    RecordPowerForSlot();
}

void SlotPlayer::SetPosX(s32 posX) {
    mPos.x = posX;
    ClampPosXToBounds();
}

void SlotPlayer::AddPosX(s32 offsetX) {
    mPos.x += offsetX;
    ClampPosXToBounds();
}

BOOL SlotPlayer::ClampPosXToBounds() {
    s32 slotIndex = mOwnerSlot;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0) {
        s32 leftBound = gSlotRectLeftRightFixed[slotIndex][0];
        s32 horizontalPosition = mPos.x;
        if (horizontalPosition <= leftBound) {
            mPos.x = leftBound;
            mSurfaceFlags |= SLOT_PLAYER_SURFACE_LEFT_BOUND;
            if (mMoveSpeed < 0) {
                if (mFacing == FACING_LEFT) {
                    mMoveSpeed = -1;
                } else {
                    mMoveSpeed = 0;
                }
                return TRUE;
            }
        } else {
            s32 rightBound = gSlotRectLeftRightFixed[slotIndex][1] - 0x1000;
            if (horizontalPosition >= rightBound) {
                mPos.x = rightBound;
                mSurfaceFlags |= SLOT_PLAYER_SURFACE_RIGHT_BOUND;
                if (mMoveSpeed > 0) {
                    if (mFacing == FACING_RIGHT) {
                        mMoveSpeed = 1;
                    } else {
                        mMoveSpeed = 0;
                    }
                    return TRUE;
                }
            }
        }
    }
    s32 extraLeftBound = gLeftScrollBounds[slotIndex];
    if (extraLeftBound != 0) {
        if (mPos.x <= extraLeftBound) {
            mPos.x = extraLeftBound;
            mSurfaceFlags |= SLOT_PLAYER_SURFACE_LEFT_BOUND;
            if (mMoveSpeed < 0) {
                if (mFacing == FACING_LEFT) {
                    mMoveSpeed = -1;
                } else {
                    mMoveSpeed = 0;
                }
                if (gPathScrollNextPointIndex[slotIndex] == 0) {
                    return TRUE;
                }
            }
        }
    }
    s32 extraRightBound = gRightScrollBounds[slotIndex];
    if (extraRightBound != 0) {
        if (mPos.x >= extraRightBound) {
            mPos.x = extraRightBound;
            mSurfaceFlags |= SLOT_PLAYER_SURFACE_RIGHT_BOUND;
            if (mMoveSpeed > 0) {
                if (mFacing == FACING_RIGHT) {
                    mMoveSpeed = 1;
                } else {
                    mMoveSpeed = 0;
                }
                if (gPathScrollNextPointIndex[slotIndex] == 0) {
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

void SlotPlayer::AcceptSpeedInsideTarget(s32 newSpeed) {
    s32 targetSpeed = mTargetSpeed;
    if (targetSpeed < 0) {
        if (newSpeed > targetSpeed) {
            mMoveSpeed = newSpeed;
        }
    } else if (targetSpeed > 0) {
        if (newSpeed < targetSpeed) {
            mMoveSpeed = newSpeed;
        }
    }
}

void SlotPlayer::AcceptVelocityYUnlessGuided(s32 verticalSpeed) {
    if (!IsSameValueForAcceptVelocity(mKind, SLOT_PLAYER_KIND_GUIDED)) {
        mVelocity.y = verticalSpeed;
    }
}

void SlotPlayer::RefreshFromPowerTable() {
    mPowerRecord = gPowerTable[mPower].mRecord;
    mModelIndex = gPowerTable[mPower].mModelIndex;
    mCharacterModel.mBodyIndex = mModelIndex;
    mPaletteRow = gPowerTable[mPower].mPaletteRow;
    mSpeedPerCall = gAccelerationTable.mDefaultAcceleration;
    s32 sizeScale;
    if (IsSameValueForAcceptVelocity(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        sizeScale = gPowerRecordRow3.mScale;
    } else {
        sizeScale = gPowerRecordRows1256.mScale;
    }
    mViewBounds.mOffsetX = gUnscaledViewBounds.mOffsetX;
    mViewBounds.mOffsetY = gUnscaledViewBounds.mOffsetY;
    mViewBounds.mHalfWidth = gUnscaledViewBounds.mHalfWidth;
    mViewBounds.mHalfHeight = gUnscaledViewBounds.mHalfHeight;
    mViewBounds.mOffsetX = MUL_FIXED12_ROUNDED(mViewBounds.mOffsetX, sizeScale);
    mViewBounds.mOffsetY = MUL_FIXED12_ROUNDED(mViewBounds.mOffsetY, sizeScale);
    mViewBounds.mHalfWidth = MUL_FIXED12_ROUNDED(mViewBounds.mHalfWidth, sizeScale);
    mViewBounds.mHalfHeight = MUL_FIXED12_ROUNDED(mViewBounds.mHalfHeight, sizeScale);
}

void SlotPlayer::RefreshColliderFromPowerTable() {
    const PowerRow *tableRow = &gPowerTable[mPower];
    mColliderOffset.mX = tableRow->mBoundsRect->mOffsetX;
    mColliderOffset.mY = tableRow->mBoundsRect->mOffsetY;
    if (mMainTileContact.mSlopeFollowActive != 0) {
        s32 powerScale = mPowerScale;
        s32 scaledHalfHeight = MUL_FIXED12_ROUNDED(gSlopeFollowHalfExtents.mY, powerScale);
        s32 scaledHalfWidth = MUL_FIXED12_ROUNDED(gSlopeFollowHalfExtents.mX, powerScale);
        mCollider.mParams.mHalfWidth = scaledHalfWidth;
        mCollider.mParams.mHalfHeight = scaledHalfHeight;
    } else {
        const BoundsRect *boundsRect = tableRow->mBoundsRect;
        s32 rectHalfHeight = boundsRect->mHalfHeight;
        s32 rectHalfWidth = boundsRect->mHalfWidth;
        mCollider.mParams.mHalfWidth = rectHalfWidth;
        mCollider.mParams.mHalfHeight = rectHalfHeight;
    }
}

static inline BOOL IsSameValueForColliders(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL IsCurrentFuncEqualForColliders(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return slotPlayer->mCurrentFunc == compareFunc;
}

static inline void SetVectorXyzForColliders(Vector *vector, s32 x, s32 y, s32 z) {
    vector->x = x;
    vector->y = y;
    vector->z = z;
}

void SlotPlayer::RefreshCollidersByAnimation(s32 approachKind) {
    Vector centerOffset;
    Vector attachOffsetTarget;
    PlaneVector tiltedOffset;
    s32 topFirstTarget, topSecondTarget, topThirdTarget, undersideFirstTarget, undersideSecondTarget,
        undersideThirdTarget, sideFirstTarget, sideSecondTarget, sideThirdTarget, bodyFirstTarget, bodySecondTarget,
        bodyThirdTarget;
    s32 colliderOffsetX, colliderOffsetY, colliderHalfWidth, colliderHalfHeight;
    const BoundsRect *rowExtents = gPowerTable[mPower].mBoundsRect;
    colliderOffsetX = rowExtents->mOffsetX;
    colliderOffsetY = rowExtents->mOffsetY;
    if (mMainTileContact.mSlopeFollowActive == 0) {
        colliderHalfWidth = rowExtents->mHalfWidth;
        colliderHalfHeight = rowExtents->mHalfHeight;
    } else {
        s32 powerScale = mPowerScale;
        colliderHalfWidth = MUL_FIXED12_ROUNDED(gSlopeFollowHalfExtents.mX, powerScale);
        colliderHalfHeight = MUL_FIXED12_ROUNDED(gSlopeFollowHalfExtents.mY, powerScale);
    }
    switch (mAnimationIndex) {
        case PLAYER_ANIMATION_HIPSR:
        case PLAYER_ANIMATION_HIPAT:
        case PLAYER_ANIMATION_HIPED:
        case PLAYER_ANIMATION_STOOP:
        case PLAYER_ANIMATION_SLIP:
        case PLAYER_ANIMATION_SLIPED:
        case 22:
        case 23:
        case PLAYER_ANIMATION_SLPBK:
        case PLAYER_ANIMATION_SQUAT_START:
        case PLAYER_ANIMATION_SHELL_IN:
        case PLAYER_ANIMATION_BIG_HIP_SQUAT: {
            const BoundsRect *topRect = &gPowerTable[mPower].mBoundsSet->mRects[4];
            mTopBoundsFlags = topRect->mOffsetX;
            topFirstTarget = topRect->mOffsetY;
            topSecondTarget = topRect->mHalfWidth;
            topThirdTarget = topRect->mHalfHeight;
            const BoundsRect *undersideRect = &gPowerTable[mPower].mBoundsSet->mRects[5];
            mUndersideBoundsFlags = undersideRect->mOffsetX;
            undersideFirstTarget = undersideRect->mOffsetY;
            undersideSecondTarget = undersideRect->mHalfWidth;
            undersideThirdTarget = undersideRect->mHalfHeight;
            const BoundsRect *sideRect = &gPowerTable[mPower].mBoundsSet->mRects[6];
            mSideBoundsFlags = sideRect->mOffsetX;
            sideFirstTarget = sideRect->mOffsetY;
            sideSecondTarget = sideRect->mHalfWidth;
            sideThirdTarget = sideRect->mHalfHeight;
            const BoundsRect *bodyRect = &gPowerTable[mPower].mBoundsSet->mRects[7];
            mBodyBoundsFlags = bodyRect->mOffsetX;
            bodyFirstTarget = bodyRect->mOffsetY;
            bodySecondTarget = bodyRect->mHalfWidth;
            bodyThirdTarget = bodyRect->mHalfHeight;
            centerOffset = ComputeHalfHeightOffset(mPower);
            centerOffset.y >>= 1;
            switch (mPower) {
                case 0:
                    colliderOffsetY = 0x5800;
                    colliderHalfHeight = colliderOffsetY;
                    break;
                case SLOT_PLAYER_STATE_POWER_TINY:
                    break;
                default:
                    colliderOffsetY >>= 1;
                    colliderHalfHeight >>= 1;
                    break;
            }
            mColliderOffset.mX = colliderOffsetX;
            mColliderOffset.mY = colliderOffsetY;
            mCollider.mParams.mHalfWidth = colliderHalfWidth;
            mCollider.mParams.mHalfHeight = colliderHalfHeight;
            break;
        }
        case PLAYER_ANIMATION_HANG_START:
        case PLAYER_ANIMATION_HANG_WAIT:
        case PLAYER_ANIMATION_HANG_WALK_L:
        case PLAYER_ANIMATION_HANG_WALK_R:
        case PLAYER_ANIMATION_JUMP_HANG: {
            const BoundsRect *topRect = &gPowerTable[mPower].mBoundsSet->mRects[8];
            mTopBoundsFlags = topRect->mOffsetX;
            topFirstTarget = topRect->mOffsetY;
            topSecondTarget = topRect->mHalfWidth;
            topThirdTarget = topRect->mHalfHeight;
            const BoundsRect *undersideRect = &gPowerTable[mPower].mBoundsSet->mRects[9];
            mUndersideBoundsFlags = undersideRect->mOffsetX;
            undersideFirstTarget = undersideRect->mOffsetY;
            undersideSecondTarget = undersideRect->mHalfWidth;
            undersideThirdTarget = undersideRect->mHalfHeight;
            const BoundsRect *sideRect = &gPowerTable[mPower].mBoundsSet->mRects[10];
            mSideBoundsFlags = sideRect->mOffsetX;
            sideFirstTarget = sideRect->mOffsetY;
            sideSecondTarget = sideRect->mHalfWidth;
            sideThirdTarget = sideRect->mHalfHeight;
            const BoundsRect *bodyRect = &gPowerTable[mPower].mBoundsSet->mRects[11];
            mBodyBoundsFlags = bodyRect->mOffsetX;
            bodyFirstTarget = bodyRect->mOffsetY;
            bodySecondTarget = bodyRect->mHalfWidth;
            bodyThirdTarget = bodyRect->mHalfHeight;
            centerOffset = ComputeHalfHeightOffset(mPower);
            centerOffset.y = -(centerOffset.y >> 1);
            break;
        }
        case 35:
        case PLAYER_ANIMATION_SWIM_WAIT:
        case PLAYER_ANIMATION_PADDLE_ONE:
        case PLAYER_ANIMATION_SWIM:
        case PLAYER_ANIMATION_PADDLE_TWO:
        case 40: {
            const BoundsRect *topRect = &gPowerTable[mPower].mBoundsSet->mRects[12];
            mTopBoundsFlags = topRect->mOffsetX;
            topFirstTarget = topRect->mOffsetY;
            topSecondTarget = topRect->mHalfWidth;
            topThirdTarget = topRect->mHalfHeight;
            const BoundsRect *undersideRect = &gPowerTable[mPower].mBoundsSet->mRects[13];
            mUndersideBoundsFlags = undersideRect->mOffsetX;
            undersideFirstTarget = undersideRect->mOffsetY;
            undersideSecondTarget = undersideRect->mHalfWidth;
            undersideThirdTarget = undersideRect->mHalfHeight;
            const BoundsRect *sideRect = &gPowerTable[mPower].mBoundsSet->mRects[14];
            mSideBoundsFlags = sideRect->mOffsetX;
            sideFirstTarget = sideRect->mOffsetY;
            sideSecondTarget = sideRect->mHalfWidth;
            sideThirdTarget = sideRect->mHalfHeight;
            const BoundsRect *bodyRect = &gPowerTable[mPower].mBoundsSet->mRects[15];
            mBodyBoundsFlags = bodyRect->mOffsetX;
            bodyFirstTarget = bodyRect->mOffsetY;
            bodySecondTarget = bodyRect->mHalfWidth;
            bodyThirdTarget = bodyRect->mHalfHeight;
            centerOffset = ComputeHalfHeightOffset(mPower);
            switch (mPower) {
                case 0:
                    centerOffset.y >>= 1;
                    colliderOffsetY = 0x5800;
                    colliderHalfHeight = colliderOffsetY;
                    break;
                case SLOT_PLAYER_STATE_POWER_GIANT:
                case SLOT_PLAYER_STATE_POWER_TINY:
                    break;
                default:
                    centerOffset.y >>= 1;
                    colliderOffsetY = 0x8000;
                    colliderHalfHeight = colliderOffsetY;
                    break;
            }
            mColliderOffset.mX = colliderOffsetX;
            mColliderOffset.mY = colliderOffsetY;
            mCollider.mParams.mHalfWidth = colliderHalfWidth;
            mCollider.mParams.mHalfHeight = colliderHalfHeight;
            break;
        }
        default: {
            const BoundsRect *topRect = &gPowerTable[mPower].mBoundsSet->mRects[0];
            mTopBoundsFlags = topRect->mOffsetX;
            topFirstTarget = topRect->mOffsetY;
            topSecondTarget = topRect->mHalfWidth;
            topThirdTarget = topRect->mHalfHeight;
            const BoundsRect *undersideRect = &gPowerTable[mPower].mBoundsSet->mRects[1];
            mUndersideBoundsFlags = undersideRect->mOffsetX;
            undersideFirstTarget = undersideRect->mOffsetY;
            undersideSecondTarget = undersideRect->mHalfWidth;
            if (mAnimationIndex == PLAYER_ANIMATION_STAR_ROLL) {
                undersideThirdTarget = gStarRollUndersideHalfHeightTable[mPower];
            } else {
                undersideThirdTarget = undersideRect->mHalfHeight;
            }
            const BoundsRect *sideRect = &gPowerTable[mPower].mBoundsSet->mRects[2];
            mSideBoundsFlags = sideRect->mOffsetX;
            sideThirdTarget = sideRect->mHalfHeight;
            if (mAnimationIndex != PLAYER_ANIMATION_STAR_ROLL) {
                sideFirstTarget = sideRect->mOffsetY;
                sideSecondTarget = sideRect->mHalfWidth;
            } else {
                sideFirstTarget = gStarRollSideBoundsTable[mPower * 2];
                sideSecondTarget = gStarRollSideBoundsTable[mPower * 2 + 1];
            }
            const BoundsRect *bodyRect = &gPowerTable[mPower].mBoundsSet->mRects[3];
            mBodyBoundsFlags = bodyRect->mOffsetX;
            bodyFirstTarget = bodyRect->mOffsetY;
            bodySecondTarget = bodyRect->mHalfWidth;
            bodyThirdTarget = bodyRect->mHalfHeight;
            centerOffset = ComputeHalfHeightOffset(mPower);
            break;
        }
    }
    tiltedOffset = ComputeRotatedPair(centerOffset.x, centerOffset.y, mSlopeTiltAngle);
    SetVectorXyzForColliders(&mCenterOffset, tiltedOffset.mX, tiltedOffset.mY, centerOffset.z);
    if (!IsSameValueForColliders(mPower, SLOT_PLAYER_STATE_POWER_TINY)) {
        if ((mStatusFlags & PLAYER_FLAG_CARRIED_BY_JUGEM) == 0) {
            mTopBoundsFlags |= 0x800000;
        }
    }
    if ((mActionFlags & PLAYER_FLAG_SPIN_JUMP_DIVING) != 0) {
        mTopBoundsFlags |= 0x2400000;
        mUndersideBoundsFlags |= 0x12400000;
    } else if ((mActionFlags & PLAYER_FLAG_IN_MONKEY) != 0) {
        mTopBoundsFlags |= TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
    } else if (IsCurrentFuncEqualForColliders(this, HandlerForGroup12(HANDLER_ADVANCE_GROUND_POUND2))) {
        switch (mAnimationIndex) {
            case PLAYER_ANIMATION_HIPAT:
                if (mVelocity.y < 0) {
                    mTopBoundsFlags |= 0x400000;
                    mTopBoundsFlags |= 0x1000000;
                    if ((mStatusFlags & PLAYER_FLAG_GROUND_POUND_FALL) != 0) {
                        mTopBoundsFlags |= 0x2000000;
                    }
                }
                break;
            case PLAYER_ANIMATION_HIPED:
                if (mPower != 0 && mPower != SLOT_PLAYER_STATE_POWER_TINY) {
                    if (mVelocity.y < 0) {
                        if ((mStatusFlags & PLAYER_FLAG_GROUND_POUND_FALL) != 0) {
                            mTopBoundsFlags |= 0x2000000;
                        }
                    }
                }
                break;
            case PLAYER_ANIMATION_SHELL_IN:
                if (mVelocity.y < 0) {
                    mTopBoundsFlags |= 0x3400000;
                }
                break;
            case PLAYER_ANIMATION_BIG_HIP_AT:
                if (mVelocity.y < 0) {
                    mTopBoundsFlags |= 0x12400800;
                }
                break;
        }
    }
    if ((mActionFlags & PLAYER_FLAG_SLIPPING) != 0) {
        mTopBoundsFlags |= 0x8000;
    }
    if (GetBlueShellSlideKind(this) == 2) {
        mSideBoundsFlags |= 0xa400000;
    }
    if (mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0) {
            if (mVelocity.y < -0x2d00) {
                mTopBoundsFlags |= 0x2400800;
                if ((mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
                    mTopBoundsFlags |= 0x10000000;
                }
            }
        }
        mSideBoundsFlags |= 0x800;
    }
    if (IsSameValueForColliders(mPower, SLOT_PLAYER_STATE_POWER_GIANT) && mPrevPower != SLOT_PLAYER_STATE_POWER_GIANT) {
        ApproachTargetValueByFraction(&mColliderOffset.mX, colliderOffsetX, 0x100, 0x4000, 0x100);
        ApproachTargetValueByFraction(&mColliderOffset.mY, colliderOffsetY, 0x100, 0x4000, 0x100);
        ApproachTargetValueByFraction(&mCollider.mParams.mHalfWidth, colliderHalfWidth, 0x100, 0x4000, 0x100);
        ApproachTargetValueByFraction(&mCollider.mParams.mHalfHeight, colliderHalfHeight, 0x100, 0x4000, 0x100);
    } else {
        mColliderOffset.mX = colliderOffsetX;
        mColliderOffset.mY = colliderOffsetY;
        mCollider.mParams.mHalfWidth = colliderHalfWidth;
        mCollider.mParams.mHalfHeight = colliderHalfHeight;
    }
    switch (mAnimationIndex) {
        case PLAYER_ANIMATION_HANG_START:
        case PLAYER_ANIMATION_HANG_UP:
        case PLAYER_ANIMATION_HANG_WAIT:
        case PLAYER_ANIMATION_HANG_WALK_L:
        case PLAYER_ANIMATION_HANG_WALK_R:
        case PLAYER_ANIMATION_JUMP_HANG:
            mCollider.mParams.mOffsetX = mCharacterModel.mNodeMatrices[5].mRows[3].x - mPos.x;
            mCollider.mParams.mOffsetY = mCharacterModel.mNodeMatrices[5].mRows[3].y - mPos.y;
            break;
        default:
            tiltedOffset = ComputeRotatedPlaneVector(&mColliderOffset, mSlopeTiltAngle);
            mCollider.mParams.mOffsetX = tiltedOffset.mX;
            mCollider.mParams.mOffsetY = tiltedOffset.mY;
            break;
    }
    s32 approachFraction, approachMaxStep, approachMinStep;
    switch (approachKind) {
        case 1:
            approachFraction = 0x40;
            approachMaxStep = 0x4000;
            approachMinStep = 0x10;
            break;
        default:
            approachFraction = 0x100;
            approachMaxStep = 0x4000;
            approachMinStep = 0x1000;
            break;
    }
    if (approachKind != 2 &&
        (IsSameValueForColliders(mPower, SLOT_PLAYER_STATE_POWER_GIANT) || (u8) (s8) (mPrevPower - 3) <= 1)) {
        ApproachTargetValueByFraction(&mTopBoundsFirst, topFirstTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mTopBoundsSecond, topSecondTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mTopBoundsThird, topThirdTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mUndersideBoundsFirst, undersideFirstTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mUndersideBoundsSecond, undersideSecondTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mUndersideBoundsThird, undersideThirdTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mSideBoundsFirst, sideFirstTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mSideBoundsSecond, sideSecondTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mSideBoundsThird, sideThirdTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mBodyBoundsFirst, bodyFirstTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mBodyBoundsSecond, bodySecondTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
        ApproachTargetValueByFraction(&mBodyBoundsThird, bodyThirdTarget, approachFraction, approachMaxStep,
                                      approachMinStep);
    } else {
        mTopBoundsFirst = topFirstTarget;
        mTopBoundsSecond = topSecondTarget;
        mTopBoundsThird = topThirdTarget;
        mUndersideBoundsFirst = undersideFirstTarget;
        mUndersideBoundsSecond = undersideSecondTarget;
        mUndersideBoundsThird = undersideThirdTarget;
        mSideBoundsFirst = sideFirstTarget;
        mSideBoundsSecond = sideSecondTarget;
        mSideBoundsThird = sideThirdTarget;
        mBodyBoundsFirst = bodyFirstTarget;
        mBodyBoundsSecond = bodySecondTarget;
        mBodyBoundsThird = bodyThirdTarget;
    }
    mMainTileContact.SetBoundsFromObject(
        this, (TileBoundsRecord *) &mTopBoundsFlags, (TileBoundsRecord *) &mUndersideBoundsFlags,
        (TileBoundsRecord *) &mSideBoundsFlags, (TileBoundsRecord *) &mBodyBoundsFlags);
    ApproachTargetValueByFraction(&mDrawScaleXZFactor, mPowerRecord->mDrawScaleXZFactor, 0x100, 0x1000, 0x10);
    ApproachTargetValueByFraction(&mDrawScaleYFactor, mPowerRecord->mDrawScaleYFactor, 0x100, 0x1000, 0x10);
    if (IsSameValueForColliders(mAnimationIndex, 0x11)) {
        attachOffsetTarget.x = 0;
        attachOffsetTarget.y = 0;
        attachOffsetTarget.z = 0x7000;
    } else {
        attachOffsetTarget.x = 0;
        attachOffsetTarget.y = 0x6000;
        attachOffsetTarget.z = 0x5000;
    }
    ApproachTargetValueByFraction(&mAttachOffset.x, attachOffsetTarget.x, 0x100, 0x4000, 0x1000);
    ApproachTargetValueByFraction(&mAttachOffset.y, attachOffsetTarget.y, 0x100, 0x4000, 0x1000);
    ApproachTargetValueByFraction(&mAttachOffset.z, attachOffsetTarget.z, 0x100, 0x4000, 0x1000);
    if (mKnockBackEndTimer == 0) {
        mCollider.mParams.mSecondCategoryMask |= 2;
    }
    if (mLineAttachTimer != 0) {
        mMainLineAttachment.mAttachFlags |= LINE_ATTACHMENT_FLAG_NO_THREE_PART_LINE;
    } else {
        mMainLineAttachment.mAttachFlags &= ~LINE_ATTACHMENT_FLAG_NO_THREE_PART_LINE;
    }
    if ((mStatusFlags & PLAYER_FLAG_CARRIED_BY_JUGEM) != 0) {
        mMainLineAttachment.mAttachFlags |= LINE_ATTACHMENT_FLAG_NOT_CARRIED;
    } else {
        mMainLineAttachment.mAttachFlags &= ~LINE_ATTACHMENT_FLAG_NOT_CARRIED;
    }
}

static inline BOOL IsFuncDifferentForAcceleration(SlotPlayerFn *firstFunc, SlotPlayerFn *secondFunc) {
    return *firstFunc != *secondFunc;
}

static inline BOOL IsFuncSameForAcceleration(SlotPlayerFn *firstFunc, SlotPlayerFn *secondFunc) {
    return !IsFuncDifferentForAcceleration(firstFunc, secondFunc);
}

static inline BOOL IsSameValueForAcceleration(s32 value, s32 expected) {
    return value == expected;
}

static inline s32 GetAbsoluteValueForAcceleration(s32 value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}

s32 SlotPlayer::ComputeCappedAngle() {
    s32 angle = mMoveRotation.mAngleX;
    if ((mMotionFlags & 0x1000) == 0) {
        if (angle > 0x1800) {
            angle = 0x1800;
        }
    }
    return angle;
}

void SlotPlayer::AdvanceVelocityAlongAngle() {
    s32 targetSpeed = mTargetSpeed;
    s32 speed = mMoveSpeed;
    if (speed < targetSpeed) {
        s32 steppedSpeed = speed + mSpeedPerCall;
        if (steppedSpeed <= targetSpeed) {
            targetSpeed = steppedSpeed;
        }
        mMoveSpeed = targetSpeed;
    } else if (speed > targetSpeed) {
        s32 steppedSpeed = speed - mSpeedPerCall;
        if (steppedSpeed >= targetSpeed) {
            targetSpeed = steppedSpeed;
        }
        mMoveSpeed = targetSpeed;
    }
    s32 cappedAngle = ComputeCappedAngle();
    if ((mMotionFlags & 0x1000) == 0) {
        if (cappedAngle > 0x1800) {
            cappedAngle = 0x1800;
        }
    }
    u16 cappedAngleBits = cappedAngle;
    s32 cappedAngleTableIndex = (cappedAngleBits >> 4) * 2;
    u16 angleYBits = mMoveRotation.mAngleY;
    mVelocity.x = MUL_FIXED12_ROUNDED(MUL_FIXED12_ROUNDED(mMoveSpeed, FX_SinCosTable_[cappedAngleTableIndex + 1]),
                                      FX_SinIdx(angleYBits));
    mVelocity.y = MUL_FIXED12_ROUNDED(mMoveSpeed, FX_SinCosTable_[cappedAngleTableIndex]);
}

void SlotPlayer::UpdateAccelerationBySpeed() {
    s32 targetSpeed = mTargetSpeed;
    s32 speed = mMoveSpeed;
    s32 speedTimesTarget = MUL_FIXED12_ROUNDED(speed, targetSpeed);
    if (targetSpeed == 0) {
        if (speed * gSideSigns[mFacing] < 0) {
            mSpeedPerCall = gAccelerationTable.mAgainstFacingAcceleration;
        } else {
            mSpeedPerCall = gAccelerationTable.mDefaultAcceleration;
        }
        return;
    }
    if (speedTimesTarget < 0) {
        mSpeedPerCall = gAccelerationTable.mBrakeAcceleration;
        return;
    }
    if (speed < 0) {
        speed = -speed;
    }
    if (speed < 0x800) {
        if (IsSameValueForAcceleration(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            mSpeedPerCall = 0x400;
        } else {
            mSpeedPerCall = 0x120;
        }
        return;
    }
    const PowerRecord *statsRow = mPowerRecord;
    if (speed < statsRow->mNoRunSpeed) {
        if (IsRunKeyDown() != 0) {
            mSpeedPerCall = gAccelerationTable.mRunKeyAcceleration;
        } else {
            mSpeedPerCall = gAccelerationTable.mDefaultAcceleration;
        }
        return;
    }
    if (speed < statsRow->mTargetSpeedNoRunKey) {
        mSpeedPerCall = gAccelerationTable.mBelowThresholdAcceleration;
    } else {
        mSpeedPerCall = gAccelerationTable.mAboveThresholdAcceleration;
    }
}

void SlotPlayer::UpdateAccelerationByInput(s32 useSpeedTable) {
    u8 facingIndex = mFacing;
    if (mMainTileContact.HasSlopeContactWithSlopeClass() != 0) {
        if (mMainTileContact.IsUphillToward(facingIndex) == 0) {
            if ((mActionFlags & PLAYER_FLAG_SLIPPING) != 0) {
                if ((mContactFlags & 0x200000) != 0) {
                    mSpeedPerCall = 0;
                    return;
                }
            }
            if (GetHorizontalDownBits() != 0) {
                mSpeedPerCall = gNotUphillInputSpeedPerCallTable[mMainTileContact.GetSlopeClass()];
                return;
            }
            mSpeedPerCall = gNotUphillNoInputSpeedPerCallTable[mMainTileContact.GetSlopeClass()];
            return;
        }
        if (GetHorizontalDownBits() != 0) {
            mSpeedPerCall = gUphillInputSpeedPerCallTable[mMainTileContact.GetSlopeClass()];
        } else {
            mSpeedPerCall = gUphillNoInputSpeedPerCallTable[mMainTileContact.GetSlopeClass()];
        }
        if ((mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
            mSpeedPerCall = mSpeedPerCall << 1;
        }
        return;
    }
    if ((mActionFlags & PLAYER_FLAG_SLIPPING) != 0) {
        if ((mContactFlags & 0x200000) != 0) {
            mSpeedPerCall = 0;
            return;
        }
    }
    if (useSpeedTable != 0 || (mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0) {
        UpdateAccelerationBySpeed();
        if ((mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
            mSpeedPerCall = mSpeedPerCall << 1;
        }
        return;
    }
    mSpeedPerCall = 0x120;
}

void SlotPlayer::UpdateAccelerationByAnimation() {
    s32 speed = mMoveSpeed;
    s32 speedFacingIndex;
    if (speed < 0) {
        speedFacingIndex = 1;
    } else if (speed > 0) {
        speedFacingIndex = 0;
    } else {
        speedFacingIndex = mFacing;
    }
    if (mAnimationIndex == PLAYER_ANIMATION_TURN) {
        if (mMainTileContact.HasSlopeContactWithSlopeClass() != 0) {
            if (mMainTileContact.IsUphillToward(speedFacingIndex) == 0) {
                mSpeedPerCall = gAccelerationTable.mTurnAcceleration;
                ScaleAccelerationBySpeedSigns();
                return;
            }
            if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0) {
                mSpeedPerCall = 0x160;
            } else {
                mSpeedPerCall = 0x180;
            }
            return;
        }
        mSpeedPerCall = gAccelerationTable.mTurnAcceleration;
        ScaleAccelerationBySpeedSigns();
        return;
    }
    if (mAnimationIndex == PLAYER_ANIMATION_TRNED) {
        mSpeedPerCall = 0x400;
    } else {
        UpdateAccelerationBySpeed();
    }
    ScaleAccelerationBySpeedSigns();
}

void SlotPlayer::UpdateAccelerationOnGround() {
    if ((mContactFlags & 0x800000) != 0) {
        mSpeedPerCall = gAccelerationTable.mFlaggedGroundSpeedPerCall;
    } else {
        if (mMainTileContact.IsOnSlope() == 0 &&
            GetAbsoluteValueForAcceleration(mMoveSpeed) > mPowerRecord->mRunSpeed) {
            if ((mActionFlags & PLAYER_FLAG_SLIPPING) == 0) {
                mSpeedPerCall = gAccelerationTable.mBrakeAcceleration << 2;
            } else {
                UpdateAccelerationByInput(0);
            }
        } else if ((mActionFlags & PLAYER_FLAG_SLIPPING) != 0) {
            UpdateAccelerationByInput(0);
        } else {
            SlotPlayerFn facingReversalFunc = HandlerForGroup12(HANDLER_ADVANCE_FACING_REVERSAL7);
            if (IsFuncSameForAcceleration(&mCurrentFunc, &facingReversalFunc)) {
                UpdateAccelerationByAnimation();
            } else {
                UpdateAccelerationByInput(1);
            }
        }
    }
    if (IsSameValueForAcceleration(mKind, SLOT_PLAYER_KIND_PUSH)) {
        s32 targetSpeed = mTargetSpeed;
        if (targetSpeed > 0) {
            if (mMoveSpeed < targetSpeed) {
                mSpeedPerCall = mSpeedPerCall >> 2;
            }
        } else if (targetSpeed < 0) {
            if (mMoveSpeed > targetSpeed) {
                mSpeedPerCall = mSpeedPerCall >> 2;
            }
        }
    }
    SlotPlayerFn facingReversalFunc = HandlerForGroup12(HANDLER_ADVANCE_FACING_REVERSAL8);
    if (IsFuncSameForAcceleration(&mCurrentFunc, &facingReversalFunc)) {
        return;
    }
    ScaleAccelerationBySpeedSigns();
}

void SlotPlayer::ScaleAccelerationBySpeedSigns() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) == 0) {
        return;
    }
    s32 speed = mMoveSpeed;
    s32 targetSpeed = mTargetSpeed;
    s32 absoluteSpeed;
    if (speed < 0) {
        absoluteSpeed = -speed;
    } else {
        absoluteSpeed = speed;
    }
    if (targetSpeed != 0) {
        if (speed != 0 && ((speed ^ targetSpeed) & 0x80000000) != 0) {
            if (absoluteSpeed < mPowerRecord->mNoRunSpeed) {
                mSpeedPerCall = MUL_FIXED12_ROUNDED(mSpeedPerCall, 0x200);
                return;
            }
            mSpeedPerCall = MUL_FIXED12_ROUNDED(mSpeedPerCall, 0x600);
            return;
        }
        if ((mActionFlags & PLAYER_FLAG_SLIPPING) != 0) {
            return;
        }
        if (absoluteSpeed >= 0x800) {
            return;
        }
        mSpeedPerCall = MUL_FIXED12_ROUNDED(mSpeedPerCall, 0x400);
        return;
    }
    SlotPlayerFn facingReversalFunc = HandlerForGroup12(HANDLER_ADVANCE_FACING_REVERSAL9);
    if (IsFuncSameForAcceleration(&mCurrentFunc, &facingReversalFunc)) {
        if (mAnimationIndex == PLAYER_ANIMATION_TURN) {
            mSpeedPerCall = MUL_FIXED12_ROUNDED(mSpeedPerCall, 0x600);
            return;
        }
        mSpeedPerCall = MUL_FIXED12_ROUNDED(mSpeedPerCall, 0x300);
        return;
    }
    if (absoluteSpeed < 0x800) {
        mSpeedPerCall = 0x10;
        return;
    }
    mSpeedPerCall = MUL_FIXED12_ROUNDED(mSpeedPerCall, 0x600);
}

void SlotPlayer::UpdateAccelerationInAir() {
    if ((mActionFlags & PLAYER_FLAG_CONTROL_LOCKED) != 0 || mInputLockTimer != 0) {
        mSpeedPerCall = 0;
        return;
    }
    s32 inputDirection = GetHorizontalDownBits();
    s32 speedTimesInput = mMoveSpeed * gSignByHorizontalBits[inputDirection];
    s32 speed = mMoveSpeed;
    if (IsSameValueForAcceleration(mKind, SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK)) {
        mSpeedPerCall = 0;
        return;
    }
    if (inputDirection != 0) {
        if (speedTimesInput < 0) {
            mSpeedPerCall = gAccelerationTable.mInAirBrakeAcceleration;
            return;
        }
        if (speed < 0) {
            speed = -speed;
        }
        if (speed < 0x800) {
            mSpeedPerCall = 0x120;
            return;
        }
        const PowerRecord *statsRow = mPowerRecord;
        if (speed < statsRow->mNoRunSpeed) {
            if (IsRunKeyDown() != 0) {
                mSpeedPerCall = gAccelerationTable.mRunKeyAcceleration;
            } else {
                mSpeedPerCall = gAccelerationTable.mDefaultAcceleration;
            }
            return;
        }
        if (speed < statsRow->mTargetSpeedNoRunKey) {
            mSpeedPerCall = gAccelerationTable.mBelowThresholdAcceleration;
        } else {
            mSpeedPerCall = gAccelerationTable.mAboveThresholdAcceleration;
        }
        return;
    }
    mSpeedPerCall = 0;
}

void SlotPlayer::UpdateAcceleration() {
    GetHorizontalDownBits();
    s32 speed = mMoveSpeed;
    u32 contactFlags = mContactFlags;
    s32 absoluteSpeed;
    if (speed < 0) {
        absoluteSpeed = -speed;
    } else {
        absoluteSpeed = speed;
    }
    if ((contactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
        if (IsSameValueForAcceleration(mPower, SLOT_PLAYER_STATE_POWER_BLUE_SHELL)) {
            s32 blueShellTargetSpeed = mTargetSpeed;
            if (blueShellTargetSpeed != 0) {
                if (((speed ^ blueShellTargetSpeed) & 0x80000000) != 0) {
                    mSpeedPerCall = 0x100;
                    return;
                }
                if (blueShellTargetSpeed < 0) {
                    blueShellTargetSpeed = -blueShellTargetSpeed;
                }
                if (absoluteSpeed > blueShellTargetSpeed) {
                    mSpeedPerCall = 0x100;
                } else {
                    mSpeedPerCall = 0xe0;
                }
                return;
            }
            SlotPlayerFn squatFunc = HandlerForGroup12(HANDLER_ADVANCE_SQUAT9);
            if (IsFuncSameForAcceleration(&mCurrentFunc, &squatFunc)) {
                if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                    mSpeedPerCall = 0xe0;
                    return;
                }
            }
            mSpeedPerCall = 0x40;
            return;
        }
        s32 targetSpeed = mTargetSpeed;
        if (targetSpeed != 0) {
            if (((speed ^ targetSpeed) & 0x80000000) != 0) {
                mSpeedPerCall = gAccelerationTable.mUnderSurfaceBrakeAcceleration;
                return;
            }
            if (targetSpeed < 0) {
                targetSpeed = -targetSpeed;
            }
            if (absoluteSpeed > targetSpeed) {
                mSpeedPerCall = gAccelerationTable.mUnderSurfaceBrakeAcceleration;
            } else {
                mSpeedPerCall = gAccelerationTable.mUnderSurfaceAcceleration;
            }
            return;
        }
        SlotPlayerFn squatFunc = HandlerForGroup5(HANDLER_ADVANCE_SQUAT2);
        if (IsFuncSameForAcceleration(&mCurrentFunc, &squatFunc)) {
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
                mSpeedPerCall = gAccelerationTable.mUnderSurfaceAcceleration;
                return;
            }
        }
        mSpeedPerCall = gAccelerationTable.mUnderSurfaceNoTargetAcceleration;
        return;
    }
    if ((contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        SlotPlayerFn knockBackLightFunc = HandlerForGroup5(HANDLER_ADVANCE_KNOCK_BACK_LIGHT2);
        if (IsFuncSameForAcceleration(&mCurrentFunc, &knockBackLightFunc)) {
            mSpeedPerCall = gAccelerationTable.mBlockedSpeedPerCall;
            return;
        }
        if (IsSameValueForAcceleration(mKind, SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK)) {
            mSpeedPerCall = gAccelerationTable.mBlockedSpeedPerCall;
            return;
        }
        UpdateAccelerationOnGround();
        return;
    }
    UpdateAccelerationInAir();
}

void SlotPlayer::SetAccelerationFromTable() {
    mSpeedPerCall = gAccelerationTable.mAssignedSpeedPerCall;
}

static inline BOOL IsGiantForTargetSpeed(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

static inline BOOL IsKindPushForTargetSpeed(SlotPlayer *slotPlayer) {
    return slotPlayer->mKind == SLOT_PLAYER_KIND_PUSH;
}

static inline BOOL IsTinyForTargetSpeed(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_TINY;
}

static inline BOOL IsInvincibleTimerRunning(SlotPlayer *slotPlayer) {
    return gInvincibleTimers[slotPlayer->mOwnerSlot] != 0;
}

static inline BOOL IsSmallMagnitudeForTargetSpeed(s32 value) {
    if (value < 0) {
        value = -value;
    }
    return value < 0x800;
}

static inline BOOL HasSlopeSideChangeForTargetSpeed(u8 slopeSideChangeFlags) {
    return (u8) (slopeSideChangeFlags & 1) != 0;
}

void SlotPlayer::AdvanceTargetSpeedFromInput() {
    if ((mActionFlags & PLAYER_FLAG_CONTROL_LOCKED) != 0) {
        return;
    }
    if (mInputLockTimer != 0) {
        return;
    }
    s32 inputDirection = GetHorizontalDownBits();
    if (inputDirection != 0) {
        u8 facingIndex = gFacingByHorizontalBits[inputDirection];
        s32 facingSign = gSideSigns[facingIndex];
        if (IsGiantForTargetSpeed(this)) {
            s32 signedSpeed;
            if (mSpeedTableIndex == 1) {
                signedSpeed = mPowerRecord->mNoRunSpeedTableOne * facingSign;
            } else {
                signedSpeed = mPowerRecord->mNoRunSpeed * facingSign;
            }
            mTargetSpeed = MUL_FIXED12_ROUNDED(signedSpeed, mMainTileContact.LookupSlopeNormalScale(facingIndex));
        } else {
            if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0) {
                s32 moveSpeed = mMoveSpeed;
                s32 noRunSpeed;
                s32 runSpeed;
                if ((mMotionFlags & PLAYER_FLAG_SPIN_JUMP) != 0) {
                    mTargetSpeed = facingSign * 0x1800;
                } else {
                    if (mSpeedTableIndex == 1) {
                        noRunSpeed = mPowerRecord->mNoRunSpeedTableOne;
                        runSpeed = mPowerRecord->mRunSpeedTableOne;
                    } else {
                        switch (mFixedJumpFlag) {
                            case 1:
                                noRunSpeed = 0x1000;
                                runSpeed = 0x1400;
                                break;
                            case 0:
                            default:
                                noRunSpeed = mPowerRecord->mNoRunSpeed;
                                runSpeed = mPowerRecord->mRunSpeed;
                                break;
                        }
                    }
                    if (facingSign < 0) {
                        s32 negativeRunSpeed = -runSpeed;
                        if (moveSpeed <= negativeRunSpeed) {
                            mTargetSpeed = negativeRunSpeed;
                        } else if (IsRunKeyDown() != 0) {
                            mTargetSpeed = negativeRunSpeed;
                        } else {
                            if (mMoveSpeed < -noRunSpeed) {
                                mTargetSpeed = mMoveSpeed;
                            } else {
                                mTargetSpeed = -noRunSpeed;
                            }
                        }
                    } else if (moveSpeed >= runSpeed) {
                        mTargetSpeed = runSpeed;
                    } else if (IsRunKeyDown() != 0) {
                        mTargetSpeed = runSpeed;
                    } else {
                        s32 moveSpeedCopy = mMoveSpeed;
                        if (moveSpeedCopy > noRunSpeed) {
                            mTargetSpeed = moveSpeedCopy;
                        } else {
                            mTargetSpeed = noRunSpeed;
                        }
                    }
                }
            } else {
                if (IsKindPushForTargetSpeed(this)) {
                    if ((mActionFlags & 0x8000) != 0) {
                        s32 signedSpeed;
                        if (IsRunKeyDown() != 0 && (mActionFlags & 0x10000) == 0) {
                            signedSpeed = facingSign * 0x1900;
                            if ((mSurfaceFlags & 1) != 0) {
                                mTargetSpeed = signedSpeed;
                            } else {
                                mTargetSpeed =
                                    MUL_FIXED12_ROUNDED(signedSpeed, mMainTileContact.LookupSlopeRunScale(facingIndex));
                            }
                        } else {
                            if (mSpeedTableIndex == 1) {
                                signedSpeed = mPowerRecord->mNoRunSpeedTableOne * facingSign;
                            } else {
                                signedSpeed = mPowerRecord->mNoRunSpeed * facingSign;
                            }
                            if ((mSurfaceFlags & 1) != 0) {
                                mTargetSpeed = signedSpeed;
                            } else {
                                mTargetSpeed = MUL_FIXED12_ROUNDED(
                                    signedSpeed, mMainTileContact.LookupSlopeNormalScale(facingIndex));
                            }
                        }
                    } else {
                        s32 signedSpeed = facingSign * 0xc00;
                        if ((mSurfaceFlags & 1) != 0) {
                            mTargetSpeed = signedSpeed;
                        } else {
                            mTargetSpeed =
                                MUL_FIXED12_ROUNDED(signedSpeed, mMainTileContact.LookupSlopeNormalScale(facingIndex));
                        }
                    }
                } else {
                    s32 signedSpeed;
                    if ((mContactFlags & 0x800000) == 0 && IsRunKeyDown() != 0) {
                        if (mSpeedTableIndex == 1) {
                            signedSpeed = mPowerRecord->mRunSpeedTableOne * facingSign;
                        } else if (IsInvincibleTimerRunning(this)) {
                            signedSpeed = mPowerRecord->mInvincibleRunSpeed * facingSign;
                        } else {
                            signedSpeed = mPowerRecord->mRunSpeed * facingSign;
                        }
                        if ((mSurfaceFlags & 1) != 0) {
                            mTargetSpeed = signedSpeed;
                        } else {
                            mTargetSpeed =
                                MUL_FIXED12_ROUNDED(signedSpeed, mMainTileContact.LookupSlopeRunScale(facingIndex));
                        }
                    } else {
                        if (mSpeedTableIndex == 1) {
                            signedSpeed = mPowerRecord->mNoRunSpeedTableOne * facingSign;
                        } else {
                            signedSpeed = mPowerRecord->mNoRunSpeed * facingSign;
                        }
                        if ((mSurfaceFlags & 1) != 0) {
                            mTargetSpeed = signedSpeed;
                        } else {
                            mTargetSpeed =
                                MUL_FIXED12_ROUNDED(signedSpeed, mMainTileContact.LookupSlopeNormalScale(facingIndex));
                        }
                        if ((mContactFlags & 0x800000) != 0) {
                            s32 targetSpeed = mTargetSpeed;
                            s32 moveSpeedCopy = mMoveSpeed;
                            if (((moveSpeedCopy ^ targetSpeed) & 0x80000000) == 0) {
                                if (targetSpeed < 0 && moveSpeedCopy < targetSpeed) {
                                    mMoveSpeed = targetSpeed;
                                } else if (targetSpeed > 0 && moveSpeedCopy > targetSpeed) {
                                    mMoveSpeed = targetSpeed;
                                }
                            }
                        }
                    }
                }
                if ((mSurfaceFlags & 1) != 0) {
                    if (IsTinyForTargetSpeed(this)) {
                        mTargetSpeed = mTargetSpeed >> 1;
                    } else {
                        mTargetSpeed = mTargetSpeed >> 2;
                    }
                    s32 targetSpeed = mTargetSpeed;
                    s32 moveSpeedCopy = mMoveSpeed;
                    if (((moveSpeedCopy ^ targetSpeed) & 0x80000000) == 0) {
                        if (targetSpeed < 0 && moveSpeedCopy < targetSpeed) {
                            mMoveSpeed = targetSpeed;
                        } else if (targetSpeed > 0 && moveSpeedCopy > targetSpeed) {
                            mMoveSpeed = targetSpeed;
                        }
                    }
                }
            }
        }
    } else {
        BOOL shouldStop = IsSmallMagnitudeForTargetSpeed(mMoveSpeed);
        if (shouldStop) {
            shouldStop = HasSlopeSideChangeForTargetSpeed(mMainTileContact.mSlopeSideChangeFlags);
        }
        if (shouldStop) {
            mMoveSpeed = 0;
            mTargetSpeed = 0;
        } else if (mMainTileContact.IsOnClassThreeSlideSlope() != 0) {
            if (mMainTileContact.GetSlopeSide() != 0) {
                mTargetSpeed = -0x400;
            } else {
                mTargetSpeed = 0x400;
            }
        } else {
            mTargetSpeed = 0;
        }
    }
    if (mPower != SLOT_PLAYER_STATE_POWER_GIANT) {
        return;
    }
    if ((mContactFlags & 0x80000000) != 0) {
        if (mTargetSpeed < 0) {
            s32 speedLimit = -0x3000;
            mTargetSpeed = speedLimit;
            if (mMoveSpeed < speedLimit) {
                mMoveSpeed = speedLimit;
            }
        } else if (mTargetSpeed > 0) {
            s32 speedLimit = 0x3000;
            mTargetSpeed = speedLimit;
            if (mMoveSpeed > speedLimit) {
                mMoveSpeed = speedLimit;
            }
        }
    } else if ((mContactFlags & 0x4000000) != 0) {
        if (mTargetSpeed < 0) {
            s32 speedLimit = -0x2c00;
            mTargetSpeed = speedLimit;
            if (mMoveSpeed < speedLimit) {
                mMoveSpeed = speedLimit;
            }
        } else if (mTargetSpeed > 0) {
            s32 speedLimit = 0x2c00;
            mTargetSpeed = speedLimit;
            if (mMoveSpeed > speedLimit) {
                mMoveSpeed = speedLimit;
            }
        }
    }
}

static inline BOOL IsSameValueForScaledSpeed(s32 value, s32 expected) {
    return value == expected;
}

void SlotPlayer::AdvanceTargetSpeedScaledByInput() {
    s32 inputDirection = GetHorizontalDownBits();
    if (inputDirection != 0) {
        u8 facingIndex = gFacingByHorizontalBits[inputDirection];
        s32 speedBeforeScale;
        if (IsSameValueForScaledSpeed(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            speedBeforeScale = gSideSigns[facingIndex] * 0x1400;
        } else if (IsRunKeyDown() != 0) {
            speedBeforeScale = gSideSigns[facingIndex] * 0x1400;
        } else {
            speedBeforeScale = gSideSigns[facingIndex] << 12;
        }
        s32 inputScale = mMainTileContact.LookupSlopeNormalScale(facingIndex);
        mTargetSpeed = MUL_FIXED12_ROUNDED(speedBeforeScale, inputScale);
        return;
    }
    mTargetSpeed = 0;
}

void SlotPlayer::UpdateTargetSpeedInAir() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        mTargetSpeed = 0;
        return;
    }
    if (GetHorizontalDownBits() != 0) {
        if (IsSameValueForScaledSpeed(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            mTargetSpeed = mPowerRecord->mNoRunSpeed * gSideSigns[mFacing];
            return;
        }
        if (IsRunKeyDown() != 0) {
            mTargetSpeed = mPowerRecord->mRunSpeed * gSideSigns[mFacing];
            return;
        }
        mTargetSpeed = mPowerRecord->mNoRunSpeed * gSideSigns[mFacing];
        return;
    }
    mTargetSpeed = 0;
}

static inline BOOL IsFuncDifferentForMotion(SlotPlayerFn *firstFunc, SlotPlayerFn *secondFunc) {
    return *firstFunc != *secondFunc;
}

static inline BOOL IsFuncSameForMotion(SlotPlayerFn *firstFunc, SlotPlayerFn *secondFunc) {
    return !IsFuncDifferentForMotion(firstFunc, secondFunc);
}

static inline BOOL IsSameValueForCarryObject(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL HasLinkedObject(SlotPlayer *slotPlayer) {
    return slotPlayer->mLinkedObject != NULL;
}

void SlotPlayer::ClearTargetSpeed() {
    mTargetSpeed = 0;
}

void SlotPlayer::UpdateTargetSpeedByDirectionTable() {
    s32 inputDirection = GetHorizontalDownBits();
    if ((mContactFlags & SLOT_PLAYER_CONTACT_SINK_DRIFT_MASK) == 0) {
        return;
    }
    if (inputDirection != 0) {
        mTargetSpeed = gTargetSpeedByFacingTable[gFacingByHorizontalBits[inputDirection]];
        s32 targetSpeed = mTargetSpeed;
        s32 speed = mMoveSpeed;
        if (((speed ^ targetSpeed) & 0x80000000) != 0) {
            return;
        }
        if (targetSpeed < 0) {
            if (speed < targetSpeed) {
                mMoveSpeed = targetSpeed;
                return;
            }
        }
        if (targetSpeed > 0) {
            if (speed > targetSpeed) {
                mMoveSpeed = targetSpeed;
            }
        }
        return;
    }
    mMoveSpeed = 0;
    mTargetSpeed = 0;
}

void SlotPlayer::ReduceSpeedToLimit(s32 limit) {
    if (mSpeedLimitTimer == 0) {
        return;
    }
    s32 speed = mMoveSpeed;
    if (speed < 0) {
        s32 negativeLimit = -limit;
        if (speed >= negativeLimit) {
            return;
        }
        mMoveSpeed = speed + 0x800;
        if (mMoveSpeed > negativeLimit) {
            mMoveSpeed = negativeLimit;
        }
        return;
    }
    if (speed <= 0) {
        return;
    }
    if (speed <= limit) {
        return;
    }
    mMoveSpeed = speed - 0x800;
    if (mMoveSpeed < limit) {
        mMoveSpeed = limit;
    }
}

void SlotPlayer::UpdateTargetSpeedWithLimits() {
    if ((mPrevContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0) {
        mSpeedLimitTimer = SLOT_PLAYER_SPEED_LIMIT_FRAMES;
    }
    if (IsSameValueForCarryObject(mPower, SLOT_PLAYER_STATE_POWER_BLUE_SHELL) != 0) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
            ReduceSpeedToLimit(0xd80);
            SlotPlayerFn firstHandler = HandlerForGroup12(HANDLER_ADVANCE_SQUAT10);
            if (IsFuncSameForMotion(&mCurrentFunc, &firstHandler)) {
                mTargetSpeed = 0;
                return;
            }
            if (GetHorizontalDownBits() == 0) {
                mTargetSpeed = 0;
                return;
            }
            mTargetSpeed = gSideSigns[mFacing] * 0xd80;
            return;
        }
        ReduceSpeedToLimit(0x1b00);
        if (GetHorizontalDownBits() == 0) {
            mTargetSpeed = 0;
            return;
        }
        mTargetSpeed = gSideSigns[mFacing] * 0x1b00;
        return;
    }
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        ReduceSpeedToLimit(mPowerRecord->mSpeedLimit);
        SlotPlayerFn secondHandler = HandlerForGroup5(HANDLER_ADVANCE_SQUAT3);
        if (IsFuncSameForMotion(&mCurrentFunc, &secondHandler)) {
            mTargetSpeed = 0;
            return;
        }
        if (GetHorizontalDownBits() == 0) {
            mTargetSpeed = 0;
            return;
        }
        mTargetSpeed = mPowerRecord->mSpeedLimit * gSideSigns[mFacing];
        return;
    }
    ReduceSpeedToLimit(0x1200);
    if (GetHorizontalDownBits() == 0) {
        mTargetSpeed = 0;
        return;
    }
    mTargetSpeed = gSideSigns[mFacing] * 0x1200;
}

void SlotPlayer::UpdateTargetSpeed() {
    if ((mMotionFlags & (PLAYER_FLAG_WALL_JUMP_RISING | PLAYER_FLAG_IN_BLUE_SHELL)) != 0) {
        return;
    }
    if ((mActionFlags & PLAYER_FLAG_CONTROL_LOCKED) != 0) {
        return;
    }
    if ((mContactFlags & SLOT_PLAYER_CONTACT_SINK_DRIFT_MASK) != 0) {
        UpdateTargetSpeedByDirectionTable();
        return;
    }
    if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
        UpdateTargetSpeedWithLimits();
        return;
    }
    if ((mMotionFlags & 0x10) != 0) {
        UpdateTargetSpeedInAir();
    } else {
        AdvanceTargetSpeedFunc();
    }
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        return;
    }
    s32 speed = mMoveSpeed;
    s32 absoluteSpeed;
    if (speed < 0) {
        absoluteSpeed = -speed;
    } else {
        absoluteSpeed = speed;
    }
    if (absoluteSpeed > mPowerRecord->mRunSpeed) {
        if (speed < 0) {
            mMoveSpeed = -mPowerRecord->mRunSpeed;
        } else {
            mMoveSpeed = mPowerRecord->mRunSpeed;
        }
    }
}

void SlotPlayer::UpdateTargetSpeedToMaximum() {
    if ((mMotionFlags & 0x1000) != 0) {
        mTargetSpeed = MUL_FIXED12_ROUNDED(mPowerRecord->mRunSpeed, 0x1800);
        mMoveSpeed = MUL_FIXED12_ROUNDED(mMoveSpeed, 0x1800);
        s32 targetSpeed = mTargetSpeed;
        if (targetSpeed < 0) {
            if (mMoveSpeed < targetSpeed) {
                mMoveSpeed = targetSpeed;
            }
        } else {
            if (mMoveSpeed > targetSpeed) {
                mMoveSpeed = targetSpeed;
            }
        }
        return;
    }
    if (IsSameValueForCarryObject(mPower, SLOT_PLAYER_STATE_POWER_GIANT) != 0) {
        mTargetSpeed = mPowerRecord->mTargetSpeedNoRunKey;
        return;
    }
    if (IsRunKeyDown() != 0) {
        mTargetSpeed = mPowerRecord->mRunSpeed;
    } else {
        mTargetSpeed = mPowerRecord->mTargetSpeedNoRunKey;
    }
}

void SlotPlayer::UpdateTargetVerticalSpeed() {
    if ((mActionFlags & PLAYER_FLAG_SKIP_VERTICAL_TARGET) != 0) {
        return;
    }
    if (IsSameValueForCarryObject(mKind, 3) != 0) {
        mVerticalTarget = 0;
        return;
    }
    if (IsDeathStarted(mOwnerSlot) != 0) {
        mVerticalTarget = -0x4000;
        return;
    }
    SlotPlayerFn groundPoundFunc = HandlerForGroup13(HANDLER_ADVANCE_GROUND_POUND4);
    if (IsFuncSameForMotion(&mCurrentFunc, &groundPoundFunc)) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
            mVerticalTarget = -0x3000;
        } else {
            mVerticalTarget = -0x6000;
        }
        return;
    }
    if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
        if ((gCourseSetupFlags & 8) != 0) {
            mVerticalTarget = 0x1000;
            return;
        }
        if ((mStatusFlags & 0x80000) != 0 || HasLinkedObject(this)) {
            mVerticalTarget = 0x1000;
            return;
        }
        if (IsJumpMaskDown() != 0) {
            mVerticalTarget = -0x800;
        } else {
            mVerticalTarget = -0x1800;
        }
        return;
    }
    SlotPlayerFn spinJumpFunc = HandlerForGroup12(HANDLER_ADVANCE_SPIN_JUMP4);
    if (IsFuncSameForMotion(&mCurrentFunc, &spinJumpFunc)) {
        if ((mActionFlags & PLAYER_FLAG_SPIN_JUMP_DIVING) != 0) {
            mVerticalTarget = -0x4000;
        } else {
            mVerticalTarget = -0xc00;
        }
        return;
    }
    SlotPlayerFn swimFunc = HandlerForGroup6(HANDLER_ADVANCE_SWIM2);
    const s32 *verticalSpeedTable;
    if (IsFuncSameForMotion(&mCurrentFunc, &swimFunc)) {
        verticalSpeedTable = gVerticalTargetTables[0];
    } else {
        verticalSpeedTable = mVerticalTargetTable;
    }
    if ((mMotionFlags & PLAYER_FLAG_WALL_SLIDE_OR_JUMP) != 0) {
        mVerticalTarget = verticalSpeedTable[2];
        return;
    }
    if ((mActionFlags & PLAYER_FLAG_GIANT_IN_AIR) != 0) {
        mVerticalTarget = verticalSpeedTable[4];
        return;
    }
    if (mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        SlotPlayerFn tinySwimFunc = HandlerForGroup12(HANDLER_ADVANCE_SWIM9);
        if (!IsFuncSameForMotion(&mCurrentFunc, &tinySwimFunc)) {
            mVerticalTarget = -0x2800;
            return;
        }
    }
    mVerticalTarget = verticalSpeedTable[0];
}

static inline BOOL IsCurrentFuncEqualForCarry(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return IsFuncSameForMotion(&slotPlayer->mCurrentFunc, &compareFunc);
}

void SlotPlayer::UpdateGravityByRiseOrFall() {
    if (mVelocity.y > 0) {
        mVerticalAcceleration = mVerticalAccelerationTable[8];
        return;
    }
    if ((mActionFlags & PLAYER_FLAG_SPIN_JUMP_DIVING) != 0) {
        mVerticalAcceleration = -0x400;
    } else {
        mVerticalAcceleration = mVerticalAccelerationTable[7];
    }
}

void SlotPlayer::UpdateGravityByFastRise() {
    if (mVelocity.y > 0x1800) {
        mVerticalAcceleration = mVerticalAccelerationTable[1];
        return;
    }
    UpdateGravityBySlowFall();
}

void SlotPlayer::UpdateGravityByRiseBands() {
    if ((mActionFlags & PLAYER_FLAG_GIANT_IN_AIR) != 0) {
        s32 verticalSpeed = mVelocity.y;
        if (verticalSpeed > 0x2800) {
            mVerticalAcceleration = mVerticalAccelerationTable[13];
            return;
        }
        if (verticalSpeed > 0x1800) {
            mVerticalAcceleration = mVerticalAccelerationTable[14];
        } else {
            mVerticalAcceleration = mVerticalAccelerationTable[12];
        }
        return;
    }
    s32 verticalSpeed = mVelocity.y;
    if (verticalSpeed > 0x2800) {
        mVerticalAcceleration = mVerticalAccelerationTable[1];
        return;
    }
    if (verticalSpeed > 0x1800) {
        mVerticalAcceleration = mVerticalAccelerationTable[2];
        return;
    }
    UpdateGravityBySlowFall();
}

void SlotPlayer::UpdateGravityByFallBand() {
    if (mVelocity.y <= 0x1800) {
        mStatusFlags &= ~PLAYER_FLAG_IGNORE_JUMP_KEY;
    }
    if ((mActionFlags & PLAYER_FLAG_GIANT_IN_AIR) != 0) {
        s32 verticalSpeed = mVelocity.y;
        if (verticalSpeed < 0 && verticalSpeed > -0x2000) {
            mVerticalAcceleration = mVerticalAccelerationTable[15];
            return;
        }
        mVerticalAcceleration = mVerticalAccelerationTable[12];
        return;
    }
    UpdateGravityBySlowFall();
}

static inline BOOL IsSmallNegativeForSlowFall(s32 value) {
    BOOL isInRange = FALSE;
    if (value < 0) {
        if (value > -0x2000) {
            isInRange = TRUE;
        }
    }
    return isInRange;
}

void SlotPlayer::UpdateGravityBySlowFall() {
    u32 verticalSpeed;
    verticalSpeed = mVelocity.y;
    mVerticalAcceleration = (IsSmallNegativeForSlowFall(verticalSpeed) != 0) ? (mVerticalAccelerationTable[3])
                                                                             : (mVerticalAccelerationTable[0]);
}

void SlotPlayer::UpdateGravityInAir() {
    if (mNoGravityTimer != 0) {
        mVerticalAcceleration = 0;
        return;
    }
    SlotPlayerFn swimFunc = HandlerForGroup12(HANDLER_ADVANCE_SWIM10);
    if (IsFuncSameForMotion(&mCurrentFunc, &swimFunc)) {
        mVerticalAcceleration = gVerticalAccelerationTables[0][0];
        return;
    }
    SlotPlayerFn spinJumpFunc = HandlerForGroup12(HANDLER_ADVANCE_SPIN_JUMP5);
    if (IsFuncSameForMotion(&mCurrentFunc, &spinJumpFunc)) {
        UpdateGravityByRiseOrFall();
        return;
    }
    if ((mStatusFlags & PLAYER_FLAG_ALWAYS_FALL_BAND) != 0) {
        UpdateGravityByFallBand();
        return;
    }
    if ((mMotionFlags & PLAYER_FLAG_FAST_RISE) != 0) {
        UpdateGravityByFastRise();
        return;
    }
    if ((mStatusFlags & PLAYER_FLAG_ALWAYS_RISE_BANDS) != 0) {
        UpdateGravityByRiseBands();
        return;
    }
    if ((mStatusFlags & PLAYER_FLAG_IGNORE_JUMP_KEY) == 0 && IsJumpKeyDown() != 0) {
        UpdateGravityByRiseBands();
        return;
    }
    UpdateGravityByFallBand();
}

void SlotPlayer::UpdateGravityByFallLimit() {
    if (mVelocity.y < 0) {
        if (mVelocity.y < mVerticalTarget) {
            mVerticalAcceleration = mVerticalAccelerationTable[6];
        } else {
            mVerticalAcceleration = mVerticalAccelerationTable[5];
        }
        return;
    }
    mVerticalAcceleration = mVerticalAccelerationTable[4];
}

void SlotPlayer::UpdateGravity() {
    if ((mActionFlags & PLAYER_FLAG_SKIP_GRAVITY) != 0) {
        return;
    }
    if ((mActionFlags & PLAYER_FLAG_ZERO_VERTICAL_ACCELERATION) != 0) {
        mVerticalAcceleration = 0;
        return;
    }
    if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
        UpdateGravityByFallLimit();
        return;
    }
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        mVerticalAcceleration = *mVerticalAccelerationTable;
        return;
    }
    UpdateGravityInAir();
}

s32 SlotPlayer::AdvanceFacingAngleToward(s32 targetAngle, s32 rate) {
    return ApproachTargetAngleByDivisor(&mRotation.mAngleY, targetAngle, rate, 0x2000, 0x400);
}

BOOL SlotPlayer::TryCarryObject(ColliderObject *objectToCarry) {
    if (objectToCarry == NULL) {
        return FALSE;
    }
    if (IsSameValueForCarryObject(mPower, SLOT_PLAYER_STATE_POWER_GIANT) != 0 ||
        IsSameValueForCarryObject(mPower, SLOT_PLAYER_STATE_POWER_TINY) != 0) {
        return FALSE;
    }
    if (IsSameValueForCarryObject(objectToCarry->mGroup, 1) != 0) {
        SlotPlayer *carriedPlayer = (SlotPlayer *) objectToCarry;
        if (IsSameValueForCarryObject(carriedPlayer->mKind, 0) == 0 &&
            IsSameValueForCarryObject(carriedPlayer->mKind, SLOT_PLAYER_KIND_PUSH) == 0) {
            return FALSE;
        }
        if (IsSameValueForCarryObject(mKind, 0) == 0 && IsSameValueForCarryObject(mKind, SLOT_PLAYER_KIND_PUSH) == 0) {
            return FALSE;
        }
        if (!HasLinkedObject(this)) {
            if (IsCurrentFuncEqualForCarry(this, HandlerForGroup12(HANDLER_ADVANCE_GROUND_MOVE45)) ||
                IsCurrentFuncEqualForCarry(this, HandlerForGroup7(HANDLER_ADVANCE_PUSH)) ||
                IsCurrentFuncEqualForCarry(this, HandlerForGroup7(HANDLER_ADVANCE_FALL9))) {
                s32 carryKeyState;
                if (gKeySetting == 3) {
                    carryKeyState = mCarryKeyTimer;
                } else {
                    carryKeyState = IsCarryKeyDownSettingOneOrTwo();
                }
                if (carryKeyState != 0) {
                    LinkObjectAndStartCarry(objectToCarry, 0);
                    return TRUE;
                }
            }
        }
    } else {
        if (!HasLinkedObject(this)) {
            if (IsCurrentFuncEqualForCarry(this, HandlerForGroup7(HANDLER_ADVANCE_SWIM4))) {
                if (IsSameValueForCarryObject(objectToCarry->mCarryKind, 2) == 0) {
                    if (IsCarryKeyDownSettingTwo() != 0) {
                        LinkObjectAndStartCarry(objectToCarry, 0);
                        return TRUE;
                    }
                }
            } else {
                if (IsCurrentFuncEqualForCarry(this, HandlerForGroup7(HANDLER_ADVANCE_GROUND_MOVE15)) ||
                    IsCurrentFuncEqualForCarry(this, HandlerForGroup7(HANDLER_ADVANCE_PUSH2)) ||
                    IsCurrentFuncEqualForCarry(this, HandlerForGroup15(HANDLER_ADVANCE_FALL33))) {
                    if (IsCarryKeyDownSettingTwo() != 0) {
                        LinkObjectAndStartCarry(objectToCarry, 0);
                        return TRUE;
                    }
                }
            }
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryLinkObjectToZeroAnimation(ReactiveObject *objectToLink) {
    if (IsSameValueForCarryObject(mPower, SLOT_PLAYER_STATE_POWER_TINY) != 0 && !HasLinkedObject(this)) {
        SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_ANIMATION_ZERO_AND_SKIP_MOVEMENT3), 0);
        LinkObject(objectToLink);
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayer::TryUnlinkFromZeroAnimation() {
    SlotPlayerFn comparedFunc = HandlerForGroup12(HANDLER_ADVANCE_ANIMATION_ZERO_AND_SKIP_MOVEMENT2);
    if (!IsFuncSameForMotion(&mCurrentFunc, &comparedFunc)) {
        return FALSE;
    }
    LinkObject(NULL);
    SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_FALL32), 0);
    return TRUE;
}

BOOL SlotPlayer::TryLinkObjectToMonkeyWait(ReactiveObject *objectToLink) {
    if (HasLinkedObject(this)) {
        return FALSE;
    }
    SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_MONKEY_START_AND_WAIT_RIGHT2), 0);
    LinkObject(objectToLink);
    return TRUE;
}

BOOL SlotPlayer::TryUnlinkFromMonkeyWait() {
    SlotPlayerFn comparedFunc = HandlerForGroup7(HANDLER_ADVANCE_MONKEY_START_AND_WAIT_RIGHT);
    if (!IsFuncSameForMotion(&mCurrentFunc, &comparedFunc)) {
        return FALSE;
    }
    LinkObject(NULL);
    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_FALL27), 0);
    return TRUE;
}

BOOL SlotPlayer::TryEnterCarriedStateAtPoint(ReactiveObject *objectToLink, Vector *anchorPoint, s32 firstAngle,
                                             s16 facingAngle) {
    if (!HasLinkedObject(this)) {
        mGuidedByObjectState.mAnchorPos.x = anchorPoint->x;
        mGuidedByObjectState.mAnchorPos.y = anchorPoint->y;
        mGuidedByObjectState.mAnchorPos.z = anchorPoint->z;
        PlaceAtOffsetFromPointWithAngles(anchorPoint, firstAngle, facingAngle);
        SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_SHOOT_POSE2), 0);
        LinkObject(objectToLink);
        return TRUE;
    }
    if (mLinkedObject != objectToLink) {
        return FALSE;
    }
    PlaceAtOffsetFromPointWithAngles(anchorPoint, firstAngle, facingAngle);
    return TRUE;
}

void SlotPlayer::PlaceAtOffsetFromPointWithAngles(Vector *anchorPoint, s32 firstAngle, s16 facingAngle) {
    mRotation.mAngleX = 0x4000 - firstAngle;
    mRotation.mAngleY = facingAngle;
    s32 distance = 0x8000;
    u16 angleXBits = mRotation.mAngleX;
    u16 angleYBits = mRotation.mAngleY;
    s32 sineX = FX_SinIdx(angleXBits);
    s32 cosineX = FX_CosIdx(angleXBits);
    s32 offsetY = MUL_FIXED12_ROUNDED(cosineX, -distance);
    s32 reach = MUL_FIXED12_ROUNDED(sineX, distance);
    s32 sineY = FX_SinIdx(angleYBits);
    s32 cosineY = FX_CosIdx(angleYBits);
    s32 offsetZ = MUL_FIXED12_ROUNDED(reach, cosineY);
    s32 offsetX = MUL_FIXED12_ROUNDED(reach, sineY);
    mPos.SetComponents(anchorPoint->x + offsetX, anchorPoint->y + offsetY, anchorPoint->z + offsetZ);
}

BOOL SlotPlayer::TryLaunchFromCarriedState(ReactiveObject *reactiveObject, s32 speed, s32 firstAngle, s16 facingAngle,
                                           s32 useShootFlight, s32 unreadWord, s16 verticalHoldFrameCount) {
    SlotPlayerFn shootPoseFunc = HandlerForGroup12(HANDLER_ADVANCE_SHOOT_POSE);
    if (IsFuncSameForMotion(&mCurrentFunc, &shootPoseFunc)) {
        ShootLaunch launch;
        launch.mSpeed = speed;
        launch.mUnk_04 = unreadWord;
        launch.mAngleX = 0x4000 - firstAngle;
        launch.mAngleY = facingAngle;
        launch.mUnk_0c = verticalHoldFrameCount;
        LinkObject(NULL);
        if (useShootFlight != 0) {
            StartShootFlightAction(this, &launch);
        } else {
            SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_SHOOT_FLIGHT), (s32) &launch);
        }
        return TRUE;
    }
    return FALSE;
}

static inline BOOL IsSameValueForDamageChecks(s32 value, s32 expected) {
    return value == expected;
}

BOOL SlotPlayer::TryEnterAttachedState() {
    SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_TREE_OR_ROPE_CLIMB), 0);
    return TRUE;
}

BOOL SlotPlayer::TryJumpWithSpeedAndTimer(s32 jumpSpeed, s16 noGravityFrames, u8 inputLockFrames, u8 soundFlag,
                                          u8 refreshChain, s8 jumpKind) {
    BOOL didJump = TryJumpWithSpeed(jumpSpeed, noGravityFrames, soundFlag, refreshChain, jumpKind);
    if (didJump != 0) {
        mInputLockTimer = inputLockFrames;
        return TRUE;
    }
    return FALSE;
}

static inline BOOL IsNonZeroForDamageChecks(s32 value) {
    return value != 0;
}

BOOL SlotPlayer::TryJumpWithSpeed(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain, s8 jumpKind) {
    if (mActionsBlocked != 0 || (mStatusFlags & (PLAYER_FLAG_NO_JUMP_OR_SWIM | PLAYER_FLAG_CARRIED_BY_JUGEM)) != 0) {
        return FALSE;
    }
    switch (mKind) {
        case SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK:
        case SLOT_PLAYER_KIND_DEATH:
        case SLOT_PLAYER_KIND_GUIDED:
        case SLOT_PLAYER_KIND_SHOOT_OR_APPROACH:
            return FALSE;
        default:
            break;
    }
    return TryStartJumpWithSpeed(jumpSpeed, noGravityFrames, soundFlag, refreshChain, jumpKind);
}

static inline BOOL IsCurrentFuncEqualForDamageChecks(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return slotPlayer->mCurrentFunc == compareFunc;
}

BOOL SlotPlayer::TryJumpWithSpeedKeepingShell(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain,
                                              s8 jumpKind) {
    if (mActionsBlocked != 0 || (mStatusFlags & (PLAYER_FLAG_NO_JUMP_OR_SWIM | PLAYER_FLAG_CARRIED_BY_JUGEM)) != 0) {
        return FALSE;
    }
    switch (mKind) {
        case SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK:
        case SLOT_PLAYER_KIND_DEATH:
        case SLOT_PLAYER_KIND_GUIDED:
        case SLOT_PLAYER_KIND_SHOOT_OR_APPROACH:
            return FALSE;
        default:
            break;
    }
    if ((mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
        mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
        mNoGravityTimer = noGravityFrames;
        if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup9(HANDLER_ADVANCE_BLUE_SHELL_SLIDE6)) != 0) {
            mVelocity.y = jumpSpeed;
        } else {
            mVelocity.y = jumpSpeed;
            SetCurrentFunc(HandlerForGroup6(HANDLER_ADVANCE_BLUE_SHELL_SLIDE4), 0);
        }
        return TRUE;
    }
    return TryStartJumpWithSpeed(jumpSpeed, noGravityFrames, soundFlag, refreshChain, jumpKind);
}

BOOL SlotPlayer::TryStartJumpWithSpeed(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain, s8 jumpKind) {
    JumpStartParams record;
    if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup9(HANDLER_ADVANCE_WALL_WALK3)) != 0) {
        mFixedJumpFlag = 1;
    }
    if (mFixedJumpFlag != 0) {
        jumpKind = 6;
        jumpSpeed = 0x3008;
    }
    if (IsDeathStarted(mOwnerSlot) == 0) {
        mJumpChainTimer = 0;
        if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup13(HANDLER_ADVANCE_FALL30)) != 0) {
            mActionFlags &= ~PLAYER_FLAG_THROWN_AWAY;
            if (jumpSpeed != 0) {
                record.mJumpSpeed = jumpSpeed;
                record.mWithSound = soundFlag;
                record.mRefreshChain = refreshChain;
                record.mForceSpeed = 0;
                record.mJumpKind = jumpKind;
                StartJumpWithParams(this, &record);
            } else {
                StartJumpWithParams(this, NULL);
            }
        } else if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup9(HANDLER_ADVANCE_ADD_PROJECTILE2)) != 0) {
            mVelocity.y = jumpSpeed;
            if (soundFlag != 0) {
                StartSoundByPower();
            }
        } else if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup10(HANDLER_ADVANCE_SPIN_JUMP3)) != 0) {
            SpinJumpStartParams speedRecord(jumpSpeed, mSpinAnglePerCall, soundFlag);
            TryEnterSpinJumpWithParams(this, &speedRecord);
        } else {
            mActionFlags &= ~PLAYER_FLAG_THROWN_AWAY;
            record.mJumpSpeed = jumpSpeed;
            record.mWithSound = soundFlag;
            record.mRefreshChain = refreshChain;
            record.mForceSpeed = 0;
            record.mJumpKind = jumpKind;
            SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_FALL28), (s32) &record);
        }
        mMotionFlags &= ~PLAYER_FLAG_FAST_RISE;
        mStatusFlags &= ~PLAYER_FLAG_ALWAYS_RISE_BANDS;
        mContactFlags &= ~SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
        mNoGravityTimer = noGravityFrames;
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayer::TryForceJumpWithSpeed(s32 jumpSpeed) {
    SpinJumpStartParams record(jumpSpeed, 0x1000, 1);
    return TryEnterSpinJumpWithParams(this, &record);
}

BOOL TryEnterSpinJumpWithParams(SlotPlayer *object, SpinJumpStartParams *record) {
    object->UnlinkObjectIfLinked();
    if (IsCurrentFuncEqualForDamageChecks(object, SlotPlayer::HandlerForGroup12(HANDLER_ADVANCE_SPIN_JUMP6)) != 0) {
        StartSpinJumpWithParams(object, record);
    } else {
        object->SetCurrentFunc(SlotPlayer::HandlerForGroup10(HANDLER_ADVANCE_SPIN_JUMP2), (s32) record);
    }
    return TRUE;
}

BOOL SlotPlayer::TryStartSpinJumpWithSound() {
    SpinJumpStartParams record;
    if ((mActionFlags & PLAYER_FLAG_DRIVEN_POS_X_AND_ANGLE) != 0 && mDrivenAnglePerCall != 0) {
        record.mJumpSpeed = 0x6000;
        record.mSpinAnglePerCall = 0x1200;
        record.mWithSound = 1;
        if (TryEnterSpinJumpWithParams(this, &record) != 0) {
            StartSoundStacked(gSpinJumpSoundIds[mTableSetIndex], &mPos);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryEnterGuidedThenPrevFuncState() {
    UnlinkObjectIfLinked();
    ClearRideIdAndFlag();
    SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_GUIDED_THEN_PREV_FUNC), 0);
    return TRUE;
}

BOOL SlotPlayer::TryEnterGuidedByObjectState() {
    UnlinkObjectIfLinked();
    ClearRideIdAndFlag();
    SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_GUIDED_THEN_SPIN_JUMP), 0);
    return TRUE;
}

void SlotPlayer::ClearRideIdAndFlag() {
    mRideId = 0;
    mStatusFlags &= ~PLAYER_FLAG_HORIZONTAL_INPUT_CLEARED;
}

void SlotPlayer::RequestPowerOneForListedPowers() {
    switch (mPower) {
        case SLOT_PLAYER_STATE_POWER_PROJECTILE:
        case SLOT_PLAYER_STATE_POWER_GIANT:
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
        case 6:
            TryRequestPower(1);
            return;
        default:
            TryRequestPower(0);
            return;
    }
}

BOOL SlotPlayer::StartKnockBack(ColliderObject *other, s32 knockBackSpeedX, s32 knockBackSpeedY) {
    KnockBackStartParams record(knockBackSpeedX, knockBackSpeedY);
    if (other != NULL) {
        s32 distanceAhead = (other->mPos.x - mPos.x) * gSideSigns[mFacing];
        if (distanceAhead < 0) {
            record.mVariant = 1;
        } else {
            record.mVariant = 0;
        }
    } else {
        record.mVariant = 0;
    }
    mRotation.mAngleY = ComputeFacingAngle(mFacing);
    SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_KNOCK_BACK), (s32) &record);
    return TRUE;
}

void SlotPlayer::UnlinkObject() {
    ColliderObject *linkedObject = mLinkedObject;
    if (IsNonZeroForDamageChecks((s32) linkedObject) != 0) {
        if (IsSameValueForDamageChecks(linkedObject->mGroup, WORLD_OBJECT_GROUP_REACTIVE_OBJECT) != 0) {
            ReactiveObject *thrownObject = (ReactiveObject *) linkedObject;
            thrownObject->mThrowRequestBits |= 1;
            thrownObject->mThrowFacing = mFacing;
        }
        TryUnlinkObject(this, mLinkedObject);
    }
}

void SlotPlayer::UnlinkObjectIfLinked() {
    if (IsNonZeroForDamageChecks((s32) mLinkedObject) != 0) {
        UnlinkObject();
    }
}

BOOL SlotPlayer::TryStartDamageReaction(ColliderObject *other, s32 knockBackSpeedX, s32 knockBackSpeedY,
                                        s32 reactionKind) {
    switch (mKind) {
        case SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK:
        case SLOT_PLAYER_KIND_DEATH:
            return FALSE;
    }
    if ((mStatusFlags & PLAYER_FLAG_ROUND_WON) == 0) {
        UnlinkObjectIfLinked();
        switch (reactionKind) {
            case SLOT_PLAYER_REACTION_DEATH_RISE_SOUND:
                SetActionFunc(HandlerForGroup10(HANDLER_ADVANCE_DEATH_RISE_WITH_SOUND), 0);
                break;
            case SLOT_PLAYER_REACTION_E_SHOCK_DAMAGE:
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_E_SHOCK_THEN_DAMAGE), 0);
                break;
            case SLOT_PLAYER_REACTION_DEATH_POWER_CHANGE:
                SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_DEATH_AFTER_POWER_CHANGE), 0);
                break;
            case SLOT_PLAYER_REACTION_DEATH:
                SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_DEATH2), 0);
                break;
            case SLOT_PLAYER_REACTION_DEATH_FIXED_DEPTH:
                SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_DEATH_AT_FIXED_DEPTH2), 0);
                break;
            default: {
                s32 power = mPower;
                if (power == 0 || power == SLOT_PLAYER_STATE_POWER_TINY) {
                    SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_DEATH3), 0);
                } else {
                    RemoveCoinsCreateSecondPickupCoin(0, 0);
                    RequestPowerOneForListedPowers();
                    if (reactionKind == SLOT_PLAYER_REACTION_KNOCK_BACK) {
                        StartKnockBack(other, knockBackSpeedX, knockBackSpeedY);
                    } else {
                        mInvulnerableTimer = SLOT_PLAYER_POWER_LOSS_INVULNERABLE;
                        if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup12(HANDLER_ADVANCE_BURIED)) != 0) {
                            SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_BURIED_DAMAGE), 0);
                        }
                    }
                }
                NopSlotPlayer();
                break;
            }
        }
        mMotionFlags |= PLAYER_FLAG_DAMAGE_REACTION_STARTED;
        ClearEShockFlag();
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayer::TryTakeDamage(ColliderObject *other, s32 knockBackSpeedX, u32 knockBackSpeedY, s32 reactionKind) {
    if (mPower != mRequestedPower || mPowerChangeState != 0) {
        return FALSE;
    }
    if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup12(HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION5)) !=
            0 ||
        IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup10(HANDLER_ADVANCE_ANIMATION_ZERO_AND_SKIP_MOVEMENT)) !=
            0) {
        return FALSE;
    }
    if (IsAnyInvulnerableTimerRunning() == 0 && (mStatusFlags & PLAYER_FLAG_NO_DAMAGE) == 0 &&
        IsNonZeroForDamageChecks(gInvincibleTimers[mOwnerSlot]) == 0 &&
        IsSameValueForDamageChecks(mPower, SLOT_PLAYER_STATE_POWER_GIANT) == 0) {
        return TryStartDamageReaction(other, knockBackSpeedX, knockBackSpeedY, reactionKind);
    }
    return FALSE;
}

BOOL SlotPlayer::StartSquatOrClearUpwardSpeed() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_SQUAT_STOOP_THEN_RISE), 0);
    } else if (mVelocity.y > 0) {
        mVelocity.y = 0;
    }
    return FALSE;
}

BOOL SlotPlayer::KnockBackOrNudgeLight(PlaneVector *knockBackVector) {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        UnlinkObjectIfLinked();
        StartSoundStacked(0x150, &mPos);
        SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_KNOCK_BACK_LIGHT), (s32) knockBackVector);
    } else {
        s32 nudgeSpeed = knockBackVector->mX < 0 ? -0x2800 : 0x2800;
        mMoveSpeed = nudgeSpeed;
        mTargetSpeed = nudgeSpeed;
    }
    return FALSE;
}

BOOL SlotPlayer::KnockBackOrNudgeHeavy(PlaneVector *knockBackVector) {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        TryKnockBackHeavy(knockBackVector, 0);
    } else {
        s32 nudgeSpeed = knockBackVector->mX < 0 ? -0x3400 : 0x3400;
        mMoveSpeed = nudgeSpeed;
        mTargetSpeed = nudgeSpeed;
    }
    return FALSE;
}

BOOL SlotPlayer::TryKnockBackHeavy(PlaneVector *knockBackVector, s32 losesUpToThreeCoins) {
    s32 handlerArguments[2];
    if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup12(HANDLER_ADVANCE_KNOCK_BACK_HEAVY)) != 0) {
        return FALSE;
    }
    UnlinkObjectIfLinked();
    StartSoundStacked(0x151, &mPos);
    handlerArguments[0] = (s32) knockBackVector;
    handlerArguments[1] = losesUpToThreeCoins;
    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_KNOCK_BACK_HEAVY2), (s32) handlerArguments);
    return TRUE;
}

BOOL SlotPlayer::TryKnockBackLight(PlaneVector *knockBackVector) {
    if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup12(HANDLER_ADVANCE_KNOCK_BACK_LIGHT4)) != 0) {
        return FALSE;
    }
    UnlinkObjectIfLinked();
    StartSoundStacked(0x150, &mPos);
    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_KNOCK_BACK_LIGHT3), (s32) knockBackVector);
    return TRUE;
}

s32 StartKnockBackLightGrounded(SlotPlayer *object, s32 argument) {
    object->UnlinkObjectIfLinked();
    object->StartSoundStacked(0x150, &object->mPos);
    object->mContactFlags |= SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
    object->mVelocity.y = 0;
    object->SetCurrentFunc(SlotPlayer::HandlerForGroup12(HANDLER_ADVANCE_KNOCK_BACK_LIGHT5), argument);
    return 0;
}

BOOL SlotPlayer::IsFreeOfPinnedStates() {
    if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup12(HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE3)) == 0 &&
        IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup12(HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION6)) ==
            0 &&
        IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup10(HANDLER_ADVANCE_NET_ATTACK)) == 0) {
        if (IsSameValueForDamageChecks(mIsContactRefreshEnabled, 1) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

void SlotPlayer::SetTargetPosAndFlag(Vector *point) {
    mMotionFlags |= PLAYER_FLAG_GOAL_POLE_GRABBED;
    mTargetPos.x = point->x;
    mTargetPos.y = point->y;
    mTargetPos.z = point->z;
}

void SlotPlayer::FlagSelfAndOtherSlotObject() {
    mStatusFlags |= PLAYER_FLAG_ROUND_WON;
    SlotPlayer *otherSlotObject;
    if (mOwnerSlot == 0) {
        otherSlotObject = GetObjectBySlot(1);
    } else {
        otherSlotObject = GetObjectBySlot(0);
    }
    otherSlotObject->mExtraFlags |= PLAYER_FLAG_ROUND_LOST;
}

BOOL SlotPlayer::TryEnterGroundedState() {
    if (mMoveSpeed > 0 || (mSurfaceFlags & SLOT_PLAYER_SURFACE_LEFT_BOUND) == 0) {
        u32 contactFlags = mContactFlags;
        if ((contactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0 &&
            (contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
            if (IsCurrentFuncEqualForDamageChecks(this, HandlerForGroup12(HANDLER_ADVANCE_SLIP8)) == 0) {
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_SLIP4), 0);
                return TRUE;
            }
        }
    }
    return FALSE;
}

void SlotPlayer::ApproachSlopeTilt() {
    s16 inputAngle = 0;
    mVelocity.z = 0;
    if (mMainTileContact.mSlopeFollowActive != 0) {
        inputAngle = mMainTileContact.mSlopeAngle;
    }
    ApproachTargetAngleByDivisor(&mRotation.mAngleZ, 0, 10, 0x2000, 0x400);
    ApproachTargetAngleByDivisor(&mSlopeTiltAngle, inputAngle, 100, 0x2000, 0x800);
}

void SlotPlayer::StartDeathAtFixedDepthBelowView() {
    if ((mActionFlags & PLAYER_FLAG_NO_DEATH_BELOW_VIEW) != 0) {
        return;
    }
    if (IsSameValueForDamageChecks(mKind, SLOT_PLAYER_KIND_SHOOT_OR_APPROACH) != 0) {
        return;
    }
    if (IsBelowViewBottom(&mViewBounds, mOwnerSlot) == 0) {
        return;
    }
    if (IsDeathStarted(mOwnerSlot) != 0) {
        return;
    }
    if (coop_falls_free(this)) return;  // PORT: coop
    SetActionFunc(HandlerForGroup1(HANDLER_ADVANCE_DEATH_AT_FIXED_DEPTH), 0);
}

void SlotPlayer::RemoveLifeAndStartAction() {
    if (IsNonZeroForDamageChecks(gLinkSessionKind) != 0) {
        if ((mExtraFlags & PLAYER_FLAG_ROUND_LOST) != 0) {
            return;
        }
        if (RemoveLifeOnce() == 0) {
            return;
        }
        UnlinkObjectIfLinked();
        SetActionFunc(HandlerForGroup1(HANDLER_ADVANCE_PLACE_AT_ENTRANCE), 1);
    } else {
        if (RemoveLifeOnce() == 0) {
            return;
        }
        UnlinkObjectIfLinked();
        if (coop_campaign()) {  // PORT: coop
            SetActionFunc(&SlotPlayer::AdvanceCoopReturn, 0);
            return;
        }
        SetActionFunc(HandlerForGroup14(HANDLER_ADVANCE_PLACE_AT_ENTRANCE4), 1);
    }
}

void SlotPlayer::FlagTinyOutsideWater() {
    if (IsSameValueForDamageChecks(mPower, SLOT_PLAYER_STATE_POWER_TINY) != 0) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0) {
            mStatusFlags |= PLAYER_FLAG_TINY_OUTSIDE_WATER;
        }
    }
}

void SlotPlayer::RefreshSurfaceFlags() {
    if (IsSameValueForDamageChecks(mPower, SLOT_PLAYER_STATE_POWER_TINY) == 0) {
        mStatusFlags &= ~PLAYER_FLAG_TINY_OUTSIDE_WATER;
    }
    if (IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y, &mSurfacePosY, -1) != 0) {
        mContactFlags |= SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT;
        if ((mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0) {
            mStatusFlags &= ~PLAYER_FLAG_TINY_OUTSIDE_WATER;
        }
        if ((mStatusFlags & PLAYER_FLAG_TINY_OUTSIDE_WATER) != 0) {
            if (mVelocity.y < 0) {
                mPos.y = mSurfacePosY;
                mContactFlags |= SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
            }
        }
    }
    s32 posY = mPos.y;
    s32 centerPosY = posY + mCenterOffset.y;
    s32 undersideThirdPosY = posY + mUndersideBoundsThird;
    if (centerPosY <= mSurfacePosY) {
        mContactFlags |= SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE;
        if ((mPrevContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0 && mVelocity.y < -0x3000) {
            AcceptVelocityYUnlessGuided(-0x1000);
        }
    }
    if (undersideThirdPosY <= mSurfacePosY) {
        mSurfaceFlags |= SLOT_PLAYER_SURFACE_UNDERSIDE_UNDER;
    }
    if (mPos.y + mPowerRecord->mHeight <= mSurfacePosY) {
        mSurfaceFlags |= SLOT_PLAYER_SURFACE_HEIGHT_UNDER;
    }
}

void SlotPlayer::ReduceMoveSpeedBySurfaceSpeed() {
    s32 speedReduction = mSurfaceSpeed;
    if (speedReduction < 0) {
        if (mMoveSpeed < 0) {
            mMoveSpeed -= speedReduction;
            if (mMoveSpeed > 0) {
                mMoveSpeed = 0;
            }
        }
    } else if (speedReduction > 0) {
        if (mMoveSpeed > 0) {
            mMoveSpeed -= speedReduction;
            if (mMoveSpeed < 0) {
                mMoveSpeed = 0;
            }
        }
    }
}

static inline BOOL IsContactRefreshEnabledForFlags(SlotPlayer *slotPlayer) {
    return slotPlayer->mIsContactRefreshEnabled == 1;
}

static inline BOOL IsGiantForContactFlags(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

static inline BOOL IsCurrentFuncEqualForContactFlags(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return slotPlayer->mCurrentFunc == compareFunc;
}

void SlotPlayer::RefreshContactFlags(BOOL checkCrushAndDepth) {
    SlotPlayer *slotPlayer = this;
    u32 tileContactBits;
    s32 bestTileType;
    s32 centerPosY;
    s8 ownerSlot;
    Vector *tileSurfaceVelocity;
    s32 firstSideTileType;
    s32 secondSideTileType;
    u32 undersideBits;
    ownerSlot = slotPlayer->mOwnerSlot;
    centerPosY = slotPlayer->mPos.y;
    centerPosY += slotPlayer->mCenterOffset.y;
    slotPlayer->mPrevContactFlags = slotPlayer->mContactFlags;
    slotPlayer->mPrevSurfaceFlags = slotPlayer->mSurfaceFlags;
    slotPlayer->mPrevTopTileValue = slotPlayer->mTopTileValue;
    slotPlayer->mContactFlags = 0;
    slotPlayer->mSurfaceFlags = 0;
    slotPlayer->mSurfaceVelocity.x = 0;
    slotPlayer->mSurfaceVelocity.y = 0;
    slotPlayer->mSurfaceVelocity.z = 0;
    slotPlayer->mSurfaceSpeed = 0;
    slotPlayer->ClampPosXToBounds();
    if (IsContactRefreshEnabledForFlags(slotPlayer)) {
        tileContactBits = slotPlayer->mMainTileContact.RefreshPlayerContacts(slotPlayer);
        bestTileType = slotPlayer->mMainTileContact.GetBestTileType();
        firstSideTileType = slotPlayer->mMainTileContact.GetSideTileType(0);
        secondSideTileType = slotPlayer->mMainTileContact.GetSideTileType(1);
        tileSurfaceVelocity = &slotPlayer->mMainTileContact.mSurfaceVelocity;
        undersideBits = tileContactBits & TILE_CONTACT_UNDERSIDE_MASK;
        slotPlayer->mTopTileValue = slotPlayer->mMainTileContact.mTopTileValue;
        if (undersideBits != 0) {
            slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED;
            if ((tileContactBits & 0x100000) != 0) {
                slotPlayer->mSurfaceFlags |= 0x1000;
            }
        }
        slotPlayer->RefreshSurfaceFlags();
        if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
            Vector emitterPos;
            Vec3 *nodeTranslation = &slotPlayer->mCharacterModel.mNodeMatrices[4].mRows[3];
            emitterPos.x = nodeTranslation->x;
            emitterPos.y = nodeTranslation->y;
            emitterPos.z = nodeTranslation->z;
            if (IsGiantForContactFlags(slotPlayer)) {
                Vector nodeOffset(0x17000, -0x1000, 0);
                MtxFx43 nodeMatrix = slotPlayer->mCharacterModel.mNodeMatrices[4];
                nodeMatrix.mRows[3].z = 0;
                nodeMatrix.mRows[3].y = 0;
                nodeMatrix.mRows[3].x = 0;
                MTX_MultVec43(&nodeOffset, &nodeMatrix, &nodeOffset);
                nodeOffset.MultiplyInPlace(0x249);
                emitterPos += nodeOffset;
                slotPlayer->mGiantContactEmitterHandle = KeepEmitterWithStopEmitExpireKeeper(
                    slotPlayer->mGiantContactEmitterHandle, 0x85, emitterPos.x, emitterPos.y, emitterPos.z, NULL);
            } else {
                emitterPos.z += 0x40000;
                KeepEmitter218At(emitterPos.x, emitterPos.y, emitterPos.z);
            }
        }
        slotPlayer->mPendingDamage = slotPlayer->mMainTileContact.mDamageFlags;
        slotPlayer->mPendingDamageKind = slotPlayer->mMainTileContact.mDamageKind;
        if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
            u8 ownerTableValue = gSurfaceInitValueBySlot[ownerSlot];
            if (ownerTableValue != 2) {
                if (ownerTableValue == 4) {
                    slotPlayer->mPendingDamage = 1;
                    slotPlayer->mPendingDamageKind = SLOT_PLAYER_PENDING_DEATH_POWER_CHANGE;
                }
            } else {
                slotPlayer->mPendingDamage = 1;
                slotPlayer->mPendingDamageKind = SLOT_PLAYER_PENDING_DEATH_RISE_SOUND;
            }
        }
        if ((tileContactBits & 0x800000) != 0) {
            slotPlayer->mContactFlags |= 0x10000000;
        }
        if (undersideBits != 0) {
            slotPlayer->mStatusFlags |= PLAYER_FLAG_UNDERSIDE_CONTACTED;
            if (slotPlayer->mMainTileContact.GetUndersideTileType() == 0x6000) {
                slotPlayer->mContactFlags |= 0x40000;
            } else if (slotPlayer->mVelocity.y > 0) {
                if (!IsCurrentFuncEqualForContactFlags(slotPlayer,
                                                       HandlerForGroup12(HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE4)) &&
                    !IsCurrentFuncEqualForContactFlags(slotPlayer,
                                                       HandlerForGroup12(HANDLER_ADVANCE_TREE_OR_ROPE_CLIMB2)) &&
                    (slotPlayer->mPrevContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) == 0) {
                    slotPlayer->StartSoundStacked(0x16b, &slotPlayer->mPos);
                }
            }
            if ((tileContactBits & 0x80000000) != 0) {
                slotPlayer->mSurfaceFlags = 4;
            }
        }
        switch (bestTileType) {
            case TILE_TYPE_SINK_DRIFT:
                slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_BEST_SINK_DRIFT;
                break;
            case 0x7000:
                slotPlayer->mContactFlags |= 0x100000;
                slotPlayer->mEndCheckDelayTimer = SLOT_PLAYER_END_CHECK_DELAY_FRAMES;
                break;
            case 0x8000:
                slotPlayer->mContactFlags |= 0x200000;
                break;
            case 0xc000:
                slotPlayer->mSurfaceFlags |= 1;
                break;
        }
        if (IsTileKindAtFixedPos(slotPlayer->mPos.x, centerPosY, TILE_TYPE_SINK_DRIFT) != 0) {
            slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_CENTER_SINK_DRIFT;
        }
        if ((tileContactBits & 0x8000000) != 0) {
            slotPlayer->mContactFlags |= 0x80000;
        }
        if ((tileContactBits & 0x1000000) != 0) {
            slotPlayer->mContactFlags |= 0x2000000;
        }
        if (slotPlayer->mVelocity.y < 0) {
            if ((slotPlayer->mMotionFlags & PLAYER_FLAG_CAUGHT_ON_TOP) != 0 ||
                (slotPlayer->mStatusFlags & PLAYER_FLAG_CARRIED_BY_JUGEM) != 0) {
                slotPlayer->mContactFlags |= 0x8001;
            }
        }
        if ((tileContactBits & TILE_CONTACT_TOP_MASK) != 0) {
            slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_TOP;
            slotPlayer->mContactSlopeAngle = slotPlayer->mMainTileContact.GetSlopeAngle(slotPlayer->mFacing);
            slotPlayer->mSlopeClass = slotPlayer->mMainTileContact.GetSlopeClass();
            if ((tileContactBits & 0x10000000) != 0) {
                slotPlayer->mSurfaceFlags |= 0x100;
            }
            if ((slotPlayer->mExtraFlags & PLAYER_FLAG_TINY_ON_SINKING_SURFACE) != 0) {
                slotPlayer->mSurfaceFlags |= 0x20;
            }
            if (slotPlayer->mVelocity.y <= 0) {
                slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED;
                u32 *contactFlagsPtr = &slotPlayer->mContactFlags;
                switch (bestTileType) {
                    case TILE_TYPE_ICE:
                        *contactFlagsPtr |= SLOT_PLAYER_CONTACT_ICE;
                        break;
                    case 0x2000:
                        slotPlayer->mSurfaceFlags |= 0x20;
                        break;
                    case 0x9000:
                        *contactFlagsPtr |= 0x1000000;
                        break;
                    case 0xe000:
                        slotPlayer->mSurfaceFlags |= 0x40;
                        break;
                    case 0xf000:
                        slotPlayer->mSurfaceFlags |= 0x80;
                        break;
                }
                if ((tileContactBits & 0x1440) != 0) {
                    slotPlayer->mContactFlags |= 0x8000;
                }
                if ((tileContactBits & 0x800) != 0) {
                    slotPlayer->mContactFlags |= 0x800000;
                }
                if (slotPlayer->mPos.y > slotPlayer->mPrevPos.y) {
                    if ((tileContactBits & TILE_CONTACT_FLAG_SLOPE) == 0) {
                        slotPlayer->mContactFlags |= 0x1000;
                    }
                }
            }
            if (bestTileType == 0x4000 || bestTileType == 0x5000) {
                if (bestTileType == 0x5000) {
                    slotPlayer->mSurfaceFlags |= SLOT_PLAYER_SURFACE_SPEED_POSITIVE_MOVE;
                } else {
                    slotPlayer->mSurfaceFlags |= SLOT_PLAYER_SURFACE_SPEED_NEGATIVE_MOVE;
                }
                slotPlayer->mSurfaceVelocity.SetComponents(tileSurfaceVelocity->x, tileSurfaceVelocity->y,
                                                           tileSurfaceVelocity->z);
                slotPlayer->mSurfaceSpeed = tileSurfaceVelocity->x;
            }
            if (slotPlayer->mMainLineAttachment.GetLineOrFoundLine() != NULL) {
                WorldObject *lineObject = slotPlayer->mMainLineAttachment.GetLineOrFoundLine()->mOwner;
                if (lineObject != NULL && lineObject->mKindNumber == PROCESS_KIND_RIDER_STARTED_QUAD) {
                    slotPlayer->mSurfaceSpeed =
                        slotPlayer->mMainLineAttachment.GetLineOrFoundLine()->mOwner->mMoveDelta.x;
                }
            }
            if ((slotPlayer->mPrevContactFlags & 0x8001) == 0 &&
                (slotPlayer->mPrevSurfaceFlags & SLOT_PLAYER_SURFACE_SPEED_MASK) == 0) {
                if ((slotPlayer->mContactFlags & 0x8000) != 0) {
                    slotPlayer->ReduceMoveSpeedBySurfaceSpeed();
                } else if ((slotPlayer->mSurfaceFlags & SLOT_PLAYER_SURFACE_SPEED_MASK) != 0 &&
                           (slotPlayer->mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) == 0) {
                    slotPlayer->ReduceMoveSpeedBySurfaceSpeed();
                }
            }
            if (slotPlayer->mSurfaceSpeed > 0x2000) {
                slotPlayer->mSurfaceSpeed = 0x2000;
            } else if (slotPlayer->mSurfaceSpeed < -0x2000) {
                slotPlayer->mSurfaceSpeed = -0x2000;
            }
        } else {
            if (GetTileBitsAlongDirection(slotPlayer->mPos.x, slotPlayer->mPos.y, 0x10000, 0) != 0) {
                slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_TOP;
            }
        }
        if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
            if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                if ((gCourseSetupFlags & 8) == 0) {
                    slotPlayer->AcceptVelocityYUnlessGuided(-0x2000);
                }
            } else if ((slotPlayer->mContactFlags & 0x40000) != 0) {
                slotPlayer->AcceptVelocityYUnlessGuided(0);
            } else if (bestTileType == TILE_TYPE_SINK_DRIFT) {
                if ((slotPlayer->mStatusFlags & PLAYER_FLAG_CARRIED_BY_JUGEM) != 0) {
                    slotPlayer->AcceptVelocityYUnlessGuided(0);
                    slotPlayer->mSurfaceVelocity.x = 0;
                    slotPlayer->mSurfaceVelocity.y = 0;
                    slotPlayer->mSurfaceVelocity.z = 0;
                } else {
                    if ((slotPlayer->mPrevContactFlags & SLOT_PLAYER_CONTACT_SINK_DRIFT_MASK) == 0 &&
                        slotPlayer->mVelocity.y < 0) {
                        slotPlayer->CreateSingleEmitterAtBody();
                    }
                    slotPlayer->AcceptVelocityYUnlessGuided(0);
                    slotPlayer->mSurfaceVelocity.SetComponents(tileSurfaceVelocity->x, tileSurfaceVelocity->y,
                                                               tileSurfaceVelocity->z);
                }
            } else if (slotPlayer->mMainTileContact.GetSlopeContactBit() != 0 ||
                       (slotPlayer->mActionFlags & PLAYER_FLAG_SLIPPING) != 0 ||
                       (slotPlayer->mStatusFlags & PLAYER_FLAG_CARRIED_BY_JUGEM) != 0) {
                slotPlayer->AcceptVelocityYUnlessGuided(0);
            } else if ((slotPlayer->mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
                slotPlayer->AcceptVelocityYUnlessGuided(-0x2800);
            } else {
                slotPlayer->AcceptVelocityYUnlessGuided(-0x2000);
            }
        }
        if ((tileContactBits & 0x20000000) != 0) {
            slotPlayer->mContactFlags |= 0x4000000;
        }
        if ((tileContactBits & 0x200000) != 0) {
            slotPlayer->mContactFlags |= 0x80000000;
        }
        if ((tileContactBits & 8) != 0 || (slotPlayer->mMotionFlags & PLAYER_FLAG_ADDED_X_POSITIVE) != 0) {
            slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED;
        }
        if ((tileContactBits & 4) != 0 || (slotPlayer->mMotionFlags & PLAYER_FLAG_ADDED_X_NEGATIVE) != 0) {
            slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED;
        }
        if ((slotPlayer->mMotionFlags & PLAYER_FLAG_ADDED_X_POSITIVE) != 0 ||
            (slotPlayer->mMotionFlags & PLAYER_FLAG_ADDED_X_NEGATIVE) != 0) {
            slotPlayer->mWallContactFrames = SLOT_PLAYER_WALL_CONTACT_PUSH_FRAMES;
        }
        if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_X_BLOCKED_MASK) != 0) {
            if (slotPlayer->mVelocity.x < 0) {
                if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) != 0) {
                    slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_X_MOTION_BLOCKED;
                }
            } else if (slotPlayer->mVelocity.x > 0) {
                if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) != 0) {
                    slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_X_MOTION_BLOCKED;
                }
            } else if ((tileContactBits & gTileContactMaskByFacing[slotPlayer->mFacing]) != 0) {
                slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_X_MOTION_BLOCKED;
            }
        }
        if (firstSideTileType == 0x7000) {
            slotPlayer->mContactFlags |= 0x40000000;
        }
        if (secondSideTileType == 0x7000) {
            slotPlayer->mContactFlags |= 0x20000000;
        }
        if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0 && slotPlayer->mVelocity.y > 0) {
            slotPlayer->AcceptVelocityYUnlessGuided(0);
            slotPlayer->mNoGravityTimer = 0;
        }
        if ((slotPlayer->mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) == 0 &&
            (slotPlayer->mMotionFlags & (PLAYER_FLAG_ADDED_X_POSITIVE | PLAYER_FLAG_ADDED_X_NEGATIVE)) == 0) {
            if (slotPlayer->mMoveSpeed < 0 &&
                (slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) != 0) {
                slotPlayer->mMoveSpeed = 0;
                slotPlayer->mTargetSpeed = 0;
            } else if (slotPlayer->mMoveSpeed > 0 &&
                       (slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) != 0) {
                slotPlayer->mMoveSpeed = 0;
                slotPlayer->mTargetSpeed = 0;
            }
        }
        if (slotPlayer->mPendingDamage != 0) {
            slotPlayer->mWallJumpLeftTimer = 0;
            slotPlayer->mWallJumpRightTimer = 0;
        } else {
            u32 tileSideBits = slotPlayer->mMainTileContact.mContactFlags & 0x30;
            if ((slotPlayer->mContactFlags & 0x20000000) != 0) {
                slotPlayer->mWallJumpLeftTimer = 0;
            } else if ((tileSideBits & 0x20) != 0) {
                slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_TILE_SIDE_LEFT;
                if (slotPlayer->IsLeftKeyDown() != 0) {
                    if (slotPlayer->mVelocity.y < 0) {
                        slotPlayer->mWallJumpLeftTimer = SLOT_PLAYER_WALL_JUMP_FRAMES;
                    }
                }
            } else if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0) {
                slotPlayer->mWallJumpLeftTimer = 0;
            }
            if ((slotPlayer->mContactFlags & 0x40000000) != 0) {
                slotPlayer->mWallJumpRightTimer = 0;
            } else if ((tileSideBits & 0x10) != 0) {
                slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_TILE_SIDE_RIGHT;
                if (slotPlayer->IsRightKeyDown() != 0) {
                    if (slotPlayer->mVelocity.y < 0) {
                        slotPlayer->mWallJumpRightTimer = SLOT_PLAYER_WALL_JUMP_FRAMES;
                    }
                }
            } else if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0) {
                slotPlayer->mWallJumpLeftTimer = 0;
            }
        }
        if ((slotPlayer->mMainTileContact.mContactFlags & 0x10000) != 0) {
            slotPlayer->mContactFlags |= 0x40;
        }
        if ((slotPlayer->mMainTileContact.mContactFlags & 0x20000) != 0) {
            slotPlayer->mContactFlags |= 0x80;
        }
        if ((slotPlayer->mMainTileContact.mContactFlags & 0x40000) != 0) {
            slotPlayer->mContactFlags |= 0x100;
        }
        if ((slotPlayer->mMainTileContact.mContactFlags & 0x80000) != 0) {
            slotPlayer->mContactFlags |= 0x200;
        }
        if (GetTileBitsAtWrappedPos(slotPlayer->mPos.x, slotPlayer->mPos.y + slotPlayer->mBodyBoundsFirst, 0x4000000) !=
            0) {
            slotPlayer->mSurfaceFlags = SLOT_PLAYER_SURFACE_BODY_FIRST_TILE;
        }
        if (GetTileBitsAtWrappedPos(slotPlayer->mPos.x, slotPlayer->mPos.y + slotPlayer->mBodyBoundsSecond,
                                    0x4000000) != 0) {
            slotPlayer->mSurfaceFlags = SLOT_PLAYER_SURFACE_BODY_SECOND_TILE;
        }
    }
    Vector tileTopPos;
    if (TryFindTileTopBelow(slotPlayer->mPos, &tileTopPos) != 0) {
        slotPlayer->mContactFlags |= SLOT_PLAYER_CONTACT_TILE_TOP_BELOW;
    }
    if (gPathScrollNextPointIndex[ownerSlot] != 0) {
        s32 pathOffset = gTileMapView->GetPathOffsetHorizontal(ownerSlot);
        if (pathOffset < 0) {
            if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) != 0) {
                if (slotPlayer->mPos.x > gRightScrollBounds[ownerSlot]) {
                    slotPlayer->mPendingDamage = 1;
                    slotPlayer->mPendingDamageKind = SLOT_PLAYER_PENDING_DEATH_UNLESS_GIANT;
                }
            }
        } else if (pathOffset > 0) {
            if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) != 0) {
                if (slotPlayer->mPos.x < gLeftScrollBounds[ownerSlot]) {
                    slotPlayer->mPendingDamage = 1;
                    slotPlayer->mPendingDamageKind = SLOT_PLAYER_PENDING_DEATH_UNLESS_GIANT;
                }
            }
        }
    }
    if (checkCrushAndDepth != 0) {
        slotPlayer->StartDeathAtFixedDepthBelowView();
    }
    if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 ||
        (slotPlayer->mMotionFlags & PLAYER_FLAG_ON_NET_OR_PEA_PLANT) != 0 ||
        IsCurrentFuncEqualForContactFlags(slotPlayer, HandlerForGroup1(HANDLER_ADVANCE_MONKEY))) {
        slotPlayer->mStompChainCount = 0;
        slotPlayer->mStompJumpKind = 0;
        slotPlayer->mMotionFlags &= ~PLAYER_FLAG_FAST_RISE;
        slotPlayer->mStatusFlags &= ~PLAYER_FLAG_ALWAYS_RISE_BANDS;
        slotPlayer->mActionFlags &= ~(PLAYER_FLAG_GIANT_IN_AIR | PLAYER_FLAG_THROWN_AWAY);
    } else {
        slotPlayer->mMotionFlags |= PLAYER_FLAG_NOT_ON_GROUND_NET_OR_MONKEY;
    }
    if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        gNegativeYBlockedLatch[ownerSlot] = 1;
        if (slotPlayer->mSlopeClass != 0 || (slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_X_BLOCKED_MASK) != 0 ||
            IsCurrentFuncEqualForContactFlags(slotPlayer, HandlerForGroup10(HANDLER_ADVANCE_SQUAT7))) {
            slotPlayer->mGroundContactTimer = 0;
        } else {
            slotPlayer->mGroundContactTimer = SLOT_PLAYER_GROUND_CONTACT_FRAMES;
        }
    } else {
        if ((slotPlayer->mContactFlags & SLOT_PLAYER_CONTACT_X_BLOCKED_MASK) != 0 || slotPlayer->mVelocity.y > 0) {
            slotPlayer->mGroundContactTimer = 0;
        }
        if (DecrementWordUnlessZero(&slotPlayer->mGroundContactTimer) != 0) {
            if (slotPlayer->mVelocity.y < 0) {
                slotPlayer->mVelocity.y = 0;
            }
        }
    }
    slotPlayer->mMoveFromPrevPos.x = slotPlayer->mPos.x - slotPlayer->mPrevPos.x;
    slotPlayer->mMoveFromPrevPos.y = slotPlayer->mPos.y - slotPlayer->mPrevPos.y;
    slotPlayer->mMoveFromPrevPos.z = slotPlayer->mPos.z - slotPlayer->mPrevPos.z;
    if (checkCrushAndDepth != 0) {
        if ((slotPlayer->mMoverPushedSideBits & SLOT_PLAYER_MOVER_PUSHED_SIDE_CEILING) != 0) {
            if (slotPlayer->TryTakeCrushDamageAtCeiling() != 0) {
                return;
            }
        }
        if ((slotPlayer->mMoverPushedSideBits & SLOT_PLAYER_MOVER_PUSHED_SIDE_GROUND) != 0) {
            if (slotPlayer->TryTakeCrushDamageOnGround() != 0) {
                return;
            }
        }
        if ((slotPlayer->mMoverPushedSideBits & SLOT_PLAYER_MOVER_PUSHED_SIDE_LEFT_WALL) != 0) {
            if (slotPlayer->TryTakeCrushDamageAtLeftWall() != 0) {
                return;
            }
        }
        if ((slotPlayer->mMoverPushedSideBits & SLOT_PLAYER_MOVER_PUSHED_SIDE_RIGHT_WALL) != 0) {
            slotPlayer->TryTakeCrushDamageAtRightWall();
        }
    }
}

static inline BOOL IsSameValueForMovement(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL IsNonZeroForInvincibleTimer(s32 value) {
    return value != 0;
}

static inline BOOL HasLinkedObjectForMovement(SlotPlayer *slotPlayer) {
    return slotPlayer->mLinkedObject != 0;
}

static inline s8 IsPowerChangeActive(SlotPlayer *slotPlayer) {
    return slotPlayer->mPowerChangeState != 0;
}

static inline BOOL IsCurrentFuncEqualForApproach(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return slotPlayer->mCurrentFunc == compareFunc;
}

static inline BOOL IsActionFuncEqualForInertAction(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return slotPlayer->mActionFunc == compareFunc;
}

static inline s32 GetAbsoluteValueForSlopeFollow(s32 value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}

static inline BOOL HasInvulnerableTimerForInert(SlotPlayer *slotPlayer) {
    return slotPlayer->mInvulnerableTimer != 0 || slotPlayer->mSecondInvulnerableTimer != 0;
}

void SlotPlayer::RefreshSlopeFollowAndContactFlags(s32 allowFollow) {
    u8 movesLeft = mMoveSpeed < 0;
    u8 followSlope;
    if (allowFollow != 0 && (mActionFlags & 4) != 0 &&
        IsCurrentFuncEqualForApproach(this, HandlerForGroup13(HANDLER_ADVANCE_GROUND_MOVE50)) &&
        GetAbsoluteValueForSlopeFollow(mMoveSpeed) >= mPowerRecord->mNoRunSpeed && !HasLinkedObjectForMovement(this)) {
        followSlope = 1;
    } else {
        followSlope = 0;
        if (mSlopeTiltAngle != 0 && mMainTileContact.mSlopeFollowActive != 0 && IsDeathStarted(mOwnerSlot) == 0) {
            SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_SLOPE_ROTATION), followSlope);
        }
    }
    mMainTileContact.SetSlopeFollowAndDirection(followSlope, movesLeft);
    RefreshContactFlags(TRUE);
}

void SlotPlayer::AdvanceMovement() {
    if ((mStatusFlags & PLAYER_FLAG_SKIP_MOVEMENT) != 0) {
        return;
    }
    mLineRider.AdvanceLastLineTimer();
    mMainTileContact.mUnk_a8 &= ~1;
    UpdateGravity();
    UpdateTargetVerticalSpeed();
    u32 movementFlags = mMotionFlags;
    if ((movementFlags & 0x800) != 0) {
        UpdateTargetSpeedToMaximum();
        SetAccelerationFromTable();
        AdvanceVelocityAlongAngle();
        ApproachSlopeTilt();
        AdvancePosByVelocity();
    } else if ((movementFlags & PLAYER_FLAG_ON_NET_OR_PEA_PLANT) != 0) {
        ApproachSpeedAndVelocityY();
        AdvancePosByVelocity();
        mMainTileContact.mUnk_a8 |= 1;
    } else {
        UpdateTargetSpeed();
        UpdateAcceleration();
        ApproachSlopeTilt();
        AdvanceVelocity();
        if (!IsSameValueForMovement(mKind, SLOT_PLAYER_KIND_GUIDED)) {
            mPos += mSurfaceVelocity;
        }
        if (!IsSameValueForMovement(mPower, SLOT_PLAYER_STATE_POWER_GIANT) && !HasLinkedObjectForMovement(this) &&
            (mActionFlags & PLAYER_FLAG_TRY_LINE_ATTACH) != 0) {
            if (mLineRider.TryAttachToListedLine() != 0) {
                this->TryEnterAttachedState();
            }
        }
    }
    DecayExtraVelocity();
    RefreshSlopeFollowAndContactFlags(1);
    if ((mContactFlags & SLOT_PLAYER_CONTACT_TOP) != 0) {
        mWallJumpLeftTimer = 0;
        mWallJumpRightTimer = 0;
    }
    CreateEmittersOnSurfaceBitFlip();
    if ((mActionFlags & PLAYER_FLAG_NO_LANDING_SOUND) == 0) {
        u32 contactFlags = mContactFlags;
        if ((contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 &&
            (mPrevContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0) {
            if (IsSameValueForMovement(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                StartSoundStacked(0x15b, &mPos);
            } else if ((mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) == 0 && (contactFlags & 0x800000) != 0) {
                StartSoundStacked(1, &mPos);
            }
        }
    }
    UpdatePosZUnlessFlagged();
}

void SlotPlayer::EaseTowardPointAndFace(Vector *targetPos, s16 angleY, u8 facing) {
    s32 deltaX;
    s32 deltaY;
    s32 nodeOffsetY = mPos.y - mCharacterModel.mNodeMatrices[0].mRows[3].y;
    deltaX = targetPos->x - mPos.x;
    deltaY = targetPos->y + nodeOffsetY - mPos.y;
    ApproachTargetValueByFraction(&deltaX, 0, 0x800, 0x8000, 0x8000);
    ApproachTargetValueByFraction(&deltaY, 0, 0x800, 0x8000, 0x8000);
    mPos.x = targetPos->x + deltaX;
    mPos.y = deltaY + (targetPos->y + nodeOffsetY);
    mPos.z = targetPos->z;
    mVelocity.x = mPos.x - mPrevPos.x;
    mVelocity.y = mPos.y - mPrevPos.y;
    mVelocity.z = mPos.z - mPrevPos.z;
    mRotation.mAngleY = angleY;
    mFacing = facing;
    RefreshSlopeFollowAndContactFlags(0);
}

BOOL SlotPlayer::TryShrinkScaleY() {
    if (mScaleYState <= 1) {
        mScaleYState = SLOT_PLAYER_SCALE_Y_STATE_SHRINK;
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayer::TryEnterInertAction(s32 actionArgument) {
    if (mPower != mRequestedPower || mPowerChangeState != 0) {
        return FALSE;
    }
    if (HasInvulnerableTimerForInert(this) || IsSameValueForMovement(mKind, SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK) ||
        mActionsBlocked != 0 ||
        IsActionFuncEqualForInertAction(this, HandlerForGroup13(HANDLER_ADVANCE_PLACE_AT_ENTRANCE3))) {
        return FALSE;
    }
    StartBlockedWithAnimation(actionArgument);
    return TRUE;
}

BOOL SlotPlayer::TryForceSwim() {
    if (mActionsBlocked != 0 || (mStatusFlags & (PLAYER_FLAG_NO_JUMP_OR_SWIM | PLAYER_FLAG_CARRIED_BY_JUGEM)) != 0) {
        return FALSE;
    }
    switch (mKind) {
        case SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK:
        case SLOT_PLAYER_KIND_DEATH:
        case SLOT_PLAYER_KIND_GUIDED:
        case SLOT_PLAYER_KIND_SHOOT_OR_APPROACH:
            return FALSE;
    }
    s32 argument = 1;
    SetCurrentFunc(HandlerForGroup13(HANDLER_ADVANCE_SWIM12), (s32) &argument);
    return TRUE;
}

BOOL SlotPlayer::TryStartBlockedWithAnimation(s32 actionArgument) {
    SlotPlayer *slotPlayer = this;
    if (slotPlayer->mPower != slotPlayer->mRequestedPower || slotPlayer->mPowerChangeState != 0) {
        return FALSE;
    }
    if (IsSameValueForMovement(slotPlayer->mKind, SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK) ||
        slotPlayer->mActionsBlocked != 0 ||
        IsActionFuncEqualForInertAction(slotPlayer, HandlerForGroup12(HANDLER_ADVANCE_PLACE_AT_ENTRANCE2))) {
        return FALSE;
    }
    slotPlayer->StartBlockedWithAnimation(actionArgument);
    return TRUE;
}

BOOL SlotPlayer::EnterDefaultAction() {
    EnterDefaultActionUnlessAlready();
    return TRUE;
}

void SlotPlayer::SetFactorAnglesAndPosition(s32 drawScaleFactor, Rotation *rotation, Vector *pos) {
    mDrawScaleFactor = drawScaleFactor;
    mMoveRotation.mAngleX = rotation->mAngleX;
    mMoveRotation.mAngleY = rotation->mAngleY;
    mMoveRotation.mAngleZ = rotation->mAngleZ;
    mRotation.mAngleX = rotation->mAngleX;
    mRotation.mAngleY = rotation->mAngleY;
    mRotation.mAngleZ = rotation->mAngleZ;
    mPos.x = pos->x;
    mPos.y = pos->y;
    mPos.z = pos->z;
}

BOOL SlotPlayer::RequestStopAndFaceToward(s32 facePosX) {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        mMoveSpeed = 0;
        mTargetSpeed = 0;
    } else {
        mMoveSpeed = 0;
        mTargetSpeed = 0;
        if (mVelocity.y > 0) {
            mVelocity.y = 0;
        }
    }
    mActionFlags |= PLAYER_FLAG_INPUT_CLEARED;
    mActionFlags |= PLAYER_FLAG_STOP_REQUESTED;
    if ((mActionFlags & PLAYER_FLAG_STOP_REACHED) != 0) {
        if (mPos.x > facePosX) {
            mFacing = FACING_LEFT;
        } else {
            mFacing = FACING_RIGHT;
        }
        StartStoppedFacing();
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayer::RequestStop() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        mMoveSpeed = 0;
        mTargetSpeed = 0;
    } else {
        mMoveSpeed = 0;
        mTargetSpeed = 0;
        if (mVelocity.y > 0) {
            mVelocity.y = 0;
        }
    }
    mActionFlags |= PLAYER_FLAG_INPUT_CLEARED;
    mActionFlags |= PLAYER_FLAG_STOP_REQUESTED;
    if ((mActionFlags & PLAYER_FLAG_STOP_REACHED) == 0) {
        return FALSE;
    }
    StartStoppedAnimation();
    return TRUE;
}

void SlotPlayer::StartApproachPoint(s32 startWhenZero) {
    if (startWhenZero == 0) {
        StartApproachPointAction();
    }
}

void SlotPlayer::SetApproachPoint(s32 posX, s32 posY, s32 posZ) {
    mApproachPoint.mPos.x = posX;
    mApproachPoint.mPos.y = posY;
    mApproachPoint.mPos.z = posZ;
}

Vector SlotPlayer::GetAttachPosition() {
    Vec3 *secondNodeTranslation = &mCharacterModel.mNodeMatrices[1].mRows[3];
    Vec3 *firstNodeTranslation = &mCharacterModel.mNodeMatrices[0].mRows[3];
    Vector secondNodePos(*secondNodeTranslation);
    Vector firstNodePos(*firstNodeTranslation);
    if (HasLinkedObjectForMovement(this)) {
        switch (mAnimationIndex) {
            case PLAYER_ANIMATION_WALK:
            case PLAYER_ANIMATION_RUN:
            case PLAYER_ANIMATION_B_DASH:
            case PLAYER_ANIMATION_B_DASH_TWO:
            case PLAYER_ANIMATION_JUMP:
            case PLAYER_ANIMATION_JUMP_TWO:
            case PLAYER_ANIMATION_JUMPED:
            case PLAYER_ANIMATION_STOOP:
            case PLAYER_ANIMATION_CARRY_WAIT:
            case PLAYER_ANIMATION_CARRY_WALK:
            case 56:
            case PLAYER_ANIMATION_PADDLE_CARRY:
            case PLAYER_ANIMATION_SWIM_THROW: {
                Vector halfDelta((secondNodePos.x - firstNodePos.x) >> 1, (secondNodePos.y - firstNodePos.y) >> 1,
                                 (secondNodePos.z - firstNodePos.z) >> 1);
                return Vector(firstNodePos.x + halfDelta.x, firstNodePos.y + halfDelta.y, firstNodePos.z + halfDelta.z);
            }
        }
    }
    return Vector(firstNodePos.x, firstNodePos.y, firstNodePos.z);
}

void SlotPlayer::StartStopInPlaceAction() {
    s32 funcArgument = 0;
    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_GROUND_MOVE42), (s32) &funcArgument);
    SetActionFunc(HandlerForGroup13(HANDLER_ADVANCE_STOP_THEN_ENTRANCE_OR_END_LEVEL), 0);
}

void SlotPlayer::StartApproachTargetPosAndColor(Vector *targetPos) {
    mTargetPos.x = targetPos->x;
    mTargetPos.y = targetPos->y;
    mTargetPos.z = targetPos->z;
    SetActionFunc(HandlerForGroup13(HANDLER_ADVANCE_ENTER_DOOR), 0);
}

void SlotPlayer::SetDrivenPosXAndAnglePerCall(s32 drivenPosX, s16 drivenAnglePerCall) {
    mActionFlags |= PLAYER_FLAG_DRIVEN_POS_X_AND_ANGLE;
    mDrivenPosX = drivenPosX;
    mDrivenAnglePerCall = drivenAnglePerCall;
}

BOOL SlotPlayer::IsUpKeyDownInGroundMove() {
    if (!HasLinkedObjectForMovement(this) && !IsPowerChangeActive(this) &&
        IsCurrentFuncEqualForApproach(this, HandlerForGroup12(HANDLER_ADVANCE_GROUND_MOVE43))) {
        if (IsUpKeyDown() != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::IsFreeForApproach() {
    if (IsSameValueForMovement(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        return FALSE;
    }
    if (mDefaultActionTimer != 0) {
        return FALSE;
    }
    if ((mStatusFlags & PLAYER_FLAG_CARRIED_BY_JUGEM) != 0) {
        return FALSE;
    }
    if (HasLinkedObjectForMovement(this)) {
        return FALSE;
    }
    if (IsPowerChangeActive(this)) {
        return FALSE;
    }
    if (!IsCurrentFuncEqualForApproach(this, HandlerForGroup12(HANDLER_ADVANCE_GROUND_POUND3))) {
        if ((mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
            return FALSE;
        }
    }
    return !IsCurrentFuncEqualForApproach(this, HandlerForGroup6(HANDLER_ADVANCE_SQUAT4));
}

BOOL SlotPlayer::TryClaimForApproach() {
    if (IsFreeForApproach() != 0) {
        mActionFlags |= PLAYER_FLAG_CLAIMED_FOR_APPROACH;
        if (IsDownKeyDownForApproachWrapper() != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

void SlotPlayer::StartApproachTargetPosAndFlag(Vector *targetPos) {
    mTargetPos.x = targetPos->x;
    mTargetPos.y = targetPos->y;
    mTargetPos.z = targetPos->z;
    mGuidedByObjectState.mAnchorPos.x = targetPos->x;
    mGuidedByObjectState.mAnchorPos.y = targetPos->y;
    mGuidedByObjectState.mAnchorPos.z = targetPos->z;
    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_APPROACH_TARGET_POS_AND_FLAG), 0);
}

void SlotPlayer::StartApproachTargetPosVerticalOnly(Vector *targetPos) {
    mTargetPos.x = targetPos->x;
    mTargetPos.y = targetPos->y;
    mTargetPos.z = targetPos->z;
    mGuidedByObjectState.mAnchorPos.x = targetPos->x;
    mGuidedByObjectState.mAnchorPos.y = targetPos->y;
    mGuidedByObjectState.mAnchorPos.z = targetPos->z;
    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_APPROACH_TARGET_VERTICAL_ONLY), 0);
}

void SlotPlayer::StartApproachTargetPosBelow(Vector *targetPos) {
    s32 targetZ = targetPos->z;
    s32 targetY = targetPos->y - 0x20000;
    s32 targetX = targetPos->x;
    mTargetPos.x = targetX;
    mTargetPos.y = targetY;
    mTargetPos.z = targetZ;
    mPipeEntranceResult = 0;
    SetActionFunc(HandlerForGroup12(HANDLER_ADVANCE_ENTER_PIPE_DOWN), 0);
}

BOOL SlotPlayer::func_v63() {
    if (!IsSameValueForMovement(mPower, SLOT_PLAYER_STATE_POWER_GIANT) &&
        !IsNonZeroForInvincibleTimer(gInvincibleTimers[mOwnerSlot])) {
        if (this->AreActionsOpenForKind() != 0) {
            SetColorTimer(mOwnerSlot, 0);
            gInvincibleTimers[mOwnerSlot] = 0;
            UnlinkObjectIfLinked();
            SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_E_SHOCK_THEN_TINY), 0);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryEnterCapturedState() {
    if (mActionsBlocked == 0 && (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        UnlinkObjectIfLinked();
        SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_E_SHOCK_UNTIL_FLAG_CLEAR), 0);
        return TRUE;
    }
    return FALSE;
}

void SlotPlayer::RefreshSpeedTables(u8 speedTableIndex) {
    mSpeedTableIndex = speedTableIndex;
    s32 accelerationTableIndex;
    if (IsSameValueForMovement(mPower, SLOT_PLAYER_STATE_POWER_TINY)) {
        accelerationTableIndex = 1;
    } else {
        accelerationTableIndex = mSpeedTableIndex;
    }
    mVerticalAccelerationTable = gVerticalAccelerationTables[accelerationTableIndex];
    mVerticalTargetTable = gVerticalTargetTables[mSpeedTableIndex];
}

BOOL SlotPlayer::TryEnterStruggleState() {
    if (mActionsBlocked != 0) {
        return FALSE;
    }
    UnlinkObjectIfLinked();
    SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_BURIED2), 0);
    return TRUE;
}

BOOL SlotPlayer::TrySwitchPowerAtOnce(s32 power) {
    if (IsSameValueForMovement(mKind, SLOT_PLAYER_KIND_DEATH) || mRequestedPower == power ||
        mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        return FALSE;
    }
    mRequestedPower = power;
    if (mPower == power) {
        return FALSE;
    }
    SwitchPowerAtOnce(power);
    return TRUE;
}

Vector SlotPlayer::GetPositionWithHeightOffset() {
    return Vector(mPos.x, mPos.y + mUndersideBoundsThird, mPos.z);
}

void SlotPlayer::StartEmitterTimer() {
    s32 isGiantCopy;
    s32 isGiant;
    u32 nextIndex;
    isGiant = IsSameValueForMovement(mPower, SLOT_PLAYER_STATE_POWER_GIANT);
    isGiantCopy = isGiant;
    if (isGiantCopy) {
        return;
    }
    s32 smallestIndex = 0;
    s32 index = 0;
    s16 smallestTimer = mEmitterTimers[0];
    do {
        s16 timer = mEmitterTimers[index];
        if (timer == 0) {
            mEmitterTimers[index] = SLOT_PLAYER_EMITTER_TIMER_FRAMES;
            return;
        }
        nextIndex = index;
        if (smallestTimer > timer) {
            smallestIndex = index;
            smallestTimer = timer;
        }
        nextIndex += 1;
        index = nextIndex;
    } while (index < 3);
    mEmitterTimers[smallestIndex] = SLOT_PLAYER_EMITTER_TIMER_FRAMES;
}

BOOL SlotPlayer::TryResistCrush() {
    if (IsSameValueForMovement(mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        ClearColorTimerAndResetColors();
        return TRUE;
    }
    return FALSE;
}

void SlotPlayer::ClearColorTimerAndResetColors() {
    gColorTimers[mOwnerSlot] = 0;
    if (mOwnerSlot == gCurrentSlot) {
        if (gInvincibleTimers[mOwnerSlot] <= 0x3c) {
            ClearOwnSoundRequest();
            s32 materialDiffuse = gMaterialDiffuse;
            mDiffuseColor.mChannels[0] = (materialDiffuse & 0x1f) << 8;
            mDiffuseColor.mChannels[1] = ((materialDiffuse & 0x3e0) >> 5) << 8;
            mDiffuseColor.mChannels[2] = ((materialDiffuse & 0x7c00) >> 10) << 8;
            mDiffuseColor.mTargetChannels[0] = -1;
            mDiffuseColor.mTargetChannels[1] = -1;
            mDiffuseColor.mTargetChannels[2] = -1;
            s32 materialAmbient = gMaterialAmbient;
            mAmbientColor.mChannels[0] = (materialAmbient & 0x1f) << 8;
            mAmbientColor.mChannels[1] = ((materialAmbient & 0x3e0) >> 5) << 8;
            mAmbientColor.mChannels[2] = ((materialAmbient & 0x7c00) >> 10) << 8;
            mAmbientColor.mTargetChannels[0] = -1;
            mAmbientColor.mTargetChannels[1] = -1;
            mAmbientColor.mTargetChannels[2] = -1;
        } else {
            RequestSoundForCurrentSlot(2);
        }
    }
}

BOOL SlotPlayer::TryResistCrushAtCeiling() {
    if (mPowerChangeState == 0 && (mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0 &&
        (mSurfaceFlags & 0x1000) == 0) {
        return TryResistCrush();
    }
    return FALSE;
}

BOOL SlotPlayer::TryTakeCrushDamageAtCeiling() {
    if (TryResistCrushAtCeiling() != 0) {
        return TRUE;
    }
    if (mPowerChangeState == 0 && (mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0 &&
        (mSurfaceFlags & 0x1000) == 0) {
        return TryStartDamageReaction(NULL, 0, 0x4000, 0);
    }
    return FALSE;
}

BOOL SlotPlayer::TryResistCrushOnGround() {
    if (mPowerChangeState == 0 && (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        return TryResistCrush();
    }
    return FALSE;
}

BOOL SlotPlayer::TryTakeCrushDamageOnGround() {
    if (TryResistCrushOnGround() != 0) {
        return TRUE;
    }
    if (mPowerChangeState == 0) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0) {
            return TRUE;
        }
        return TryStartDamageReaction(NULL, 0, 0x4000, 0);
    }
    return FALSE;
}

BOOL SlotPlayer::TryResistCrushAtLeftWall() {
    if (mPowerChangeState == 0 && (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) != 0) {
        return TryResistCrush();
    }
    return FALSE;
}

BOOL SlotPlayer::TryTakeCrushDamageAtLeftWall() {
    if (TryResistCrushAtLeftWall() != 0) {
        return TRUE;
    }
    if (mPowerChangeState == 0) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) != 0) {
            if (TryStartDamageReaction(NULL, 0, 0, 5) != 0) {
                return TRUE;
            }
        }
        if (mPos.x <= gSlotLeftBounds[mOwnerSlot]) {
            return TryStartDamageReaction(NULL, 0, 0, 5);
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryResistCrushAtRightWall() {
    if (mPowerChangeState == 0 && (mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) != 0) {
        return TryResistCrush();
    }
    return FALSE;
}

BOOL SlotPlayer::TryTakeCrushDamageAtRightWall() {
    if (TryResistCrushAtRightWall() != 0) {
        return TRUE;
    }
    if (mPowerChangeState == 0) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) != 0) {
            if (TryStartDamageReaction(NULL, 0, 0, 5) != 0) {
                return TRUE;
            }
        }
        if (mPos.x >= gSlotRightBounds[mOwnerSlot]) {
            return TryStartDamageReaction(NULL, 0, 0, 5);
        }
    }
    return FALSE;
}

static inline BOOL IsSameValueForTryStart(s32 value, s32 expected) {
    return value == expected;
}

static inline BOOL IsCurrentFuncEqualForTryStart(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return slotPlayer->mCurrentFunc == compareFunc;
}

static inline BOOL IsValueAtLeastForTryStart(s32 value, s32 minimum) {
    return value >= minimum;
}

static inline BOOL HasLinkedObjectForTryStart(SlotPlayer *slotPlayer) {
    return slotPlayer->mLinkedObject != 0;
}

BOOL SlotPlayer::TryApplyBlueShellSlideSpeed(s32 moveSpeed, s32 enableKindTwoBranch) {
    switch (GetBlueShellSlideKind(this)) {
        case 1:
            mMoveSpeed = moveSpeed;
            if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup14(HANDLER_ADVANCE_BLUE_SHELL_SLIDE17)) != 0) {
                mTargetSpeed = mMoveSpeed < 0 ? -0x2c00 : 0x2c00;
            } else {
                SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_BLUE_SHELL_SLIDE16), 0);
            }
            return TRUE;
        case 2:
            if (enableKindTwoBranch != 0) {
                RemoveCoinsCreateSecondPickupCoin(0, 0);
                mTargetSpeed = 0;
                mMoveSpeed = mMoveSpeed >> 1;
                if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup10(HANDLER_ADVANCE_BLUE_SHELL_SLIDE10)) == 0) {
                    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_BLUE_SHELL_SLIDE12), 0);
                }
                return TRUE;
            }
            break;
    }
    return FALSE;
}

void SlotPlayer::StartFirstApplicableHandler() {
    u8 handlerKind = mKind;
    if (IsSameValueForTryStart(handlerKind, SLOT_PLAYER_KIND_DEATH) != 0) {
        return;
    }
    if (IsSameValueForTryStart(handlerKind, 4) != 0) {
        return;
    }
    if (TryStartPendingDamage() != 0) {
        return;
    }
    if ((mActionFlags & PLAYER_FLAG_CONTROL_LOCKED) != 0) {
        return;
    }
    if (TryStartNetPeaPlantTreeClimbOrJump() != 0) {
        return;
    }
    if (TryStartHandlerAfterWallContact() != 0) {
        return;
    }
    if (TryStartWallSlideOrJump() != 0) {
        return;
    }
    if (TryStartAddProjectile() != 0) {
        return;
    }
    TryStartSwim();
}

BOOL SlotPlayer::TryStartPendingDamage() {
    u8 handlerKind = mKind;
    if (IsSameValueForTryStart(handlerKind, SLOT_PLAYER_KIND_DEATH) == 0 &&
        IsSameValueForTryStart(handlerKind, 4) == 0) {
        if (mPendingDamage != 0) {
            switch (mPendingDamageKind) {
                case SLOT_PLAYER_PENDING_DEATH_RISE_SOUND:
                    return TryStartDamageReaction(NULL, 0, 0, 2);
                case SLOT_PLAYER_PENDING_DEATH_POWER_CHANGE:
                    return TryStartDamageReaction(NULL, 0, 0, 4);
                case SLOT_PLAYER_PENDING_DEATH_UNLESS_GIANT:
                    if (IsSameValueForTryStart(mPower, SLOT_PLAYER_STATE_POWER_GIANT) != 0) {
                        ClearColorTimerAndResetColors();
                        return TRUE;
                    }
                    return TryStartDamageReaction(NULL, 0, 0, 5);
                default:
                    return this->TryTakeDamage(NULL, 0, 0, 0);
            }
        }
        return FALSE;
    }
    return TRUE;
}

BOOL SlotPlayer::TryStartJump() {
    if (IsJumpKeyPressed() != 0 && (mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) == 0) {
        if (TryStartSpinJumpWithSound() == 0) {
            JumpStartParams record;
            record.mWithSound = 1;
            record.mRefreshChain = 1;
            record.mForceSpeed = 0;
            record.mJumpKind = 0;
            if ((mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
                if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup9(HANDLER_ADVANCE_BLUE_SHELL_SLIDE7)) == 0) {
                    SetCurrentFunc(HandlerForGroup5(HANDLER_ADVANCE_BLUE_SHELL_SLIDE2), 0);
                }
                LaunchJumpFromGround();
            } else if ((mContactFlags & 0x800000) != 0) {
                record.mJumpSpeed = mPowerRecord->mJumpSpeed;
                SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_FALL12), (s32) &record);
                mNoGravityTimer = mNoGravityTimerMax;
            } else {
                record.mJumpSpeed = 0;
                SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_FALL14), (s32) &record);
            }
        }
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayer::IsDirectionIntoWallContact() {
    u8 facingIndex = mFacing;
    if ((gDownBitByFacing[facingIndex] & GetDirectionDownBits()) != 0) {
        if (facingIndex == 0) {
            if ((mMotionFlags & PLAYER_FLAG_ADDED_X_NEGATIVE) != 0) {
                return TRUE;
            }
        } else if ((mMotionFlags & PLAYER_FLAG_ADDED_X_POSITIVE) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryStartHandlerAfterWallContact() {
    if (IsSameValueForTryStart(mPower, SLOT_PLAYER_STATE_POWER_GIANT) == 0 && IsSameValueForTryStart(mKind, 3) == 0 &&
        (mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 &&
        (mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0 && HasLinkedObjectForTryStart(this) == 0 &&
        (mStatusFlags & PLAYER_FLAG_NO_WALL_CONTACT_HANDLER) == 0 &&
        IsCurrentFuncEqualForTryStart(this, HandlerForGroup15(HANDLER_ADVANCE_SQUAT13)) == 0 &&
        IsDirectionIntoWallContact() != 0) {
        mWallContactFrames = mWallContactFrames + 1;
        if (mWallContactFrames < SLOT_PLAYER_WALL_CONTACT_PUSH_FRAMES) {
            return FALSE;
        }
        mWallContactFrames = SLOT_PLAYER_WALL_CONTACT_PUSH_FRAMES;
        SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_PUSH3), 0);
        return TRUE;
    }
    mWallContactFrames = 0;
    return FALSE;
}

BOOL SlotPlayer::TryStartWallSlideOrJump() {
    u32 contactFlags = mContactFlags;
    if ((contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0) {
        mMotionFlags = mMotionFlags & ~PLAYER_FLAG_WALL_SLIDE_OR_JUMP;
    } else if (mSpeedTableIndex != 1 && mWallJumpRepeatTimer == 0 &&
               IsSameValueForTryStart(mPower, SLOT_PLAYER_STATE_POWER_GIANT) == 0 &&
               (mMotionFlags & (PLAYER_FLAG_WALL_SLIDE_OR_JUMP | PLAYER_FLAG_ON_NET_OR_PEA_PLANT | 0x40000000)) == 0 &&
               (mStatusFlags & (PLAYER_FLAG_NO_WALL_SLIDE_OR_JUMP | PLAYER_FLAG_SWIM_EXIT_RISE)) == 0 &&
               HasLinkedObjectForTryStart(this) == 0 && (contactFlags & 0x08000020) == 0) {
        s32 inputDirection = GetHorizontalDownBits();
        if (inputDirection != 0) {
            u8 facingIndex = mFacing;
            if ((mContactFlags & gTileSideContactFlagByFacing[facingIndex]) != 0 &&
                gFacingByHorizontalBits[inputDirection] == facingIndex) {
                if (mVelocity.y < 0) {
                    SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_WALL_SLIDE), 0);
                    return TRUE;
                }
                if ((mPrevContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0 && IsJumpKeyPressed() != 0) {
                    SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_WALL_JUMP2), 0);
                    return TRUE;
                }
            }
        }
        if ((mPrevContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0 && IsJumpKeyPressed() != 0) {
            if (mWallJumpLeftTimer != 0) {
                mFacing = FACING_LEFT;
                SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_WALL_JUMP3), 0);
                return TRUE;
            }
            if (mWallJumpRightTimer != 0) {
                mFacing = FACING_RIGHT;
                SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_WALL_JUMP4), 0);
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryStartNetPeaPlantTreeClimbOrJump() {
    if (IsSameValueForTryStart(mPower, SLOT_PLAYER_STATE_POWER_GIANT) != 0) {
        return FALSE;
    }
    if ((mMotionFlags & PLAYER_FLAG_ON_NET_OR_PEA_PLANT) != 0) {
        if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup1(HANDLER_ADVANCE_NET_OR_PEA_PLANT_WAIT_ANIMATION)) ==
            0) {
            if (TryStartJump() != 0) {
                mRotation.mAngleY = ComputeFacingAngle(mFacing);
            }
        }
        return TRUE;
    }
    if (HasLinkedObjectForTryStart(this) == 0 && (mStatusFlags & PLAYER_FLAG_ALLOW_NET_OR_PEA_PLANT_GRAB) != 0 &&
        mVelocity.y <= 0 && IsUpKeyDown() != 0 && (mContactFlags & 0xc0) != 0 &&
        (mMainTileContact.mBodyOnNet == 0 ? (mSurfaceFlags & SLOT_PLAYER_SURFACE_BODY_TILE_MASK) : 1) != 0) {
        SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_NET_OR_PEA_PLANT_MOVE5), 0);
        return TRUE;
    }
    if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup12(HANDLER_ADVANCE_TREE_CLIMB)) != 0) {
        return TRUE;
    }
    if (mTreeClimbEndTimer == 0 && HasLinkedObjectForTryStart(this) == 0 && (mContactFlags & 0x10000000) != 0 &&
        mVelocity.y <= 0) {
        SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_TREE_CLIMB2), 0);
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayer::TryStartSwim() {
    if (IsDeathStarted(mOwnerSlot) == 0) {
        u32 contactFlags = mContactFlags;
        if ((contactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0 &&
            (contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0 &&
            (mStatusFlags & PLAYER_FLAG_NO_SWIM_START) == 0) {
            if (IsJumpKeyPressed() != 0) {
                s32 argument = 0;
                SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_SWIM13), (s32) &argument);
            } else {
                SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_SWIM11), 0);
            }
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryStartAddProjectile() {
    if (deluxe_air_move(this)) return TRUE;  // PORT: Deluxe mode
    if (!deluxe_throws(mOwnerSlot)) return FALSE;
    if (IsSameValueForTryStart(mPower, SLOT_PLAYER_STATE_POWER_PROJECTILE) != 0 &&
        HasLinkedObjectForTryStart(this) == 0 && IsValueAtLeastForTryStart(gProjectileCounts[mOwnerSlot], 2) == 0) {
        if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup1(HANDLER_ADVANCE_GROUND_MOVE5)) != 0 ||
            IsCurrentFuncEqualForTryStart(this, HandlerForGroup10(HANDLER_ADVANCE_SWIM8)) != 0 ||
            (IsCurrentFuncEqualForTryStart(this, HandlerForGroup10(HANDLER_ADVANCE_FALL21)) != 0 &&
             mJumpStage != SLOT_PLAYER_JUMP_STAGE_THIRD)) {
            if (IsProjectileKeyPressed() != 0) {
                SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_ADD_PROJECTILE), 0);
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryStartJumpOrSwimStroke() {
    s32 argument = 0;
    u32 contactFlags = mContactFlags;
    if ((contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) != 0 && (contactFlags & 0x1000000) == 0) {
        if ((contactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
            if (IsJumpKeyPressed() != 0) {
                SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_SWIM), (s32) &argument);
                return TRUE;
            }
        } else if (TryStartJump() != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryStartSquatSlipOrBlueShellSlide(s32 funcArgument) {
    if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup1(HANDLER_ADVANCE_SQUAT)) == 0) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0 && mMainTileContact.IsOnSlideSlope() != 0) {
            if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup15(HANDLER_ADVANCE_GROUND_MOVE62)) != 0) {
                if (IsDownKeyDownWrapper() != 0) {
                    switch (mPower) {
                        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                            UnlinkObjectIfLinked();
                            SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_BLUE_SHELL_SLIDE), 0);
                            return TRUE;
                        case SLOT_PLAYER_STATE_POWER_GIANT:
                            if (mMoveSpeed > 0 || (mSurfaceFlags & SLOT_PLAYER_SURFACE_LEFT_BOUND) == 0) {
                                SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_SLIP5), 0);
                                return TRUE;
                            }
                            break;
                        default:
                            if (mMoveSpeed <= 0 && (mSurfaceFlags & SLOT_PLAYER_SURFACE_LEFT_BOUND) != 0) {
                                SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_SQUAT8), funcArgument);
                            } else {
                                SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_SLIP6), 0);
                            }
                            return TRUE;
                    }
                }
                if (mMainTileContact.GetSlopeClass() == 4) {
                    s32 moveSpeed = mMoveSpeed;
                    if ((moveSpeed < 0 ? -moveSpeed : moveSpeed) < 0x1800) {
                        switch (mPower) {
                            case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                                UnlinkObjectIfLinked();
                                SetCurrentFunc(HandlerForGroup13(HANDLER_ADVANCE_BLUE_SHELL_SLIDE14), 0);
                                mEndCheckDelayTimer = SLOT_PLAYER_END_CHECK_DELAY_FRAMES;
                                return TRUE;
                            case SLOT_PLAYER_STATE_POWER_GIANT:
                                if (moveSpeed > 0 || (mSurfaceFlags & SLOT_PLAYER_SURFACE_LEFT_BOUND) == 0) {
                                    SetCurrentFunc(HandlerForGroup13(HANDLER_ADVANCE_SLIP9), 0);
                                    mEndCheckDelayTimer = SLOT_PLAYER_END_CHECK_DELAY_FRAMES;
                                    return TRUE;
                                }
                                break;
                            default:
                                if (moveSpeed <= 0 && (mSurfaceFlags & SLOT_PLAYER_SURFACE_LEFT_BOUND) != 0) {
                                    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_SQUAT11), funcArgument);
                                } else {
                                    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_SLIP7), 0);
                                    mEndCheckDelayTimer = SLOT_PLAYER_END_CHECK_DELAY_FRAMES;
                                }
                                return TRUE;
                        }
                    }
                }
            }
        } else if ((mContactFlags & 0x830000) == 0 &&
                   !(mDefaultActionTimer != 0 && mMainTileContact.ProbePipeEntranceBelow(NULL) != 0) &&
                   (mActionFlags & PLAYER_FLAG_CLAIMED_FOR_APPROACH) == 0 && IsDownKeyDownWrapper() != 0) {
            switch (mPower) {
                case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
                    UnlinkObjectIfLinked();
                    StartSoundStacked(0x15a, &mPos);
                    SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_BLUE_SHELL_SLIDE15), 0);
                    break;
                case SLOT_PLAYER_STATE_POWER_TINY:
                    if ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
                        mStatusFlags = mStatusFlags & ~PLAYER_FLAG_TINY_OUTSIDE_WATER;
                    }
                    return FALSE;
                case SLOT_PLAYER_STATE_POWER_GIANT:
                    return FALSE;
                default:
                    if (HasLinkedObjectForTryStart(this) != 0) {
                        return FALSE;
                    }
                    SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_SQUAT12), funcArgument);
                    break;
            }
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryStartTransitionFromGround() {
    if ((mContactFlags & 0x1000000) != 0) {
        SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_WALL_WALK4), 0);
        return TRUE;
    }
    if (TryStartSlip() != 0) {
        return TRUE;
    }
    if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup12(HANDLER_ADVANCE_ADD_PROJECTILE3)) != 0) {
        return FALSE;
    }
    if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup9(HANDLER_ADVANCE_SQUAT5)) == 0) {
        if (TryStartJumpOrSwimStroke() != 0) {
            return TRUE;
        }
        if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup1(HANDLER_ADVANCE_FALL2)) == 0) {
            u32 contactFlags = mContactFlags;
            if ((contactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED) == 0) {
                if ((contactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
                    mVelocity.y = 0;
                    if (mGroundContactTimer == 0) {
                        SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_SWIM18), 0);
                        return TRUE;
                    }
                } else {
                    mVelocity.y = 0;
                    if (mGroundContactTimer == 0) {
                        SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_FALL6), 0);
                        return TRUE;
                    }
                }
            }
        }
    }
    if (IsCurrentFuncEqualForTryStart(this, HandlerForGroup14(HANDLER_ADVANCE_FACING_REVERSAL10)) == 0) {
        if (!(IsSameValueForTryStart(mUnk_bb0, 1) != 0 &&
              IsCurrentFuncEqualForTryStart(this, HandlerForGroup1(HANDLER_ADVANCE_GROUND_MOVE7)) != 0)) {
            if (GetHorizontalDownBits() != 0 && mFacing != mFacingAtUpdateStart) {
                SetCurrentFunc(HandlerForGroup10(HANDLER_ADVANCE_FACING_REVERSAL6), 0);
                return TRUE;
            }
        }
        if (TryStartSquatSlipOrBlueShellSlide(0) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::TryStartSlip() {
    if (mMoveSpeed > 0 || (mSurfaceFlags & SLOT_PLAYER_SURFACE_LEFT_BOUND) == 0) {
        u32 contactFlags = mContactFlags;
        if ((contactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) == 0 && (contactFlags & 0x100000) != 0) {
            SetCurrentFunc(HandlerForGroup14(HANDLER_ADVANCE_SLIP11), 0);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SlotPlayer::SetCurrentFunc(SlotPlayerFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = -1;
            (this->*mCurrentFunc)(funcArgument);
        }
        SetTargetSpeedFunc(&SlotPlayer::AdvanceTargetSpeedFromInput);
        mKind = SLOT_PLAYER_KIND_NONE;
        mPrevFunc = mCurrentFunc;
        mCurrentFunc = newFunc;
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = 0;
            (this->*mCurrentFunc)(funcArgument);
        }
    }
    return TRUE;
}

static inline BOOL IsRotationHalfTurnForPosZ(SlotPlayer *slotPlayer) {
    return slotPlayer->mRotationAngle == 0x8000;
}

static inline BOOL IsRotationZeroForPosZ(SlotPlayer *slotPlayer) {
    return slotPlayer->mRotationAngle == 0;
}

static inline BOOL IsFuncDifferentForFacing(SlotPlayerFn *firstFunc, SlotPlayerFn *secondFunc) {
    return *firstFunc != *secondFunc;
}

static inline BOOL IsFuncSameForFacing(SlotPlayerFn *firstFunc, SlotPlayerFn *secondFunc) {
    return !IsFuncDifferentForFacing(firstFunc, secondFunc);
}

void SlotPlayer::UpdateFacingAndAdvanceCurrentFunc(s32 funcArgument) {
    if (mVelocity.y < 0xc00) {
        mMotionFlags &= ~PLAYER_FLAG_WALL_JUMP_RISING;
    }
    mFacingAtUpdateStart = mFacing;
    if ((mMotionFlags & 0x200000) == 0 &&
        (mMotionFlags & (PLAYER_FLAG_WALL_JUMP_RISING | PLAYER_FLAG_IN_BLUE_SHELL | 0x40000000)) == 0 &&
        (mActionFlags & PLAYER_FLAG_FACING_LOCKED) == 0 && mInputLockTimer == 0) {
        SlotPlayerFn comparedFunc = HandlerForGroup13(HANDLER_ADVANCE_SLIP10);
        if (IsFuncSameForFacing(&mCurrentFunc, &comparedFunc)) {
            if (mMoveSpeed * gSideSigns[mFacing] < 0) {
                mFacing ^= 1;
            }
        } else {
            s32 inputDirection = GetHorizontalDownBits();
            if (inputDirection != 0) {
                mFacing = gFacingByHorizontalBits[inputDirection];
            }
        }
    }
    if (mCurrentFunc == 0) {
        SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_GROUND_MOVE41), 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

void SlotPlayer::SetTargetSpeedFunc(SlotPlayerVoidNoArgFn targetSpeedFunc) {
    if (mTargetSpeedFunc != targetSpeedFunc) {
        mTargetSpeedFunc = targetSpeedFunc;
    }
}

static inline BOOL IsLinkSessionForModels(void) {
    return gLinkSessionKind != 0;
}

void SlotPlayer::AdvanceTargetSpeedFunc() {
    if (mTargetSpeedFunc == 0) {
        return;
    }
    (this->*mTargetSpeedFunc)();
}

void SlotPlayer::SetAfterMoveFunc(SlotPlayerVoidNoArgFn afterMoveFunc) {
    if (mAfterMoveFunc != afterMoveFunc) {
        mAfterMoveFunc = afterMoveFunc;
    }
}

void SlotPlayer::AdvanceAfterMoveFunc() {
    if (mAfterMoveFunc == 0) {
        return;
    }
    (this->*mAfterMoveFunc)();
}

BOOL SlotPlayer::TryCreateModelsOrLocateTexture() {
    if (!mCharacterModel.TryInitModels(mTableSetIndex, gAnimationFileIdByCharacter[mTableSetIndex])) {
        return FALSE;
    }
    if (!IsLinkSessionForModels()) {
        if (FindSlotFileData(FILE_ENEMY_W_TOBIRA_NSBMD) != NULL ||
            FindSlotFileData(FILE_ENEMY_W_TOBIRA_O_NSBMD) != NULL) {
            Tobira *newFirstTobira = new Tobira();
            mFirstTobira = newFirstTobira;
            if (mFirstTobira == NULL) {
                return FALSE;
            }
            if (!mFirstTobira->TryInitModelAndAnimationByKind(0)) {
                return FALSE;
            }
            Tobira *firstTobira = mFirstTobira;
            firstTobira->mPos.x = mPos.x;
            firstTobira->mPos.y = mPos.y;
            firstTobira->mPos.z = mPos.z;
        }
        if (FindSlotFileData(FILE_ENEMY_W_TOBIRA_B_NSBMD) != NULL ||
            FindSlotFileData(FILE_ENEMY_W_TOBIRA_K_NSBMD) != NULL) {
            Tobira *newSecondTobira = new Tobira();
            mSecondTobira = newSecondTobira;
            if (mSecondTobira == NULL) {
                return FALSE;
            }
            if (!mSecondTobira->TryInitModelAndAnimationByKind(1)) {
                return FALSE;
            }
            Tobira *secondTobira = mSecondTobira;
            secondTobira->mPos.x = mPos.x;
            secondTobira->mPos.y = mPos.y;
            secondTobira->mPos.z = mPos.z;
        }
    }
    return TRUE;
}

void SlotPlayer::UpdatePosZUnlessFlagged() {
    if ((mActionFlags & PLAYER_FLAG_KEEP_POS_Z) == 0) {
        RefreshPosZFromRotationAngle();
    }
}

void SlotPlayer::RefreshPosZFromRotationAngle() {
    if (IsRotationHalfTurnForPosZ(this)) {
        mPos.z = 0x100000;
        return;
    }
    if (IsRotationZeroForPosZ(this)) {
        mPos.z = -0x80000;
    }
}

void SlotPlayer::ResetState() {
    SetDeathStarted(mOwnerSlot, 0);
    SlotPlayerVoidNoArgFn nullFunc = 0;
    mTargetSpeedFunc = nullFunc;
    mAfterMoveFunc = nullFunc;
    mJumpKeyHistoryIndex = 0;
    mMoverPushedSideBits = 0;
    mDownKeyFrames = 0;
    mDownPressInFallLatch = 0;
    mRideId = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mMoveSpeed = 0;
    mTargetSpeed = 0;
    mSurfaceSpeed = 0;
    mContactSlopeAngle = 0;
    s8 shellModelShown = 0;
    if (mPower == SLOT_PLAYER_STATE_POWER_BLUE_SHELL) {
        shellModelShown = 1;
    }
    mShellModelShown = shellModelShown;
    mRotationAngle = 0x8000;
    mWallContactFrames = 0;
    mDrawScaleFactor = 0x1000;
    mJumpStage = 3;
    mJumpChainTimer = 0;
    mNoGravityTimer = 0;
    mUnk_baa = 2;
    mUnk_bab = 0;
    mPowerChangeState = 0;
    mSlopeTiltAngle = 0;
    mRotation.mAngleY = ComputeFacingAngle(mFacing);
    mVerticalTarget = -0x4000;
    mUnk_b72 = 0;
    mFacingReversalSpeed = 0;
    mVerticalAcceleration = *mVerticalAccelerationTable;
    RefreshFromPowerTable();
    mPowerScale = mPowerRecord->mScale;
    mDrawScaleXZFactor = mPowerRecord->mDrawScaleXZFactor;
    mDrawScaleYFactor = mPowerRecord->mDrawScaleYFactor;
    mScaleYFactor = 0x1000;
    mScaleYTimer = 0;
    mScaleYState = 0;
    mModelVerticalOffset = 0;
    mPowerChangeSoundOverride = 0;
    s32 modelScale = MUL_FIXED12_ROUNDED(mPowerScale, SLOT_PLAYER_MODEL_SCALE_FACTOR);
    mScale.x = modelScale;
    mScale.y = modelScale;
    mScale.z = modelScale;
    mIsAiming = 0;
    mAimAngle = 0;
    mMainTileContact.ResetBounds();
    s32 powerScale = mPowerScale;
    mColliderOffset.mX = MUL_FIXED12_ROUNDED(gSlotPlayerColliderParams.mOffsetX, powerScale);
    mColliderOffset.mY = MUL_FIXED12_ROUNDED(gSlotPlayerColliderParams.mOffsetY, powerScale);
    RefreshCollidersByAnimation(0);
    mMainTileContact.mPrevPos.mX = mMainTileContact.mPosition->x;
    mMainTileContact.mPrevPos.mY = mMainTileContact.mPosition->y;
    SetContactStamp();
    mIsContactRefreshEnabled = 1;
    mContactFlags = 0;
    mPrevContactFlags = 0;
    mUnk_7b1 = 0;
    mSecondInvulnerableTimer = 0;
    mInvulnerableTimer = 0;
    mNoGiveTimer = 0;
    mStompChainCount = 0;
    mStompJumpKind = 0;
    mAttackChainCount = 0;
    mSlipChainCount = 0;
    mSlipChainCount = 0;
    mGateTimer = 0;
    mUnk_bb9 = 0;
    mWallJumpLeftTimer = 0;
    mWallJumpRightTimer = 0;
    mCarryKeyTimer = 0;
    mUnk_b86 = 0;
    mWallJumpRepeatTimer = 0;
    mCenterTransientTimer = 0;
    mUnk_b88 = 0;
    mKnockBackEndTimer = 0;
    mEndCheckDelayTimer = 0;
    mLineAttachTimer = 0;
    mFlagClearTimer = 0;
    mLeftKeyFrames = 0;
    mRightKeyFrames = 0;
    mDefaultActionTimer = 0;
    mSpeedLimitTimer = 0;
    mMotionFlags = 0;
    mActionFlags = 0;
    mStatusFlags = PLAYER_FLAG_NO_SLOT_CONTACT;
    UpdatePosZUnlessFlagged();
    mTopTileValue = 0;
    mPrevTopTileValue = 0;
    mUnk_9d0 = 0;
    mBodyEmitterHandle = 0;
    mUnk_9d8 = 0;
    mUnk_9dc = 0;
    mCenterEmitterHandles[0] = 0;
    mCenterEmitterHandles[1] = 0;
    mCenterEmitterHandles[2] = 0;
    mCenterEmitterHandles[3] = 0;
    mCenterEmitterHandles[4] = 0;
    mCenterEmitterHandles[5] = 0;
    mCenterEmitterHandles[6] = 0;
    mCenterEmitterHandles[7] = 0;
    mUnk_a00 = 0;
    mTrackedEmitterHandles[0] = 0;
    mTrackedEmitterHandles[1] = 0;
    mTrackedEmitterHandles[2] = 0;
    mTrackedEmitterHandles[3] = 0;
    mTrackedEmitterHandles[4] = 0;
    mTrackedEmitterHandles[5] = 0;
    mTrackedEmitterHandles[6] = 0;
    mTrackedEmitterHandles[7] = 0;
    mTrackedEmitterHandles[8] = 0;
    mTrackedEmitterHandles[9] = 0;
    mTrackedEmitterHandles[10] = 0;
    mTrackedEmitterHandles[11] = 0;
    mTrackedEmitterHandles[12] = 0;
    mTrackedEmitterHandles[13] = 0;
    mTrackedEmitterHandles[14] = 0;
    mTrackedEmitterHandles[15] = 0;
    mTrackedEmitterHandles[16] = 0;
    mTrackedEmitterHandles[17] = 0;
    mTrackedEmitterHandles[18] = 0;
    mTrackedEmitterHandles[19] = 0;
    mTrackedEmitterHandles[20] = 0;
    mTrackedEmitterHandles[21] = 0;
    mTriplePositiveSecondEmitterHandle = 0;
    mTriplePositiveThirdEmitterHandle = 0;
    mTripleNegativeFirstEmitterHandle = 0;
    mTripleNegativeSecondEmitterHandle = 0;
    mTripleNegativeThirdEmitterHandle = 0;
    mTrackedPairFirstEmitterHandle = 0;
    mTrackedPairSecondEmitterHandle = 0;
    mPairPositiveFirstEmitterHandle = 0;
    mPairPositiveSecondEmitterHandle = 0;
    mPairNegativeFirstEmitterHandle = 0;
    mPairNegativeSecondEmitterHandle = 0;
    mGiantContactEmitterHandle = 0;
    mPowerThreeEmitterHandle = 0;
    mShootFlightEmitterHandle = 0;
    mSurfaceThreePositiveEmitterHandle = 0;
    mSurfaceThreeNegativeEmitterHandle = 0;
    mSurfacePositiveEmitterHandle = 0;
    mSurfaceNegativeEmitterHandle = 0;
    mSinglePositiveEmitterHandle = 0;
    mSingleNegativeEmitterHandle = 0;
    mHangSecondEmitterHandle = 0;
    mHangFirstEmitterHandle = 0;
    mWallSecondEmitterHandle = 0;
    mWallFirstEmitterHandle = 0;
    mHangWallEmitterHandle = 0;
    for (s32 i = 0; i < 3; i++) {
        mBigEmitterHandles[i] = 0;
        mSmallEmitterHandles[i] = 0;
    }
}

static inline BOOL IsBlueShellForInitOnCreate(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_BLUE_SHELL;
}

s32 SlotPlayer::TryInitOnCreate() {
    SlotPlayer *slotPlayer = this;
    u8 startKind = slotPlayer->mCreationParam >> 24;
    BOOL isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession != 0) {
        startKind = SLOT_PLAYER_START_ENTRANCE_BEHIND_LAYER;
    }
    slotPlayer->mPower = GetSlotPower(slotPlayer->mOwnerSlot);
    slotPlayer->mRequestedPower = slotPlayer->mPower;
    slotPlayer->mPrevPower = slotPlayer->mRequestedPower;
    slotPlayer->mFacing = slotPlayer->mPos.x <= ComputeViewCenterX(slotPlayer->mOwnerSlot) ? FACING_RIGHT : FACING_LEFT;
    s32 heapSize = 0x700;
    if (FindSlotFileData(FILE_ENEMY_W_TOBIRA_NSBMD) != NULL || FindSlotFileData(FILE_ENEMY_W_TOBIRA_O_NSBMD) != NULL) {
        heapSize += 0x100;
    }
    if (FindSlotFileData(FILE_ENEMY_W_TOBIRA_B_NSBMD) != NULL ||
        FindSlotFileData(FILE_ENEMY_W_TOBIRA_K_NSBMD) != NULL) {
        heapSize += 0x120;
    }
    if (TryCreateFittedHeap(heapSize, gProcessHeap) == 0) {
        return 0;
    }
    slotPlayer->mCharacterModel.SetRenderUserData(slotPlayer);
    slotPlayer->mTexturePatternAnimationIndex = -1;
    slotPlayer->StartTexturePatternAnimation(0);
    slotPlayer->mContainingRectId = gSlotEntries[slotPlayer->mOwnerSlot]->mContainingRectId;
    s32 materialDiffuse = gMaterialDiffuse;
    slotPlayer->mDiffuseColor.mChannels[0] = (materialDiffuse & 0x1f) << 8;
    slotPlayer->mDiffuseColor.mChannels[1] = ((materialDiffuse & 0x3e0) >> 5) << 8;
    slotPlayer->mDiffuseColor.mChannels[2] = ((materialDiffuse & 0x7c00) >> 10) << 8;
    slotPlayer->mDiffuseColor.mTargetChannels[0] = -1;
    slotPlayer->mDiffuseColor.mTargetChannels[1] = -1;
    slotPlayer->mDiffuseColor.mTargetChannels[2] = -1;
    s32 materialAmbient = gMaterialAmbient;
    slotPlayer->mAmbientColor.mChannels[0] = (materialAmbient & 0x1f) << 8;
    slotPlayer->mAmbientColor.mChannels[1] = ((materialAmbient & 0x3e0) >> 5) << 8;
    slotPlayer->mAmbientColor.mChannels[2] = ((materialAmbient & 0x7c00) >> 10) << 8;
    slotPlayer->mAmbientColor.mTargetChannels[0] = -1;
    slotPlayer->mAmbientColor.mTargetChannels[1] = -1;
    slotPlayer->mAmbientColor.mTargetChannels[2] = -1;
    slotPlayer->ClearAngleRecords();
    MTX_Identity43_(&slotPlayer->mAttachMatrix);
    s32 nodeIndex = 0;
    do {
        slotPlayer->mCharacterModel.mNodeMatrices[nodeIndex].mRows[3].x = slotPlayer->mPos.x;
        slotPlayer->mCharacterModel.mNodeMatrices[nodeIndex].mRows[3].y = slotPlayer->mPos.y;
        slotPlayer->mCharacterModel.mNodeMatrices[nodeIndex].mRows[3].z = slotPlayer->mPos.z;
        nodeIndex++;
    } while (nodeIndex < 5);
    slotPlayer->LinkObject(NULL);
    slotPlayer->mIsVisible = 1;
    slotPlayer->mUnk_7b6 = 0;
    slotPlayer->mVelocityLimit.x = 0x8000;
    slotPlayer->mVelocityLimit.y = 0x8000;
    slotPlayer->mVelocityLimit.z = 0;
    slotPlayer->mTargetVelocity.x = 0;
    slotPlayer->mTargetVelocity.y = 0;
    slotPlayer->mTargetVelocity.z = 0;
    slotPlayer->mUnk_c8 = 0x80;
    RefreshSpeedTables((slotPlayer->mCreationParam >> 16) & 0xf);
    slotPlayer->ResetState();
    switch (slotPlayer->mPower) {
        case SLOT_PLAYER_STATE_POWER_GIANT:
            gUnreadSlotValues[slotPlayer->mOwnerSlot] = 0;
            break;
        case SLOT_PLAYER_STATE_POWER_TINY:
            SetColorTimer(slotPlayer->mOwnerSlot, 0);
            break;
        default:
            SetColorTimer(slotPlayer->mOwnerSlot, 0);
            gUnreadSlotValues[slotPlayer->mOwnerSlot] = 0;
            break;
    }
    slotPlayer->mUnk_7bd = 4;
    slotPlayer->mUnk_7be = 0;
    slotPlayer->mUnk_7a6 = 0;
    slotPlayer->mViewCenterKind = SLOT_PLAYER_VIEW_FOLLOW_PLAYER;
    s32 funcArgument;
    switch (startKind) {
        case 1:
            slotPlayer->StartExitPipeUp();
            break;
        case SLOT_PLAYER_START_EXIT_PIPE_DOWN:
            slotPlayer->StartExitPipeDown();
            break;
        case SLOT_PLAYER_START_EXIT_PIPE_LEFT:
            slotPlayer->StartExitPipeLeft();
            break;
        case SLOT_PLAYER_START_EXIT_PIPE_RIGHT:
            slotPlayer->StartExitPipeRight();
            break;
        case SLOT_PLAYER_START_EXIT_FIRST_DOOR:
            slotPlayer->StartExitFirstDoor();
            break;
        case SLOT_PLAYER_START_ENTRANCE_BEHIND_LAYER:
            slotPlayer->StartEntranceBehindLayer();
            break;
        case SLOT_PLAYER_START_ENTRANCE_RISE:
            slotPlayer->StartEntranceRise();
            break;
        case SLOT_PLAYER_START_EXIT_WITHOUT_DOOR:
            slotPlayer->StartExitWithoutDoor();
            break;
        case SLOT_PLAYER_START_EXIT_SECOND_DOOR:
            slotPlayer->StartExitSecondDoor();
            break;
        case SLOT_PLAYER_START_PEA_PLANT_ENTRANCE:
            slotPlayer->StartPeaPlantEntrance();
            break;
        case SLOT_PLAYER_START_EXIT_PIPE_UP_SHORT:
            slotPlayer->StartExitPipeUpShort();
            break;
        case SLOT_PLAYER_START_EXIT_PIPE_DOWN_SHORT:
            slotPlayer->StartExitPipeDownShort();
            break;
        case SLOT_PLAYER_START_EXIT_PIPE_LEFT_SHORT:
            slotPlayer->StartExitPipeLeftShort();
            break;
        case SLOT_PLAYER_START_EXIT_PIPE_RIGHT_SHORT:
            slotPlayer->StartExitPipeRightShort();
            break;
        default:
            switch (startKind) {
                case SLOT_PLAYER_START_FALL:
                    slotPlayer->SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_FALL34), 0);
                    break;
                case SLOT_PLAYER_START_GROUND_POUND:
                    funcArgument = 0;
                    slotPlayer->SetCurrentFunc(HandlerForGroup7(HANDLER_ADVANCE_GROUND_POUND), (s32) &funcArgument);
                    break;
                case SLOT_PLAYER_START_SHELL_SLIDE_OR_SLIP:
                    if (IsBlueShellForInitOnCreate(slotPlayer)) {
                        slotPlayer->mEndCheckDelayTimer = 16;
                        slotPlayer->mVelocity.y = -0x4000;
                        slotPlayer->SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_BLUE_SHELL_SLIDE11), 0);
                    } else {
                        slotPlayer->SetCurrentFunc(HandlerForGroup9(HANDLER_ADVANCE_SLIP3), 0);
                    }
                    break;
                case SLOT_PLAYER_START_SWIM:
                    funcArgument = 1;
                    slotPlayer->SetCurrentFunc(HandlerForGroup15(HANDLER_ADVANCE_SWIM16), (s32) &funcArgument);
                    break;
                default:
                    slotPlayer->SetCurrentFunc(HandlerForGroup12(HANDLER_ADVANCE_GROUND_MOVE48), 0);
                    break;
            }
            slotPlayer->SetActionFunc(HandlerForGroup10(HANDLER_ADVANCE_DEFAULT_ACTION), 0);
            slotPlayer->mVelocity.y = -1;
            slotPlayer->RefreshSlopeFollowAndContactFlags(0);
            break;
    }
    slotPlayer->mCollider.SetupCollider(this, &gSlotPlayerColliderParams, 0);
    slotPlayer->mCollider.AddToColliderList();
    mSecondCollider.SetupCollider(this, &gSlotPlayerSecondColliderParams, 0);
    mLineRider.SetObjectAndLayer(this, 0);
    slotPlayer->mLifeRemoved = 0;
    mPathProgressTracker.InitForOwner(this);
    if (gInvincibleTimers[slotPlayer->mOwnerSlot] > 0x3c) {
        slotPlayer->RequestSoundForCurrentSlot(2);
        slotPlayer->SetInvincibleDrawFlag();
    }
    if ((slotPlayer->mActionFlags & PLAYER_FLAG_HIDDEN) != 0) {
        slotPlayer->mIsVisible = 0;
    } else {
        slotPlayer->mIsVisible = 1;
    }
    return 1;
}

void SlotPlayer::RefreshSurfaceFlagsAndClearBit() {
    RefreshSurfaceFlags();
    if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
        mStatusFlags &= ~0x80000;
    }
}

static inline BOOL IsKindDeathForTimeUp(SlotPlayer *slotPlayer) {
    return slotPlayer->mKind == SLOT_PLAYER_KIND_DEATH;
}

static inline BOOL IsLinkSessionForTimeUp(void) {
    return gLinkSessionKind != 0;
}

BOOL SlotPlayer::TryStartTimeUp() {
    // PORT: coop, the boss is beaten and the time is only counted into points: the partner who still walks must not die of it
    if (coop_campaign() && (gCourseEndFlags & (COURSE_END_SLOT_BITS | 0x20000)) != 0) return FALSE;
    if (((gTimeRemaining + 0xfff) >> 12) == 0) {
        if (!IsKindDeathForTimeUp(this)) {
            if (IsLinkSessionForTimeUp()) {
                SetActionFunc(HandlerForGroup10(HANDLER_ADVANCE_TIME_UP), 0);
            } else {
                SetActionFunc(HandlerForGroup13(HANDLER_ADVANCE_DEATH4), 0);
                CreateWithStartValues(PROCESS_KIND_ROUND_BANNER, ComputeCreateArgument(3, mTableSetIndex, 0), NULL,
                                      NULL, NULL, NULL);
            }
            return TRUE;
        }
    }
    return FALSE;
}

static inline BOOL IsRotationAngleHalfForFilters(SlotPlayer *slotPlayer) {
    return slotPlayer->mRotationAngle == 0x8000;
}

static inline BOOL IsRotationAngleZeroForFilters(SlotPlayer *slotPlayer) {
    return slotPlayer->mRotationAngle == 0;
}

void SlotPlayer::RefreshDepthFiltersAndAddCollider() {
    if ((mActionFlags & PLAYER_FLAG_SKIP_COLLIDER) != 0) {
        return;
    }
    if ((mContactFlags & 0x3c0) == 0) {
        mCollider.mDepthFilter = COLLIDER_DEPTH_FILTER_ANY;
        mMainTileContact.mDepthFilter = TILE_CONTACT_DEPTH_FILTER_ANY;
        mMainLineAttachment.mLayer = LINE_ATTACHMENT_LAYER_ANY;
    } else if (IsRotationAngleHalfForFilters(this)) {
        mCollider.mDepthFilter = 0;
        mMainTileContact.mDepthFilter = 0;
        mMainLineAttachment.mLayer = 0;
    } else if (IsRotationAngleZeroForFilters(this)) {
        mCollider.mDepthFilter = 1;
        mMainTileContact.mDepthFilter = 1;
        mMainLineAttachment.mLayer = 1;
    }
    mCollider.AddToColliderList();
}

static inline BOOL IsGiantForEmitters(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

static inline BOOL IsRotationAngleZeroForScan(SlotPlayer *slotPlayer) {
    return slotPlayer->mRotationAngle == 0;
}

void SlotPlayer::ScanSecondColliderOnPlayerDepth() {
    if (IsRotationAngleZeroForScan(this)) {
        mSecondCollider.mDepthFilter = 1;
    } else {
        mSecondCollider.mDepthFilter = 0;
    }
    SetNopContactCallback();
    mSecondCollider.RecordListContacts(0);
}

void SlotPlayer::ScanSecondColliderOnOtherDepth() {
    if (IsRotationAngleZeroForScan(this)) {
        mSecondCollider.mDepthFilter = 0;
    } else {
        mSecondCollider.mDepthFilter = 1;
    }
    SetNopContactCallback();
    mSecondCollider.RecordListContacts(0);
}

static inline BOOL IsSlotPlayerPowerGiant(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

static inline BOOL IsKindSevenForBlink(SlotPlayer *slotPlayer) {
    return slotPlayer->mKind == SLOT_PLAYER_KIND_SHOOT_OR_APPROACH;
}

BOOL SlotPlayer::AdvanceSlotTimersAndBlink() {
    if (!IsKindSevenForBlink(this)) {
        if (gColorTimers[mOwnerSlot] != 0) {
            gColorTimers[mOwnerSlot]--;
            if (mOwnerSlot == gCurrentSlot) {
                if (gColorTimers[mOwnerSlot] == 0) {
                    if (gInvincibleTimers[mOwnerSlot] <= 60) {
                        ClearOwnSoundRequest();
                    } else {
                        RequestSoundForCurrentSlot(2);
                    }
                }
            }
        }
        if (gInvincibleTimers[mOwnerSlot] != 0) {
            gInvincibleTimers[mOwnerSlot]--;
            if (mOwnerSlot == gCurrentSlot) {
                if (gInvincibleTimers[mOwnerSlot] == 60) {
                    if (gColorTimers[mOwnerSlot] == 0) {
                        ClearOwnSoundRequest();
                    } else {
                        RequestSoundForCurrentSlot(3);
                    }
                }
            }
        }
    }
    s32 colorTimer = gColorTimers[mOwnerSlot];
    if (colorTimer != 0) {
        if (colorTimer < 240) {
            u16 firstColor;
            u16 secondColor;
            if (((colorTimer >> 3) & 1) != 0) {
                firstColor = 0;
                secondColor = 0x3e0;
            } else {
                firstColor = gMaterialDiffuse;
                secondColor = gMaterialAmbient;
            }
            mDiffuseColor.ApproachColor(firstColor, 0x20);
            mAmbientColor.ApproachColor(secondColor, 0x20);
        }
        AddCenterTransient();
    } else {
        if (IsSlotPlayerPowerGiant(this)) {
            TryRequestPower(1);
            mInvulnerableTimer = SLOT_PLAYER_POWER_LOSS_INVULNERABLE;
            mPowerChangeSoundOverride = 1;
            if (gZoomFactorCounts[mOwnerSlot][1] != 0) {
                gZoomFactorCounts[mOwnerSlot][1]--;
            }
        }
        mDiffuseColor.ApproachColor(gMaterialDiffuse, 0x20);
        mAmbientColor.ApproachColor(gMaterialAmbient, 0x20);
    }
    if (gInvincibleTimers[mOwnerSlot] > 10) {
        mIsVisible = 1;
        if (gInvincibleTimers[mOwnerSlot] > 25) {
            CreateTrackedEmittersAtCenter();
        }
        return TRUE;
    }
    ClearInvincibleDrawFlag();
    if (gInvincibleTimers[mOwnerSlot] != 0) {
        mCollider.mParams.mSecondCategory = 2;
    }
    mAttackChainCount = 0;
    mCollider.mParams.mSecondCategory = 0;
    if ((mActionFlags & PLAYER_FLAG_HIDDEN) != 0) {
        mIsVisible = 0;
    } else if (IsKindSevenForBlink(this)) {
        mIsVisible = 1;
    } else if (mUnk_b76 >= 60) {
        if ((gCourseSceneFrames & 4) != 0) {
            mIsVisible = 0;
        } else {
            mIsVisible = 1;
        }
    } else if ((mExtraFlags & PLAYER_FLAG_NO_INVULNERABLE_BLINK) == 0 && mInvulnerableTimer != 0) {
        s32 blinkCounter = mInvulnerableTimer;
        s32 blinkMask;
        if (blinkCounter < 30) {
            blinkMask = 2;
        } else {
            blinkMask = 4;
        }
        if ((blinkCounter & blinkMask) != 0) {
            mIsVisible = 0;
        } else {
            mIsVisible = 1;
        }
    } else {
        mIsVisible = 1;
    }
    return FALSE;
}

void SlotPlayer::AdvanceEmitterTimers() {
    Vector emitterPos = ComputeCenterPos();
    emitterPos.z += 0x40000;
    for (s32 i = 0; i < 3; i++) {
        if (mEmitterTimers[i] != 0) {
            if (mPower == 0 || mPower == SLOT_PLAYER_STATE_POWER_TINY) {
                mSmallEmitterHandles[i] =
                    KeepOrAddEmitterEntry(mSmallEmitterHandles[i], 0x81, emitterPos, NULL, NULL, NULL, NULL);
            } else {
                mBigEmitterHandles[i] =
                    KeepOrAddEmitterEntry(mBigEmitterHandles[i], 0x80, emitterPos, NULL, NULL, NULL, NULL);
            }
            mEmitterTimers[i] = mEmitterTimers[i] - 1;
        } else {
            mBigEmitterHandles[i] = 0;
            mSmallEmitterHandles[i] = 0;
        }
    }
}

void SlotPlayer::CreatePairEmittersBySpeedSign() {
    Vector emitterPos(mPos.x, mPos.y, mPos.z + 0x40000);
    if (IsSlotPlayerPowerGiant(this)) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_SINK_DRIFT_MASK) == 0) {
            if (mMoveSpeed < 0) {
                mPairNegativeFirstEmitterHandle =
                    KeepOrAddEmitterEntry(mPairNegativeFirstEmitterHandle, 0x37, emitterPos, NULL, NULL, NULL, NULL);
                mPairNegativeSecondEmitterHandle =
                    KeepOrAddEmitterEntry(mPairNegativeSecondEmitterHandle, 0x38, emitterPos, NULL, NULL, NULL, NULL);
            } else if (mMoveSpeed > 0) {
                mPairPositiveFirstEmitterHandle =
                    KeepOrAddEmitterEntry(mPairPositiveFirstEmitterHandle, 0x35, emitterPos, NULL, NULL, NULL, NULL);
                mPairPositiveSecondEmitterHandle =
                    KeepOrAddEmitterEntry(mPairPositiveSecondEmitterHandle, 0x36, emitterPos, NULL, NULL, NULL, NULL);
            }
        }
    } else {
        KeepEmitter227At(emitterPos.x, emitterPos.y, emitterPos.z);
    }
}

void SlotPlayer::CreateTripleEmittersBySpeedSign() {
    Vector emitterPos(mPos.x, mPos.y, mPos.z + 0x40000);
    if (mMoveSpeed > 0) {
        mTrackedEmitterHandles[21] =
            KeepOrAddEmitterEntry(mTrackedEmitterHandles[21], 0xc4, emitterPos, NULL, NULL, NULL, NULL);
        mTriplePositiveSecondEmitterHandle =
            KeepOrAddEmitterEntry(mTriplePositiveSecondEmitterHandle, 0xc6, emitterPos, NULL, NULL, NULL, NULL);
        mTriplePositiveThirdEmitterHandle =
            KeepOrAddEmitterEntry(mTriplePositiveThirdEmitterHandle, 0xc8, emitterPos, NULL, NULL, NULL, NULL);
    } else if (mMoveSpeed < 0) {
        mTripleNegativeFirstEmitterHandle =
            KeepOrAddEmitterEntry(mTripleNegativeFirstEmitterHandle, 0xc3, emitterPos, NULL, NULL, NULL, NULL);
        mTripleNegativeSecondEmitterHandle =
            KeepOrAddEmitterEntry(mTripleNegativeSecondEmitterHandle, 0xc5, emitterPos, NULL, NULL, NULL, NULL);
        mTripleNegativeThirdEmitterHandle =
            KeepOrAddEmitterEntry(mTripleNegativeThirdEmitterHandle, 0xc7, emitterPos, NULL, NULL, NULL, NULL);
    }
}

void SlotPlayer::CreateTrackedEmitterPair() {
    Vector emitterPos(mPos);
    mTrackedPairFirstEmitterHandle =
        KeepOrAddEmitterEntry(mTrackedPairFirstEmitterHandle, 0xc1, emitterPos, NULL, NULL, NULL, NULL);
    mTrackedPairSecondEmitterHandle =
        KeepOrAddEmitterEntry(mTrackedPairSecondEmitterHandle, 0xc2, emitterPos, NULL, NULL, NULL, NULL);
}

void SlotPlayer::CreateSingleEmitterBySpeedSign() {
    Vector emitterPos(mPos);
    if (mMoveSpeed > 0) {
        mSinglePositiveEmitterHandle =
            KeepOrAddEmitterEntry(mSinglePositiveEmitterHandle, 0x33, emitterPos, NULL, NULL, NULL, NULL);
    } else if (mMoveSpeed < 0) {
        mSingleNegativeEmitterHandle =
            KeepOrAddEmitterEntry(mSingleNegativeEmitterHandle, 0x32, emitterPos, NULL, NULL, NULL, NULL);
    }
}

void SlotPlayer::CreateEmitterUnlessContactBits() {
    if ((mContactFlags & 0x430000) != 0) {
        return;
    }
    Vector emitterPos(mPos.x, mPos.y, mPos.z + 0x40000);
    CreateEmitterAt(0x34, &emitterPos);
}

void SlotPlayer::CreateEmitterUnlessSurfaceBit() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
        return;
    }
    Vector emitterPos(mPos.x, mPos.y, mPos.z + 0x40000);
    CreateEmitterAt(0xe2, &emitterPos);
}

void SlotPlayer::CreateEmittersByGiantUnlessSurface() {
    if ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
        return;
    }
    Vector emitterPos(mPos.x, mPos.y, mPos.z + 0x40000);
    if (IsGiantForEmitters(this)) {
        CreateEmitterAt(0x2d, &emitterPos);
        CreateEmitterAt(0x2e, &emitterPos);
        CreateEmitterAt(0x2f, &emitterPos);
        CreateEmitterAt(0x30, &emitterPos);
        CreateEmitterAt(0x31, &emitterPos);
    } else {
        CreateEmitterAt(0xe1, &emitterPos);
    }
}

void SlotPlayer::CreateEmitterPairAtBody() {
    CreateEmitterAt(0xee, &mPos);
    CreateEmitterAt(0xef, &mPos);
}

void SlotPlayer::CreateEmitterPairWhenBelowSurface() {
    if (mSurfacePosY - mPos.y > 0x18000) {
        CreateEmitterPairAtBody();
    }
}

void SlotPlayer::CreateEmitterPairAtCenterHeight() {
    Vector emitterPos(mPos.x, mPos.y + mTopBoundsThird, mPos.z);
    CreateEmitterAt(0x87, &emitterPos);
    CreateEmitterAt(0x88, &emitterPos);
}

void SlotPlayer::CreateEmitterPairWhenSurfaceIsFar() {
    if (mSurfacePosY - mPos.y <= 0x30000) {
        return;
    }
    CreateEmitterPairAtCenterHeight();
}

void SlotPlayer::NopBeforeLifeRemovedReset() {}

void SlotPlayer::CreateEmittersOnSurfaceBitFlip() {
    s32 sizeArgument;
    Vector groundPos(mPos.x, mSurfacePosY, mPos.z);
    if (mPendingDamageKind != SLOT_PLAYER_PENDING_DEATH_RISE_SOUND) {
        if (mPendingDamageKind != SLOT_PLAYER_PENDING_DEATH_POWER_CHANGE) {
            if ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0 &&
                (mPrevContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) == 0) {
                switch (mPower) {
                    case 0:
                    case SLOT_PLAYER_STATE_POWER_TINY:
                        sizeArgument = 0x1000;
                        CreateEmitterAt(0x114, &groundPos);
                        CreateEmitterAt(0x115, &groundPos);
                        CreateEmitterAt(0x116, &groundPos);
                        break;
                    case SLOT_PLAYER_STATE_POWER_GIANT:
                        sizeArgument = 0x3000;
                        CreateEmitterAt(0x110, &groundPos);
                        CreateEmitterAt(0x111, &groundPos);
                        CreateEmitterAt(0x112, &groundPos);
                        break;
                    default:
                        sizeArgument = 0x1800;
                        CreateEmitterAt(0x10e, &groundPos);
                        CreateEmitterAt(0x10f, &groundPos);
                        CreateEmitterAt(0x113, &groundPos);
                        break;
                }
                groundPos.y = groundPos.y - 0x8000;
                CreateWithStartValues(PROCESS_KIND_EF_WATER, 0, &groundPos, 0, &sizeArgument, 0);
                if (mPower == SLOT_PLAYER_STATE_POWER_TINY) {
                    StartSoundStacked(0x165, &mPos);
                } else {
                    StartSoundStacked(0x164, &mPos);
                }
            } else if ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) == 0 &&
                       (mPrevContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
                switch (mPower) {
                    case 0:
                    case SLOT_PLAYER_STATE_POWER_TINY:
                        CreateEmitterAt(0xe7, &groundPos);
                        CreateEmitterAt(0xe8, &groundPos);
                        CreateEmitterAt(0xe9, &groundPos);
                        break;
                    case SLOT_PLAYER_STATE_POWER_GIANT:
                    default:
                        CreateEmitterAt(0xe4, &groundPos);
                        CreateEmitterAt(0xe5, &groundPos);
                        CreateEmitterAt(0xe6, &groundPos);
                        break;
                }
            }
            if (gSurfaceInitValueBySlot[mOwnerSlot] == 1) {
                if (((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0 &&
                     (mPrevContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) == 0) ||
                    ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) == 0 &&
                     (mPrevContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0)) {
                    AddSurfaceRipple(mPos.x, gSurfaceRippleAmplitudeIndices[mPower]);
                }
            }
        }
    }
}

void SlotPlayer::NopSlotPlayer() {}

void SlotPlayer::CreateTrackedEmitterAtBody() {
    Vector emitterPos(mPos);
    mBodyEmitterHandle = KeepOrAddEmitterEntry(mBodyEmitterHandle, 0x82, emitterPos, 0, 0, 0, 0);
}

void SlotPlayer::CreateCenterEmitters() {
    Vector emitterPos = ComputeCenterPos();
    if (mPower == 0 || mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        mCenterEmitterHandles[0] =
            KeepOrAddEmitterEntry(mCenterEmitterHandles[0], 0x62, emitterPos, NULL, NULL, NULL, GetEmitterKeeper());
        mCenterEmitterHandles[1] =
            KeepOrAddEmitterEntry(mCenterEmitterHandles[1], 0x63, emitterPos, NULL, NULL, NULL, GetEmitterKeeper());
        mCenterEmitterHandles[2] =
            KeepOrAddEmitterEntry(mCenterEmitterHandles[2], 0x64, emitterPos, NULL, NULL, NULL, GetEmitterKeeper());
        mCenterEmitterHandles[3] =
            KeepOrAddEmitterEntry(mCenterEmitterHandles[3], 0x65, emitterPos, NULL, NULL, NULL, GetEmitterKeeper());
    } else {
        mCenterEmitterHandles[4] =
            KeepOrAddEmitterEntry(mCenterEmitterHandles[4], 0x66, emitterPos, NULL, NULL, NULL, NULL);
        mCenterEmitterHandles[5] =
            KeepOrAddEmitterEntry(mCenterEmitterHandles[5], 0x67, emitterPos, NULL, NULL, NULL, NULL);
        mCenterEmitterHandles[6] =
            KeepOrAddEmitterEntry(mCenterEmitterHandles[6], 0x68, emitterPos, NULL, NULL, NULL, NULL);
        mCenterEmitterHandles[7] =
            KeepOrAddEmitterEntry(mCenterEmitterHandles[7], 0x69, emitterPos, NULL, NULL, NULL, NULL);
    }
}

BOOL SlotPlayer::DoesAnimationReachListedFrame() {
    switch (mAnimationIndex) {
        case PLAYER_ANIMATION_WALK:
            if (mTableSetIndex == 1) {
                if (DoesAnimationReachFrame(0xf) != 0 || DoesAnimationReachFrame(0x2d) != 0) {
                    return TRUE;
                }
            } else {
                if (DoesAnimationReachFrame(9) != 0 || DoesAnimationReachFrame(0x22) != 0) {
                    return TRUE;
                }
            }
            break;
        case PLAYER_ANIMATION_CARRY_WALK:
            if (DoesAnimationReachFrame(0xf) != 0 || DoesAnimationReachFrame(0x2d) != 0) {
                return TRUE;
            }
            break;
        case PLAYER_ANIMATION_RUN:
            if (mTableSetIndex == 1) {
                if (DoesAnimationReachFrame(0xf) != 0 || DoesAnimationReachFrame(0x2d) != 0) {
                    return TRUE;
                }
            } else {
                if (DoesAnimationReachFrame(7) != 0 || DoesAnimationReachFrame(0x26) != 0) {
                    return TRUE;
                }
            }
            break;
        case PLAYER_ANIMATION_B_DASH:
        case PLAYER_ANIMATION_B_DASH_TWO:
            if (DoesAnimationReachFrame(7) != 0 || DoesAnimationReachFrame(0x28) != 0) {
                return TRUE;
            }
            break;
        case PLAYER_ANIMATION_BIG_WALK:
            if (DoesAnimationReachFrame(5) != 0 || DoesAnimationReachFrame(0x19) != 0) {
                return TRUE;
            }
            break;
    }
    return FALSE;
}

static inline BOOL IsPowerTinyForEmitters(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_TINY;
}

void SlotPlayer::CreateEmittersByContactAndSurface() {
    s32 sizeArgument;
    if (mAnimationIndex == PLAYER_ANIMATION_BIG_WALK) {
        if ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0) {
            s32 surfaceDistance = mSurfacePosY - mPos.y;
            Vector emitterPos(mPos.x, mPos.y + mTopBoundsThird, mPos.z);
            if (surfaceDistance > 0x30000) {
                if (DoesAnimationReachFrame(0) != 0) {
                    if (mFacing == FACING_LEFT) {
                        CreateEmitterAt(0x8d, &emitterPos);
                        CreateEmitterAt(0x8e, &emitterPos);
                    } else {
                        CreateEmitterAt(0x89, &emitterPos);
                        CreateEmitterAt(0x8a, &emitterPos);
                    }
                } else if (DoesAnimationReachFrame(0x13) != 0) {
                    if (mFacing == FACING_LEFT) {
                        CreateEmitterAt(0x8f, &emitterPos);
                        CreateEmitterAt(0x90, &emitterPos);
                    } else {
                        CreateEmitterAt(0x8b, &emitterPos);
                        CreateEmitterAt(0x8c, &emitterPos);
                    }
                }
            } else if (surfaceDistance < 0x10000) {
                if (DoesAnimationReachFrame(0) != 0 || DoesAnimationReachFrame(0x13) != 0) {
                    sizeArgument = 0x1800;
                    emitterPos.SetComponents(mPos.x + (mFacing == FACING_LEFT ? -0x10000 : 0x10000), mSurfacePosY,
                                             mPos.z + 0x20000);
                    CreateEmitterAt(0x10e, &emitterPos);
                    CreateEmitterAt(0x10f, &emitterPos);
                    CreateEmitterAt(0x113, &emitterPos);
                    CreateWithStartValues(PROCESS_KIND_EF_WATER, 0, &emitterPos, NULL, &sizeArgument, NULL);
                    if (gSurfaceInitValueBySlot[mOwnerSlot] == 1) {
                        AddSurfaceRipple(mPos.x, 2);
                    }
                }
            }
        } else {
            if ((mContactFlags & SLOT_PLAYER_CONTACT_SINK_DRIFT_MASK) != 0) {
                return;
            }
            if (DoesAnimationReachFrame(0) != 0) {
                if (mFacing == FACING_LEFT) {
                    CreateEmitterAt(0x3b, &mPos);
                } else {
                    CreateEmitterAt(0x39, &mPos);
                }
                return;
            }
            if (DoesAnimationReachFrame(0x13) == 0) {
                return;
            }
            if (mFacing == FACING_LEFT) {
                CreateEmitterAt(0x3c, &mPos);
            } else {
                CreateEmitterAt(0x3a, &mPos);
            }
        }
        return;
    }
    if ((mContactFlags & SLOT_PLAYER_CONTACT_ICE) != 0) {
        if ((mStatusFlags & PLAYER_FLAG_NO_ICE_EMITTERS) != 0) {
            return;
        }
        if (mMoveSpeed < 0) {
            mTrackedEmitterHandles[19] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[19], 0xbd, mPos, NULL, NULL, NULL, NULL);
            mTrackedEmitterHandles[20] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[20], 0xbf, mPos, NULL, NULL, NULL, NULL);
        } else if (mMoveSpeed > 0) {
            mTrackedEmitterHandles[17] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[17], 0xbe, mPos, NULL, NULL, NULL, NULL);
            mTrackedEmitterHandles[18] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[18], 0xc0, mPos, NULL, NULL, NULL, NULL);
        }
        return;
    }
    if ((mSurfaceFlags & 0x20) != 0) {
        if (mMoveSpeed < 0) {
            mTrackedEmitterHandles[10] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[10], 0xf0, mPos, NULL, NULL, NULL, NULL);
        } else if (mMoveSpeed > 0) {
            mTrackedEmitterHandles[9] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[9], 0xf1, mPos, NULL, NULL, NULL, NULL);
        }
        return;
    }
    if ((mSurfaceFlags & 0x40) != 0 || (mPrevContactFlags & SLOT_PLAYER_CONTACT_BEST_SINK_DRIFT) != 0) {
        if (mMoveSpeed < 0) {
            mTrackedEmitterHandles[12] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[12], 0xec, mPos, NULL, NULL, NULL, NULL);
        } else if (mMoveSpeed > 0) {
            mTrackedEmitterHandles[11] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[11], 0xed, mPos, NULL, NULL, NULL, NULL);
        }
        return;
    }
    if (IsPowerTinyForEmitters(this) && (mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) != 0 &&
        (mStatusFlags & PLAYER_FLAG_TINY_OUTSIDE_WATER) != 0) {
        CreateTrackedEmittersBySpeedSign();
        return;
    }
    if ((mContactFlags & SLOT_PLAYER_CONTACT_FLAG_TILE_OR_LIMIT) == 0) {
        return;
    }
    if ((mContactFlags & SLOT_PLAYER_CONTACT_CENTER_UNDER_SURFACE) != 0) {
        return;
    }
    CreateTrackedEmittersBySpeedSign();
}

void SlotPlayer::CreateTrackedEmittersBySpeedSign() {
    if (mMoveSpeed < 0) {
        CreateTrackedEmittersLeft();
    } else if (mMoveSpeed > 0) {
        CreateTrackedEmittersRight();
    }
}

void SlotPlayer::CreateTrackedEmittersRight() {
    mTrackedEmitterHandles[13] = KeepOrAddEmitterEntry(mTrackedEmitterHandles[13], 0x58, mPos, NULL, NULL, NULL, NULL);
    mTrackedEmitterHandles[14] = KeepOrAddEmitterEntry(mTrackedEmitterHandles[14], 0x59, mPos, NULL, NULL, NULL, NULL);
}

void SlotPlayer::CreateTrackedEmittersLeft() {
    mTrackedEmitterHandles[15] = KeepOrAddEmitterEntry(mTrackedEmitterHandles[15], 0x5a, mPos, NULL, NULL, NULL, NULL);
    mTrackedEmitterHandles[16] = KeepOrAddEmitterEntry(mTrackedEmitterHandles[16], 0x5b, mPos, NULL, NULL, NULL, NULL);
}

void SlotPlayer::CreateEmitterPairAtPoint(Vector *emitterPos) {
    CreateEmitterAt(0x117, emitterPos);
    CreateEmitterAt(0x118, emitterPos);
}

void SlotPlayer::CreateTripleEmittersByFacing(Vector *emitterPos, s32 facingIndex) {
    if (facingIndex == 1) {
        CreateEmitterAt(0x104, emitterPos);
        CreateEmitterAt(0x105, emitterPos);
        CreateEmitterAt(0x106, emitterPos);
    } else {
        CreateEmitterAt(0x107, emitterPos);
        CreateEmitterAt(0x108, emitterPos);
        CreateEmitterAt(0x109, emitterPos);
    }
}

void SlotPlayer::CreateTrackedEmitterByFacing(Vector *emitterPos, s32 facingIndex) {
    if (facingIndex == 1) {
        mTrackedEmitterHandles[3] =
            KeepOrAddEmitterEntry(mTrackedEmitterHandles[3], 0x10a, *emitterPos, NULL, NULL, NULL, NULL);
    } else {
        mTrackedEmitterHandles[2] =
            KeepOrAddEmitterEntry(mTrackedEmitterHandles[2], 0x10b, *emitterPos, NULL, NULL, NULL, NULL);
    }
}

void SlotPlayer::CreateSpinJumpEmitterPair() {
    Vector emitterPos(mPos);
    CreateEmitterAt(0xf3, &emitterPos);
    CreateEmitterAt(0xf4, &emitterPos);
}

void SlotPlayer::CreateTrackedEmittersByPower() {
    Vector emitterPos(mPos);
    switch (mPower) {
        case 0:
        case SLOT_PLAYER_STATE_POWER_TINY:
            mTrackedEmitterHandles[4] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[4], 0x101, emitterPos, NULL, NULL, NULL, NULL);
            mTrackedEmitterHandles[5] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[5], 0x102, emitterPos, NULL, NULL, NULL, NULL);
            break;
        case SLOT_PLAYER_STATE_POWER_GIANT:
            mPowerThreeEmitterHandle =
                KeepOrAddEmitterEntry(mPowerThreeEmitterHandle, 0x84, emitterPos, NULL, NULL, NULL, NULL);
            break;
        default:
            mTrackedEmitterHandles[6] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[6], 0xd6, emitterPos, NULL, NULL, NULL, NULL);
            mTrackedEmitterHandles[7] =
                KeepOrAddEmitterEntry(mTrackedEmitterHandles[7], 0xd7, emitterPos, NULL, NULL, NULL, NULL);
            break;
    }
}

void SlotPlayer::CreateEmitterByPower() {
    Vector emitterPos(mPos);
    if (mPower == 0 || mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        CreateEmitterAt(0x103, &emitterPos);
    } else {
        CreateEmitterAt(0x9f, &emitterPos);
    }
}

void SlotPlayer::CreateManyEmittersAtBody() {
    Vector emitterPos(mPos);
    CreateEmitterAt(0x21, &emitterPos);
    CreateEmitterAt(0x22, &emitterPos);
    CreateEmitterAt(0x23, &emitterPos);
    CreateEmitterAt(0x24, &emitterPos);
    CreateEmitterAt(0x25, &emitterPos);
    CreateEmitterAt(0x26, &emitterPos);
    CreateEmitterAt(0x27, &emitterPos);
    CreateEmitterAt(0x28, &emitterPos);
    CreateEmitterAt(0x29, &emitterPos);
    CreateEmitterAt(0x2a, &emitterPos);
    CreateEmitterAt(0x2b, &emitterPos);
    CreateEmitterAt(0x2c, &emitterPos);
}

void SlotPlayer::CreateSingleEmitterAtBody() {
    Vector emitterPos(mPos);
    CreateEmitterAt(0xa9, &emitterPos);
}

void SlotPlayer::CreateRandomEmitterRowAtPoint(Vector *emitterPos) {
    s32 i;
    u32 rowIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 3) >> 15;
    const u32 *idRow = gRandomEmitterIdRows[rowIndex];
    for (i = 0; i < 5; i++) {
        CreateEmitterAt(*idRow, emitterPos);
        idRow++;
    }
}

void SlotPlayer::CreateEmittersAtTwoJoints() {
    Vector jointPos;
    Vec3 *jointRow = &mCharacterModel.mNodeMatrices[6].mRows[3];
    jointPos.x = jointRow->x;
    jointPos.y = jointRow->y;
    jointPos.z = jointRow->z;
    CreateEmitterAt(0x73, &jointPos);
    jointRow = &mCharacterModel.mNodeMatrices[7].mRows[3];
    jointPos.x = jointRow->x;
    jointPos.y = jointRow->y;
    jointPos.z = jointRow->z;
    CreateEmitterAt(0x73, &jointPos);
}

void SlotPlayer::CreateTrackedEmittersAtCenter() {
    Vector emitterPos = ComputeCenterPos();
    mTrackedEmitterHandles[0] =
        KeepOrAddEmitterEntry(mTrackedEmitterHandles[0], 0xfb, emitterPos, NULL, NULL, NULL, NULL);
    mTrackedEmitterHandles[1] =
        KeepOrAddEmitterEntry(mTrackedEmitterHandles[1], 0xfc, emitterPos, NULL, NULL, NULL, NULL);
}

void SlotPlayer::AddCenterTransient() {
    if (mCenterTransientTimer != 0) {
        return;
    }
    u32 tableIndex = ((u32) gCourseFrames >> 2) & 0xf;
    Vector emitterPos = ComputeCenterPos();
    emitterPos.x = emitterPos.x + gCenterTransientOffsetXTable[tableIndex];
    emitterPos.y = emitterPos.y + gCenterTransientOffsetYTable[tableIndex];
    if (AddTransientForSlotToPool(0x14, &emitterPos, mOwnerSlot) != 0) {
        mCenterTransientTimer = SLOT_PLAYER_CENTER_TRANSIENT_FRAMES;
    }
}

void SlotPlayer::AdvanceScaleYState() {
    DecrementSignedHalfwordUnlessZero(&mScaleYTimer);
    switch (mScaleYState) {
        case 0:
            if (ApproachTargetValueByFraction(&mScaleYFactor, 0x1000, 0x800, 0x1000, 0x100) == 0) {
                mScaleYState = mScaleYState + 1;
            }
            break;
        case 1:
            break;
        case SLOT_PLAYER_SCALE_Y_STATE_SHRINK:
            if (ApproachTargetValueByFraction(&mScaleYFactor, 0x400, 0x800, 0x1000, 0x100) == 0) {
                mScaleYState = mScaleYState + 1;
                mScaleYTimer = 0xb4;
            }
            break;
        default:
            if (mScaleYTimer == 0) {
                mScaleYState = 0;
            }
            break;
    }
}

void SlotPlayer::AdvanceInputFrameCounters() {
    if (IsRunMaskDown() != 0 && IsRunMaskPressed() == 0) {
        mRunDownTimer = SLOT_PLAYER_RUN_DOWN_FRAMES;
    } else if (mRunDownTimer != 0) {
        mRunDownTimer = mRunDownTimer - 1;
    }
    DecrementByteUnlessZero(&mCarryKeyTimer);
    if (IsCarryKeyPressedSettingOneOrTwo() != 0) {
        mCarryKeyTimer = 8;
    }
    if (IsOnlyDownKeyDownViaDirectionBits() != 0) {
        if (mDownPressInFallLatch == 0) {
            return;
        }
        mDownKeyFrames = mDownKeyFrames + 1;
        if (mDownKeyFrames > SLOT_PLAYER_DOWN_KEY_FRAMES_LIMIT) {
            mDownKeyFrames = SLOT_PLAYER_DOWN_KEY_FRAMES_LIMIT;
        }
    } else {
        mDownKeyFrames = 0;
        mDownPressInFallLatch = 0;
    }
}

void SlotPlayer::UpdateAimAngle() {
    s32 aimAngle;
    if (IsAimRequested() != 0) {
        switch (mAnimationIndex) {
            case PLAYER_ANIMATION_WAIT:
            case PLAYER_ANIMATION_RUN:
            case PLAYER_ANIMATION_B_DASH:
            case PLAYER_ANIMATION_B_DASH_TWO:
            case PLAYER_ANIMATION_BT_WAIT:
            case PLAYER_ANIMATION_BT_SURPRISE: {
                Vector jointPos;
                Vec3 *jointRow = &mCharacterModel.mNodeMatrices[4].mRows[3];
                jointPos.x = jointRow->x;
                jointPos.y = jointRow->y;
                jointPos.z = jointRow->z;
                mIsAiming = 1;
                u8 facingIndex = mFacing;
                if ((facingIndex == 1 && jointPos.x <= gAimPos[0]) || (facingIndex == 0 && jointPos.x >= gAimPos[0])) {
                    aimAngle = 0;
                } else {
                    s32 distance = gAimPos[0] - jointPos.x;
                    if (distance < 0) {
                        distance = -distance;
                    }
                    aimAngle = ComputeAngleFromComponents(-(gAimPos[1] - jointPos.y), distance);
                    if (aimAngle < -0x2000) {
                        aimAngle = -0x2000;
                    } else if (aimAngle > 0x1000) {
                        aimAngle = 0x1000;
                    }
                }
                break;
            }
            default:
                aimAngle = 0;
                break;
        }
        if ((mExtraFlags & PLAYER_FLAG_HOLD_AIM_ANGLE) == 0 || aimAngle != 0) {
            if (ApproachTargetAngleByDivisor(&mAimAngle, aimAngle, 4, 0x2000, 0x800) == 0) {
                if (mAimAngle == 0) {
                    mIsAiming = 0;
                }
            }
        }
        SetAimRequested(0);
        return;
    }
    if (mIsAiming == 0) {
        return;
    }
    if ((mExtraFlags & PLAYER_FLAG_HOLD_AIM_ANGLE) != 0) {
        return;
    }
    if (ApproachTargetAngleByDivisor(&mAimAngle, 0, 4, 0x2000, 0x800) != 0) {
        return;
    }
    if (mAimAngle == 0) {
        mIsAiming = 0;
    }
}

static inline BOOL IsLinkSessionActive(void) {
    return gLinkSessionKind != 0;
}

static inline BOOL IsKindSevenOnExecute(SlotPlayer *slotPlayer) {
    return slotPlayer->mKind == SLOT_PLAYER_KIND_SHOOT_OR_APPROACH;
}

static inline BOOL IsKindDeathOnExecute(SlotPlayer *slotPlayer) {
    return slotPlayer->mKind == SLOT_PLAYER_KIND_DEATH;
}

BOOL SlotPlayer::AdvanceOnExecute() {
    if (mPaused != 0) {
        if ((mActionFlags & PLAYER_FLAG_HIDDEN) != 0) {
            mIsVisible = 0;
        } else {
            mIsVisible = 1;
        }
        return TRUE;
    }
    if ((mActionFlags & PLAYER_FLAG_INPUT_CLEARED) != 0) {
        ClearInputBits();
    } else {
        RefreshInputBits();
    }
    if ((mStatusFlags & PLAYER_FLAG_HORIZONTAL_INPUT_CLEARED) != 0) {
        ClearHorizontalInputBits();
    }
    AdvanceInputFrameCounters();
    mCollider.RemoveFromColliderList();
    mUnk_774 = 0;
    if (mFacingReversalSpeed != 0) {
        if (mFacingReversalSpeed < 0) {
            if (IsLeftKeyDown() == 0) {
                mFacingReversalSpeed = 0;
            }
        } else {
            if (IsRightKeyDown() == 0) {
                mFacingReversalSpeed = 0;
            }
        }
    }
    mUnk_bae = 0;
    mMotionFlags = mMotionFlags & ~(PLAYER_FLAG_NOT_ON_GROUND_NET_OR_MONKEY | 0x10);
    mActionFlags &= ~PLAYER_FLAG_ABOVE_NO_RUN_SPEED;
    AdvanceScaleYState();
    if (AdvanceActionFuncOrDefault(0) != 0) {
        if ((mActionFlags & PLAYER_FLAG_HIDDEN) != 0) {
            mIsVisible = 0;
        } else {
            mIsVisible = 1;
        }
    } else {
        if (mVelocity.y <= 0x2000) {
            mStatusFlags &= ~PLAYER_FLAG_SWIM_EXIT_RISE;
        }
        if (AdvancePowerChange() != 0) {
            RefreshCollidersByAnimation(1);
            gIsTileProbeBitsMasked = 1;
            mMainTileContact.RefreshPlayerContacts(this);
            gIsTileProbeBitsMasked = 0;
            mIsVisible = 1;
            mMoverPushedSideBits = 0;
        } else {
            RefreshSpeedTables((mCreationParam >> 16) & 0xf);
            if (!IsKindSevenOnExecute(this)) {
                gUnreadSlotValues[mOwnerSlot] = 0;
                DecrementSignedHalfwordUnlessZero(&mUnk_b78);
                DecrementByteUnlessZero(&mSecondInvulnerableTimer);
                if (DecrementSignedHalfwordUnlessZero(&mInvulnerableTimer) == 0) {
                    mExtraFlags &= ~PLAYER_FLAG_NO_INVULNERABLE_BLINK;
                }
                DecrementByteUnlessZero(&mNoGiveTimer);
                DecrementByteUnlessZero(&mJumpChainTimer);
                DecrementByteUnlessZero(&mUnk_bab);
                DecrementSignedHalfwordUnlessZero(&mGateTimer);
                DecrementByteUnlessZero(&mUnk_bb9);
                DecrementSignedHalfwordUnlessZero(&mNoGravityTimer);
                DecrementByteUnlessZero(&mWallJumpLeftTimer);
                DecrementByteUnlessZero(&mWallJumpRightTimer);
                DecrementByteUnlessZero(&mTreeClimbEndTimer);
                DecrementByteUnlessZero(&mInputLockTimer);
                DecrementByteUnlessZero(&mWallJumpRepeatTimer);
                DecrementByteUnlessZero(&mCenterTransientTimer);
                DecrementSignedHalfwordUnlessZero(&mUnk_b88);
                DecrementByteUnlessZero(&mKnockBackEndTimer);
                DecrementSignedByteUnlessZero(&mEndCheckDelayTimer);
                DecrementSignedHalfwordUnlessZero(&mLineAttachTimer);
                DecrementByteUnlessZero(&mSpeedLimitTimer);
            }
            AdvanceSlotTimersAndBlink();
            AdvanceEmitterTimers();
            StartFirstApplicableHandler();
            if (mActionsBlocked == 0) {
                mStatusFlags &= ~PLAYER_FLAG_NO_ICE_EMITTERS;
                UpdateFacingAndAdvanceCurrentFunc(0);
                RefreshCollidersByAnimation(0);
                AdvanceMovement();
                AdvanceAfterMoveFunc();
                if (!IsKindDeathOnExecute(this)) {
                    RefreshDepthFiltersAndAddCollider();
                }
                if ((u16) (mCollider.mContactCategoryBits & 1) == 0) {
                    if (mInvulnerableTimer == 0) {
                        mStatusFlags &= ~PLAYER_FLAG_NO_SLOT_CONTACT;
                    }
                }
            }
        }
    }
    if (!IsLinkSessionActive()) {
        UpdateAimAngle();
    }
    RefreshCarryAnimationBlend();
    mGuidedByObjectState.mContactThisCall = 0;
    if ((mActionFlags & PLAYER_FLAG_INPUT_CLEARED) != 0 || (mStatusFlags & PLAYER_FLAG_HORIZONTAL_INPUT_CLEARED) != 0) {
        RefreshInputBits();
    }
    s8 pressedHistorySlot = mOwnerSlot;
    gJumpPressedHistory[pressedHistorySlot][mJumpKeyHistoryIndex] = IsJumpKeyPressed();
    s8 downHistorySlot = mOwnerSlot;
    gJumpDownHistory[downHistorySlot][mJumpKeyHistoryIndex] = IsJumpKeyDown();
    mJumpKeyHistoryIndex = mJumpKeyHistoryIndex + 1;
    if (mJumpKeyHistoryIndex >= 4) {
        mJumpKeyHistoryIndex = 0;
    }
    mMotionFlags &= ~(PLAYER_FLAG_DAMAGE_REACTION_STARTED | PLAYER_FLAG_CAUGHT_ON_TOP | PLAYER_FLAG_ADDED_X_POSITIVE |
                      PLAYER_FLAG_ADDED_X_NEGATIVE);
    mActionFlags &= ~(PLAYER_FLAG_INPUT_CLEARED | PLAYER_FLAG_STOP_REQUESTED | PLAYER_FLAG_DRIVEN_POS_X_AND_ANGLE |
                      PLAYER_FLAG_CLAIMED_FOR_APPROACH | 0x18000);
    mStatusFlags &= ~(PLAYER_FLAG_REQUEST_NET_WAIT | PLAYER_FLAG_CARRIED_BY_JUGEM);
    mExtraFlags &= ~PLAYER_FLAG_TINY_ON_SINKING_SURFACE;
    mMoverPushedSideBits = 0;
    mPathProgressTracker.RefreshSlotProgress();
    coop_after_player(this);  // PORT: coop
    deluxe_step(mOwnerSlot);  // PORT: Deluxe mode
    return TRUE;
}

BOOL SlotPlayer::RefreshCarryAnimationBlend() {
    if (coop_arms_up(this)) {  // PORT: coop, he holds another player
        StartSecondAnimation(2);
        mCharacterModel.EnableOverlayForBones(9, 15);
        mCharacterModel.UpdateOverlayFrame();
        return TRUE;
    }
    if ((mActionFlags & PLAYER_FLAG_CARRYING) != 0 &&
        (mAnimationIndex == PLAYER_ANIMATION_WALK || mAnimationIndex == PLAYER_ANIMATION_RUN ||
         mAnimationIndex == PLAYER_ANIMATION_B_DASH || mAnimationIndex == PLAYER_ANIMATION_B_DASH_TWO ||
         mAnimationIndex == PLAYER_ANIMATION_SQUAT_START || mAnimationIndex == PLAYER_ANIMATION_JUMP ||
         mAnimationIndex == PLAYER_ANIMATION_JUMP_TWO || mAnimationIndex == PLAYER_ANIMATION_JUMPED ||
         mAnimationIndex == PLAYER_ANIMATION_STOOP ||
         (mAnimationIndex == PLAYER_ANIMATION_CARRY_WAIT && (mMotionFlags & 0x100) != 0))) {
        mCharacterModel.EnableOverlayFromIndex(8);
        mCharacterModel.UpdateOverlayFrame();
    } else {
        mCharacterModel.DisableOverlay();
    }
    return TRUE;
}

void SlotPlayer::ClearAngleRecords() {
    mUnk_914.mAngleX = 0;
    mUnk_914.mAngleY = 0;
    mUnk_914.mAngleZ = 0;
    mUnk_920.mAngleX = 0;
    mUnk_920.mAngleY = 0;
    mUnk_920.mAngleZ = 0;
}

void SlotPlayer::StartSoundByPower() {
    StartSoundStacked(gSoundIdByPower[mPower], &mPos);
}

static inline BOOL IsKindDeathForViewFlag(SlotPlayer *slotPlayer) {
    return slotPlayer->mKind == SLOT_PLAYER_KIND_DEATH;
}

void SlotPlayer::DrawModelWithViewFlag() {
    BOOL wrapDrawFlag;
    BOOL drawFlag;
    MtxFx43 *matrix = &gScratchMatrix;
    if (gWrapLevel == 1) {
        wrapDrawFlag = mIsVisible == 0;
        DrawModel(wrapDrawFlag);
        if (gDrawPosition.x < 0x30000) {
            gDrawPosition.x += 0x100000;
            matrix->mRows[3].x = gDrawPosition.x;
            DrawModel(wrapDrawFlag);
            return;
        }
        if (gDrawPosition.x <= 0xd0000) {
            return;
        }
        gDrawPosition.x -= 0x100000;
        matrix->mRows[3].x = gDrawPosition.x;
        DrawModel(wrapDrawFlag);
        return;
    }
    if (mIsVisible == 0) {
        drawFlag = TRUE;
    } else if (IsKindDeathForViewFlag(this)) {
        drawFlag = FALSE;
    } else {
        drawFlag = IsBoundsOutsideView(&gDrawPosition, &mViewBounds, mOwnerSlot);
    }
    DrawModel(drawFlag);
}

void SlotPlayer::DrawModel(BOOL drawFlag) {
    mCharacterModel.Draw(&gScratchMatrix, &gDrawModelScale, mPaletteRow, drawFlag,
                         deluxe_tint(mOwnerSlot, mPower, 0, (u16) ((mDiffuseColor.mChannels[0] >> 8) | ((mDiffuseColor.mChannels[1] >> 8) << 5) |
                                ((mDiffuseColor.mChannels[2] >> 8) << 10))),
                         deluxe_tint(mOwnerSlot, mPower, 1, (u16) ((mAmbientColor.mChannels[0] >> 8) | ((mAmbientColor.mChannels[1] >> 8) << 5) |
                                ((mAmbientColor.mChannels[2] >> 8) << 10))),
                         mStatusFlags & PLAYER_FLAG_INVINCIBLE_DRAW);
}

static inline BOOL IsKindThree(SlotPlayer *slotPlayer) {
    return slotPlayer->mKind == 3;
}

static inline BOOL IsCurrentFuncSameForDraw(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return slotPlayer->mCurrentFunc == compareFunc;
}

static inline s32 ComputeFixed12ProductForDraw(s32 firstFactor, s32 secondFactor) {
    return MUL_FIXED12_ROUNDED(firstFactor, secondFactor);
}

BOOL SlotPlayer::DrawObject() {
    MtxFx43 rotationMatrix;
    s32 rotationOffsetY;
    if (IsKindThree(this)) {
        PlaceAtSlotObject();
    }
    gDrawPosition.x = mPos.x;
    gDrawPosition.y = mPos.y;
    gDrawPosition.z = mPos.z;
    gDrawModelScale.SetComponents(
        ComputeFixed12ProductForDraw(ComputeFixed12ProductForDraw(mScale.x, mDrawScaleFactor), mDrawScaleXZFactor),
        ComputeFixed12ProductForDraw(
            ComputeFixed12ProductForDraw(ComputeFixed12ProductForDraw(mScale.y, mDrawScaleFactor), mDrawScaleYFactor),
            mScaleYFactor),
        ComputeFixed12ProductForDraw(ComputeFixed12ProductForDraw(mScale.z, mDrawScaleFactor), mDrawScaleXZFactor));
    Rotation drawRotation(mRotation);
    CallWrapPositionFunc(&gDrawPosition, &drawRotation, 1);
    switch (mAnimationIndex) {
        case PLAYER_ANIMATION_LOW_WALK:
            gDrawPosition.y += 0x4000;
            break;
        case PLAYER_ANIMATION_DOOR_WALK:
            break;
        default:
            gDrawPosition.y -= 0x1000;
            break;
    }
    gDrawPosition.y = gDrawPosition.y + mModelVerticalOffset;
    s32 rotationOffsetZ = 0;
    if (IsCurrentFuncSameForDraw(this, HandlerForGroup7(HANDLER_ADVANCE_GROUND_MOVE14))) {
        rotationOffsetY = 0;
    } else {
        switch (mAnimationIndex) {
            case PLAYER_ANIMATION_TREE_START:
            case PLAYER_ANIMATION_TREE_WAIT:
            case PLAYER_ANIMATION_TREE_CLIMB:
            case PLAYER_ANIMATION_ROPE_SWING:
                rotationOffsetY = 0;
                break;
            case PLAYER_ANIMATION_SHOOT:
                rotationOffsetY = MUL_FIXED12_ROUNDED(mPowerScale, 0x2000);
                break;
            case 0x70:
            case PLAYER_ANIMATION_NET_WAIT:
            case PLAYER_ANIMATION_NET_ATTACK:
            case 0x75:
                switch (mPower) {
                    case 0:
                        rotationOffsetZ = -0x2000;
                        break;
                    case SLOT_PLAYER_STATE_POWER_GIANT:
                        break;
                    case SLOT_PLAYER_STATE_POWER_TINY:
                    default:
                        rotationOffsetZ = -0x1000;
                        break;
                }
                break;
            default:
                rotationOffsetY = MUL_FIXED12_ROUNDED(mPowerScale, 0x8000);
                break;
        }
    }
    WriteRotationMatrixZ(&gScratchMatrix, mSlopeTiltAngle);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatTranslationMatrix(&gScratchMatrix, 0, rotationOffsetY, rotationOffsetZ);
    ConcatRotationMatrixX(&gScratchMatrix, -drawRotation.mAngleX);
    ConcatTranslationMatrix(&gScratchMatrix, 0, -rotationOffsetY, 0);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    rotationMatrix = gScratchMatrix;
    ConcatScaleMatrix(&gScratchMatrix, gDrawModelScale.x, gDrawModelScale.y, gDrawModelScale.z);
    mAttachMatrix = gScratchMatrix;
    WriteTranslationMatrix(&gScratchMatrix, gDrawPosition.x, gDrawPosition.y, gDrawPosition.z);
    MTX_Concat43(&rotationMatrix, &gScratchMatrix, &gScratchMatrix);
    if ((mActionFlags & PLAYER_FLAG_DRAW_PART_LOW) != 0) {
        mCharacterModel.mDrawFlags |= CHARACTER_MODEL_DRAW_FLAG_PART_LOW;
    } else {
        mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_PART_LOW;
    }
    if (mShellModelShown != 0) {
        mCharacterModel.mDrawFlags |= CHARACTER_MODEL_DRAW_FLAG_SHELL;
    } else {
        mCharacterModel.mDrawFlags &= ~CHARACTER_MODEL_DRAW_FLAG_SHELL;
    }
    DrawModelWithViewFlag();
    if ((mStatusFlags & PLAYER_FLAG_DRAW_FIRST_TOBIRA) != 0 && mFirstTobira != NULL) {
        mFirstTobira->DrawModel();
    }
    if ((mStatusFlags & PLAYER_FLAG_DRAW_SECOND_TOBIRA) != 0 && mSecondTobira != NULL) {
        mSecondTobira->DrawModel();
    }
    return TRUE;
}

void SlotPlayer::NotifyEndRequested() {}

BOOL SlotPlayer::Release() {
    return TRUE;
}

Vector ComputeHalfHeightOffset(s32 power) {
    return Vector(0, gPowerTable[power].mRecord->mHeight >> 1, 0);
}

JumpStartParams::JumpStartParams() {
    mJumpSpeed = 0;
    mWithSound = 1;
    mRefreshChain = 1;
    mForceSpeed = 0;
    mJumpKind = SLOT_PLAYER_JUMP_KIND_DEFAULT;
}

JumpStartParams::JumpStartParams(s32 jumpSpeed, u8 withSound, u8 refreshChain, u8 forceSpeed, s8 jumpKind) {
    mJumpSpeed = jumpSpeed;
    mWithSound = withSound;
    mRefreshChain = refreshChain;
    mForceSpeed = forceSpeed;
    mJumpKind = jumpKind;
}

JumpStartParams::~JumpStartParams() {}

SpinJumpStartParams::SpinJumpStartParams() {
    mJumpSpeed = 0;
    mSpinAnglePerCall = 0;
    mWithSound = 1;
}

SpinJumpStartParams::SpinJumpStartParams(s32 jumpSpeed, s16 spinAnglePerCall, u8 withSound) {
    mJumpSpeed = jumpSpeed;
    mSpinAnglePerCall = spinAnglePerCall;
    mWithSound = withSound;
}

SpinJumpStartParams::~SpinJumpStartParams() {}
