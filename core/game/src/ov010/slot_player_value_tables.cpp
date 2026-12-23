#include "main/slot_players.h"
#include "ov010/slot_player.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "ov010/shoot_flight_launch_args.h"
#include "ov010/slot_player_value_tables.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/screen_transition.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/sound_requests.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact.h"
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
#include "ov011/slot_player_state.h"
#include "main/line_rider.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/growing_part_quad_bar.h"
#include "ov011/character_model.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "ov011/cap_model.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov012/yajirusi.h"
#include "ov054/common.h"
#include "registers.h"
#include "matrix_4x3_basic_2.h"
#include "heap_block_free_and_resize.h"
#include "fixed_vector_math_3.h"

const u8 gKnockBackAnimationIds[4] = {0x13, 0x2d, 0x3b, 0x3c};
const u8 gKnockBackAnimationFrameLimits[4] = {9, 0xa, 0, 0};
const s16 gAngleYByFacing[2] = {0x5000, -0x5000};
const u32 gDeathRiseSoundIds[2] = {0x80, 0x81};
const u32 gSpinJumpSoundIds[2] = {0xc7, 0x180};
const u32 gJumpHangSoundIds[2] = {0x47, 0x143};
const u16 gBodyOnNetSoundFrames[2][2] = {{0xa, 0x1e}, {0xa, 0x1e}};
const u32 gTileSideContactFlagByFacing[2] = {0x10, 8};
const u32 gEShockSoundIds[2] = {0x8f, 0x90};
const u32 gAnimationSoundIds[2] = {0xcd, 0x186};
const u32 gHangUpSoundIds[2] = {0x48, 0x144};
const u32 gWallWalkDownSoundIds[2] = {0x49, 0x145};
const s32 gTargetSpeedByFacingTable[2] = {0x400, -1024};
const u32 gRopeWaitTwoSoundIds[2] = {0x46, 0x142};
const u32 gGiantPowerSoundIdByCharacter[2] = {0xcb, 0x184};
const u32 gMonkeyStartSoundIds[2] = {0x4a, 0x146};
const u32 gDeathAndShootStopSoundIds[2] = {0x45, 0x141};
const u32 gAnimationFileIdByCharacter[2] = {0x6e4, 0x6e1};
const u32 gJumpStage2SoundIds[2] = {0xcc, 0x185};
const u32 gBuriedSoundIds[2] = {0xb8, 0xb9};
const BurstCircle gTimerDigitBurstCircles1 = {0x49000, -221184, 0x1a};
const u32 gWalkAnimationFileEntries[2][2] = {{2, 0x6e4}, {2, 0x6e1}};
const u32 gJumpedAnimationFileEntries[2][2] = {{0x24, 0x6e2}, {0x24, 0x6e2}};
const s32 gKnockBackSpeedSigns[4] = {-1, 1, -1, 1};
const u32 gCarryThrowSoundIds[2][2] = {{0xce, 0xcf}, {0x187, 0x188}};
const s32 gNetAttackBounds[4] = {0, 0x8000, 0x4000, 0x4000};
const u32 gJumpStage1SoundIds[2][2] = {{0xce, 0xcf}, {0x187, 0x188}};
const BoundsRect gPowerBoundsRectRow0 = {0, 0x6000, 0x4000, 0x6000};
const BoundsRect gPowerBoundsRectRow4 = {0, 0x3000, 0x2000, 0x3000};
const BoundsRect gPowerBoundsRectRows1256 = {0, 0xa000, 0x6000, 0xa000};
const BoundsRect gPowerBoundsRectRow3 = {0, 0x34800, 0x18000, 0x34800};
const u32 gWaitAnimationFileEntries[2][2] = {{1, 0x6e4}, {1, 0x6e1}};
const u32 gRunAnimationFileEntries[2][2] = {{0, 0x6e4}, {0, 0x6e1}};
const s32 gUphillInputSpeedPerCallTable[5] = {0x180, 0x180, 0x180, 0x1e0, 0x2c0};
const s32 gNotUphillNoInputSpeedPerCallTable[5] = {0x80, 0x80, 0xc0, 0x1e0, 0x2c0};
const s32 gNotUphillInputSpeedPerCallTable[5] = {0x180, 0x180, 0x180, 0x1e0, 0x2c0};
const s32 gUphillNoInputSpeedPerCallTable[5] = {0x80, 0x80, 0xc0, 0x1e0, 0x2c0};
const s32 gStarRollUndersideHalfHeightTable[6] = {0xc000, 0x12000, 0x12000, 0x69000, 0x6000, 0x12000};
const BurstCircle gTimerDigitBurstCircles2[2] = {{0x3d000, -163840, 0x1a}, {0xa8000, -163840, 0x1a}};
const u32 gWallJumpSoundIds[2][3] = {{0xc8, 0xc9, 0xca}, {0x181, 0x182, 0x183}};
const SecondAnimationRow gSecondAnimationTable[2] = {{0x6e2, 0x16, 0x40000000}, {0x6e2, 0x17, 0x40000000}};
const ColliderParams gSlotPlayerColliderParams = {0, 0x8000, 0x3000, 0x8000, 0,
                                                  0, 0x3f7,  0xfffe, 0,      SlotPlayer::ResolveSlotObjectContact};
const ColliderParams gSlotPlayerSecondColliderParams = {0, 0x8000, 0x6000, 0x6000, 1, 3, 0x131, 0, 0, NULL};
