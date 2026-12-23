#include "main/display_and_geometry_init.h"
#include "types.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "ov009/common.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "geometry_engine_setup.h"
#include "autoload_3/bg_scroll_affine_state.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/wireless_connection_stages.h"
#include "main/system_init_and_sleep.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/archive_slots.h"
#include "main/rect_records.h"
#include "main/course_entries.h"
#include "main/slot_players.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "main/second_startup_screen.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "matrix_4x3_basic_2.h"
#include "cache_range_operations.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "geometry_render_state_2.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "geometry_flush_and_node_opcodes.h"
#include "ov001/startup_screen.h"
#include "ov002/entry_menu_process.h"
#include "ov000/course_scene.h"
#include "ov052/settings_screen.h"
#include "ov052/opponent_search_screen.h"
#include "ov052/round_result_screen.h"
#include "ov005/save_reset_scene.h"
#include "ov008/fixed_orthographic_camera.h"
#include "ov008/staffroll_scene.h"
#include "ov008/line_glyphs.h"
#include "ov008/staffroll_files_and_textures.h"
#include "ov008/staffroll_queued_uploads.h"
#include "ov054/course_intro_screen.h"
#include "ov004/game_over_scene.h"
#include "ov052/two_player_course_intro_screen.h"
#include "ov006/sound_start_scene.h"
#include "ov007/slot_action_mask_scene.h"
#include "ov010/round_banner.h"
#include "ov010/countdown_timer.h"
#include "ov054/flag_gate.h"
#include "ov010/slot_player.h"
#include "ov010/bare_reactive_object.h"
#include "ov032/v_pakkun.h"
#include "ov042/killer.h"
#include "ov025/pukupuku.h"
#include "ov067/big_pukupuku.h"
#include "ov010/content_object.h"
#include "ov010/timed_bump.h"
#include "ov010/content_block.h"
#include "ov010/bumping_block.h"
#include "ov010/content_object_value_tables.h"
#include "ov020/pickup_coin.h"
#include "ov042/bombhei.h"
#include "ov012/goal_flag.h"
#include "ov012/yajirusi.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov000/common.h"
#include "ov024/dossun.h"
#include "ov066/jugem.h"
#include "ov042/togezo.h"
#include "ov071/balloon_teresa.h"
#include "ov019/chorotank.h"
#include "ov057/wanwan_anchor.h"
#include "ov057/wanwan.h"
#include "ov023/f_snake.h"
#include "ov100/kaiten_waku.h"
#include "ov010/cross_watcher.h"
#include "ov087/water_current.h"
#include "ov068/met.h"
#include "ov024/karon.h"
#include "ov048/surface_rebounder.h"
#include "ov042/killer_creator.h"
#include "ov066/jugem_creator.h"
#include "ov025/pukupuku_creator.h"
#include "ov078/hojiro_creator.h"
#include "ov054/view_top_object_creator.h"
#include "ov080/gasagoso_creator.h"
#include "ov022/goomba_or_bombhei_creator.h"
#include "ov024/firebar_1.h"
#include "ov010/coin.h"
#include "ov054/star_coin.h"
#include "ov056/throwing_bros.h"
#include "ov054/hammer_bros.h"
#include "ov056/sledge_bros.h"
#include "ov054/falling_block.h"
#include "ov054/falling_platform.h"
#include "ov034/common.h"
#include "ov034/net_nokonoko.h"
#include "ov034/battan.h"
#include "ov078/hojiro.h"
#include "ov079/moray.h"
#include "ov047/dossy.h"
#include "ov035/bomb_menbo.h"
#include "ov111/growing_block.h"
#include "ov010/goomba.h"
#include "ov054/flag_toggle_block.h"
#include "ov054/entrance_collider.h"
#include "ov027/basabasa.h"
#include "ov036/donketu.h"
#include "ov054/coin_creator.h"
#include "ov040/koopa_key.h"
#include "ov010/koopa_troopa.h"
#include "ov017/thunder_jugem_lightning.h"
#include "ov023/sanbo.h"
#include "ov081/pakkun_with_bubble.h"
#include "ov081/pakkun.h"
#include "ov121/iron_ball.h"
#include "ov121/iron_ball_starter.h"
#include "ov090/tilting_mushroom.h"
#include "ov070/keronpa_creator.h"
#include "ov070/keronpa.h"
#include "ov070/keronpa_body.h"
#include "ov068/bilikyu.h"
#include "ov033/wiggler.h"
#include "ov046/bakubaku.h"
#include "ov028/koopa_jr.h"
#include "ov040/koopa_jr_demo.h"
#include "ov040/peach_and_sign.h"
#include "ov043/pot_koopa_jr.h"
#include "ov080/gasagoso.h"
#include "ov080/gamaguchi.h"
#include "ov015/boss_packun.h"
#include "ov108/crasher.h"
#include "ov054/w_yougan.h"
#include "ov035/bakudan.h"
#include "ov110/w_awa.h"
#include "ov117/i_dokan_yajirushi.h"
#include "ov077/common.h"
#include "ov077/wakaba.h"
#include "ov071/kabochan.h"
#include "ov016/sand_worm.h"
#include "ov017/thunder_jugem.h"
#include "ov101/i_tekkyu.h"
#include "ov123/child_block_parent.h"
#include "ov018/bosspuku.h"
#include "ov050/surface_jumper.h"
#include "ov025/gesso.h"
#include "ov025/gesso_child.h"
#include "ov068/toge_met_body.h"
#include "ov038/crow.h"
#include "ov026/hanabi.h"
#include "ov058/togepuku.h"
#include "ov071/finger.h"
#include "ov071/finger_target.h"
#include "ov038/crow_creator.h"
#include "ov082/gabon.h"
#include "ov082/i_yukidama.h"
#include "ov058/togepuku_creator.h"
#include "ov054/checkpoint_flag.h"
#include "ov054/value_gauge.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov100/r_lift.h"
#include "ov010/vertical_mover.h"
#include "ov010/horizontal_mover.h"
#include "ov020/damaging_edge_mover.h"
#include "ov048/w_rift.h"
#include "ov048/balance_a.h"
#include "ov089/seesaw.h"
#include "ov106/s_pulley.h"
#include "ov089/falling_quad_platform.h"
#include "ov088/rider_started_quad.h"
#include "ov086/wheel_lift.h"
#include "ov010/rider_platform.h"
#include "ov020/straight_quad_platform_creator.h"
#include "ov020/straight_quad_platform.h"
#include "ov100/rect_lift.h"
#include "ov100/tri_lift.h"
#include "ov100/square_lift.h"
#include "ov012/tile_follower_platform.h"
#include "ov096/kuruma_4.h"
#include "ov097/pendulum_platform.h"
#include "ov121/big_iron_ball.h"
#include "ov088/a_jiku.h"
#include "ov098/m_hole.h"
#include "ov097/height_bump_surface.h"
#include "ov090/rocking_mushroom.h"
#include "ov090/seesaw_mushroom.h"
#include "ov090/ride_height_mushroom.h"
#include "ov049/plain_ride_height_mushroom.h"
#include "ov090/pulsing_mushroom.h"
#include "ov090/spring_mushroom.h"
#include "ov090/traveling_rocking_mushroom.h"
#include "ov107/pendulum_chain.h"
#include "ov096/w_tuta.h"
#include "ov088/shifting_lift.h"
#include "ov118/dipping_surface.h"
#include "ov116/sinking_surface.h"
#include "ov060/cloud_platform.h"
#include "ov010/carrying_segment_chain.h"
#include "ov059/obj_bellows.h"
#include "ov059/bellows_cork_parent.h"
#include "ov059/obj_cork.h"
#include "ov054/flag_tile_rect.h"
#include "ov091/sine_wave_surface.h"
#include "ov096/barrel.h"
#include "ov088/w_negi.h"
#include "ov118/w_turntable.h"
#include "ov010/curve_weight.h"
#include "ov116/mominoki.h"
#include "ov117/w_ben.h"
#include "ov109/path_tile_chain.h"
#include "ov118/savage_lift.h"
#include "ov120/i_test_kui.h"
#include "ov119/path_wiggler.h"
#include "ov086/sand_tornado.h"
#include "ov087/waterland_uzu.h"
#include "ov087/w_maruta.h"
#include "ov088/swing.h"
#include "ov099/flag_ramp.h"
#include "ov088/mirrored_line_pair.h"
#include "ov097/suna_surface.h"
#include "ov098/sagging_rope.h"
#include "ov099/puyo_lift.h"
#include "ov101/burner1x3.h"
#include "ov101/burner_1_x_6.h"
#include "ov012/s_flag.h"
#include "ov054/jump_step.h"
#include "ov014/kuribo.h"
#include "ov010/attribute_edge_row_marker.h"
#include "ov010/attribute_rect_marker.h"
#include "ov010/attribute_edge_marker.h"
#include "ov010/scroll_zone_marker.h"
#include "ov010/path_scroll_marker.h"
#include "ov010/scroll_edge_marker.h"
#include "ov054/block.h"
#include "ov042/killer_cannon.h"
#include "ov098/bulge_curve_block.h"
#include "ov054/rotating_block.h"
#include "ov010/rotating_platform.h"
#include "ov054/roulette_block.h"
#include "ov098/hanging_strip_block.h"
#include "ov069/gorem.h"
#include "ov054/flying_block.h"
#include "ov054/flying_random_block.h"
#include "ov042/obj_rot_cannon.h"
#include "ov118/flag_entrance.h"
#include "ov123/child_block.h"
#include "ov040/position_marker.h"
#include "ov010/growing_part_quad_bar.h"
#include "ov010/rotated_strip.h"
#include "ov089/w_cannon.h"
#include "ov054/surface.h"
#include "ov054/region_part_marker.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov025/obj_wakame.h"
#include "ov054/ef_water.h"
#include "ov000/tile_map_view_display_layers.h"
#include "ov052/player_panel.h"
#include "ov008/staffroll_and_end.h"
#include "ov004/game_over_screen.h"
#include "ov008/world_map.h"
#include "ov001/no_level_fade.h"
#include "ov130/title_screen.h"
#include "ov130/mode_menu_screen.h"
#include "ov130/hub_screen.h"
#include "ov130/entry_screen.h"
#include "ov130/roulette_screen.h"
#include "ov130/lobby_kind_screen.h"
#include "ov130/lobby_screen.h"
#include "ov130/tally_screen.h"
#include "ov130/entry_pick_screen.h"
#include "ov130/picked_entry_screen.h"
#include "ov130/entry_code_menu.h"
#include "ov126/plain_entry_pick_screen.h"
#include "ov129/multi_climb_scene.h"
#include "ov129/multi_piece_zone_scene.h"
#include "ov129/paddle_ball_scene.h"
#include "ov129/multi_dice_scene.h"
#include "ov129/multi_drop_bin_scene.h"
#include "ov129/multi_chain_scene.h"
#include "ov129/multi_find_scene.h"
#include "ov129/multi_catcher_scene.h"
#include "ov129/multi_grid_scene.h"
#include "ov129/multi_ball_scene.h"
#include "ov129/multi_token_scene.h"
#include "ov129/card_hand_scene.h"
#include "ov129/multi_player_card_scene.h"
#include "ov129/multi_ring_piece_scene.h"
#include "ov129/multi_lives_scene.h"
#include "ov129/multi_jump_scene.h"
#include "ov129/multi_pair_scene.h"
#include "ov129/multi_rising_target_scene.h"
#include "ov129/multi_piece_scene.h"
#include "ov129/multi_flyer_shot_scene.h"
#include "ov129/board_scene.h"
#include "ov129/multi_draggable_card_scene.h"
#include "ov129/multi_missile_scene.h"
#include "ov129/multi_dragged_actor_scene.h"
#include "ov129/multi_roamer_trap_scene.h"
#include "ov129/multi_fall_out_scene.h"
#include "ov009/title_menu.h"
#include "ov008/save_slot_scene.h"
#include "ov008/world_select_scene.h"
#include "ov008/world_map_scene.h"
#include "ov009/title_flasher.h"
#include "ov009/title_koopajr.h"
#include "ov009/shell_green_b.h"
#include "ov009/title_character.h"
#include "ov009/peach.h"
#include "ov009/kinoji_entry.h"
#include "ov009/s_logo.h"
#include "ov009/s_hana.h"
#include "ov009/title_bird.h"
#include "ov008/world_select_ring.h"
#include "ov008/world_select_camera.h"
#include "ov008/node_marker.h"
#include "ov008/world_map_camera.h"
#include "ov009/orthographic_camera.h"
#include "ov128/pair_scene.h"
#include "ov128/find_scene.h"
#include "ov128/shot_scene.h"
#include "ov128/shot_scene_catchers.h"
#include "ov128/piece_zone_scene.h"
#include "ov128/lane_bridge_scene.h"
#include "ov128/jump_scene.h"
#include "ov128/ball_scene.h"
#include "ov128/drop_bin_scene.h"
#include "ov128/dice_scene.h"
#include "ov128/grid_scene.h"
#include "ov128/piece_scene.h"
#include "ov128/ribbon_scene.h"
#include "ov128/chain.h"
#include "ov128/roamer_trap_scene.h"
#include "ov128/climb_scene.h"
#include "ov128/rising_target_scene.h"
#include "ov128/dragged_actor_scene.h"
#include "ov013/koopafire.h"
#include "ov013/koopa_new.h"
#include "ov013/tile_clear_switch.h"

s32 gIrqsPerFrame = 1;
void (*gWrapPositionFunc)(void *position, s32 applyLimit) = (void (*)(void *, s32)) NopWrapPositionFunc;
void (*gWrapPositionFuncs[3])(void *position, s32 applyLimit) = {
    (void (*)(void *, s32)) NopWrapPositionFunc, (void (*)(void *, s32)) WrapPositionX,
    (void (*)(void *, s32)) WrapPositionXAddPeriodBelowLimit};
void *gKindRecordTable[385] = {&gStartupScreenRecord,
                               &gValueExchangeScreenRecord,
                               &gEntryMenuProcessRecord,
                               &gCourseSceneRecord,
                               gKindRecord4,
                               &gKindRecord5,
                               &gKindRecord6,
                               &gSaveSlotSceneRecord,
                               &gWorldSelectSceneRecord,
                               &gWorldMapSceneRecord,
                               &gKindRecord10,
                               &gSaveResetSceneRecord,
                               &gStaffrollSceneRecord,
                               &gCourseIntroScreenKind,
                               &gGameOverSceneRecord,
                               &gTwoPlayerCourseIntroScreenKind,
                               &gSoundStartSceneRecord,
                               &gSlotActionMaskSceneRecord,
                               &gRoundBannerRecord,
                               &gCountdownTimerRecord,
                               &gFlagGateRecord,
                               &gSlotPlayerRecord,
                               &gKindRecord22,
                               &gKindRecord23,
                               &gKindRecord24,
                               &gKindRecord25,
                               &gKindRecord26,
                               &gKillerRecord,
                               &gPukupukuRecord,
                               &gBigPukupukuRecord,
                               &gCoinTrailPukupukuRecord,
                               &gContentObjectRecord,
                               &gContentChildRecord,
                               &gFirstPickupCoinRecord,
                               &gSecondPickupCoinRecord,
                               &gBombheiRecord,
                               &gGoalFlagRecord,
                               &gDossunRecord,
                               &gDossunBigRecord,
                               &gJugemRecord,
                               &gTogezoRecord,
                               &gBalloonTeresaRecord,
                               &gModelBalloonTeresaRecord,
                               &gChorotankRecord,
                               &gWanwanAnchorRecord,
                               &gWanwanRecord,
                               &gFirstFSnakeRecord,
                               &gKaitenWakuRecord,
                               &gKaitenAmiRecord,
                               &gKindRecord49,
                               &gFirstWaterCurrentRecord,
                               &gSecondWaterCurrentRecord,
                               &gThirdWaterCurrentRecord,
                               &gFourthWaterCurrentRecord,
                               &gMetRecord,
                               &gKaronRecord,
                               &gLargeKaronRecord,
                               &gSurfaceRebounderRecord,
                               &gKillerCreatorRecord,
                               &gJugemCreatorRecord,
                               &gPukupukuCreatorRecord,
                               &gHojiroCreatorRecord,
                               &gViewTopObjectCreatorRecord,
                               &gGasagosoCreatorRecord,
                               &gGoombaOrBombheiCreatorRecord,
                               &gFirebar1Record,
                               &gCoinRecord,
                               &gStarCoinRecord,
                               &gThrowingBrosRecord,
                               &gHammerBrosRecord,
                               &gSledgeBrosRecord,
                               &gFallingBlockRecord,
                               &gFallingPlatformRecord,
                               &gBattanRecord,
                               &gHojiroRecord,
                               &gMorayRecord,
                               &gMorayBigRecord,
                               &gYajirusiRecord,
                               &gKoopafireRecord,
                               &gDossyRecord,
                               &gRedCoinRecord,
                               &gBombMenboRecord,
                               &gGrowingBlockRecord,
                               &gGoombaRecord,
                               &gParagoombaRecord,
                               &gSmallGoombaRecord,
                               &gFlagToggleBlockRecord,
                               &gEntranceColliderRecord,
                               &gFireBrosRecord,
                               &gBoomerangBrosRecord,
                               &gBasabasaRecord,
                               &gDonketuRecord,
                               &gCoinCreatorRecord,
                               &gKoopaKeyRecord,
                               &gKoopaTroopaRecord,
                               &gParatroopaRecord,
                               &gNetNokonokoRecord,
                               &gThunderJugemLightningRecord,
                               &gSanboRecord,
                               &gKindRecord99,
                               &gKindRecord100,
                               &gSmallPakkunRecord,
                               &gLargePakkunRecord,
                               &gIronBallRecord,
                               &gIronBallStarterRecord,
                               &gTiltingMushroomRecord,
                               &gSecondFSnakeRecord,
                               &gKeronpaCreatorRecord,
                               &gKeronpaRecord,
                               &gKeronpaBodyRecord,
                               &gBilikyuRecord,
                               &gWigglerRecord,
                               &gBakubakuRecord,
                               &gKoopaJrRecord,
                               &gKindRecord114,
                               &gPeachAndSignRecord,
                               &gKindRecord116,
                               &gGasagosoRecord,
                               &gGamaguchiRecord,
                               &gBossPackunRecord,
                               &gCrasherRecord,
                               &gWYouganRecord,
                               &gBakudanRecord,
                               &gCeilingTogezoRecord,
                               &gWAwaRecord,
                               &gIDokanYajirushiRecord,
                               &gWakabaRecord,
                               &gKabochanRecord,
                               &gSandWormRecord,
                               &gThunderJugemRecord,
                               &gITekkyuRecord,
                               &gFirstKindRecord,
                               &gSecondKindRecord,
                               &gThirdKindRecord,
                               &gKindRecord134,
                               &gBosspukuRecord,
                               &gSurfaceJumperRecord,
                               &gAllFlagsGateRecord,
                               &gAnyFlagGateRecord,
                               &gRandomFlagGateRecord,
                               &gTimedFlagGateRecord,
                               &gPlayerConditionGateRecord,
                               &gFlagSequenceGateRecord,
                               &gKindRecord143,
                               &gKindRecord144,
                               &gGessoRecord,
                               &gGessoChildRecord,
                               &gTogeMetBodyRecord,
                               &gCrowRecord,
                               &gHanabiRecord,
                               &gTogepukuRecord,
                               &gObjE3RingRecord,
                               &gFingerRecord,
                               &gFingerTargetRecord,
                               &gCrowCreatorRecord,
                               &gGabonRecord,
                               &gIYukidamaRecord,
                               &gTogepukuCreatorRecord,
                               &gCheckpointFlagOffsetXRecord,
                               &gCheckpointFlagOffsetYRecord,
                               &gValueGaugeRecord,
                               &gKindRecord161,
                               &gHorizontalQuadMoverKind162Record,
                               &gHorizontalQuadMoverRecord,
                               &gRLiftRecord,
                               &gKindRecord165,
                               &gHorizontalMoverKind166Record,
                               &gHorizontalMoverRecord,
                               &gDamagingEdgeMoverRecord,
                               &gWRiftRecord,
                               &gBalanceARecord,
                               &gSeesawRecord,
                               &gSPulleyRecord,
                               &gFallingQuadPlatformRecord,
                               &gRiderStartedQuadRecord,
                               &gWheelLiftRecord,
                               &gWavePlatformRecord,
                               &gStraightQuadPlatformCreatorRecord,
                               &gStraightQuadPlatformRecord,
                               &gRectLiftRecord,
                               &gTriLiftRecord,
                               &gSquareLiftRecord,
                               &gTileFollowerPlatformRecord,
                               &gKuruma4Record,
                               &gPendulumPlatformRecord,
                               &gBigIronBallRecord,
                               &gAJikuRecord,
                               &gMHoleRecord,
                               &gHeightBumpSurfaceRecord,
                               &gRockingMushroomRecord,
                               &gSeesawMushroomRecord,
                               &gRideHeightMushroomRecord,
                               &gPlainRideHeightMushroomRecord,
                               &gPulsingMushroomRecord,
                               &gSpringMushroomRecord,
                               &gTravelingRockingMushroomRecord,
                               &gPendulumChainRecord,
                               &gWTutaRecord,
                               &gShiftingLiftRecord,
                               &gDippingSurfaceRecord,
                               &gSinkingSurfaceRecord,
                               &gCloudPlatformRecord,
                               &gCarryingSegmentChainRecord,
                               &gObjBellowsRecord,
                               &gBellowsCorkParentRecord,
                               &gObjCorkRecord,
                               &gFlagTileRectRecord,
                               &gSineWaveSurfaceRecord,
                               &gBarrelRecord,
                               &gWNegiRecord,
                               &gWTurntableRecord,
                               &gKindRecord211,
                               &gMominokiRecord,
                               &gWBenRecord,
                               &gPathTileChainRecord,
                               &gSavageLiftRecord,
                               &gKindRecord216,
                               &gKindRecord217,
                               &gKindRecord218,
                               &gKindRecord219,
                               &gKindRecord220,
                               &gKindRecord221,
                               &gKindRecord222,
                               &gKindRecord223,
                               &gPathWigglerRecord,
                               &gSandTornadoRecord,
                               &gWaterlandUzuRecord,
                               &gWMarutaRecord,
                               &gSwingRecord,
                               &gFlagRampRecord,
                               &gMirroredLinePairRecord,
                               &gSunaSurfaceRecord,
                               &gSaggingRopeRecord,
                               &gPuyoLiftRecord,
                               &gBurner1x3Record,
                               &gBurner1x6Record,
                               &gSFlagRecord,
                               &gJumpStepRecord,
                               &gMagKillerRecord,
                               &gKuriboRecord,
                               &gContentBlockRecord,
                               &gTimedBumpRecord,
                               &gBlockRecord,
                               &gTileBlockRecord,
                               &gBlueSwitchRecord,
                               &gBlueTileSwitchRecord,
                               &gRedSwitchRecord,
                               &gRedTileSwitchRecord,
                               &gKillerCannonRecord,
                               &gMagnumBatteryRecord,
                               &gCurveRecord,
                               &gRotatingBlockRecord,
                               &gRotatingBlockSequence0Record,
                               &gRotatingBlockKind253Record,
                               &gRotatingPlatformRecord,
                               &gRotatingPlatformKind255Record,
                               &gRotatingPlatformKind256Record,
                               &gRouletteBlockRecord,
                               &gStripRecord,
                               &gGoremRecord,
                               &gFlyingBlockRecord,
                               &gFlyingRandomBlockRecord,
                               &gObjRotCannonRecord,
                               &gFlagEntranceRecord,
                               &gChildBlockRecord,
                               &gTileClearSwitchRecord,
                               &gPositionMarkerRecord,
                               &gKindRecord267,
                               &gHiddenBlockRecord,
                               &gWCannonRecord,
                               &gAttributeRectMarkerRecord,
                               &gKindRecord271,
                               &gAttributeEdgeMarkerLeftRecord,
                               &gAttributeEdgeMarkerRightRecord,
                               &gAttributeEdgeRowMarkerLeftRecord,
                               &gAttributeEdgeRowMarkerRightRecord,
                               &gPathScrollMarkerRecord,
                               &gScrollEdgeMarkerRecord,
                               &gWaterSurfaceRecord,
                               &gLavaSurfaceRecord,
                               &gQuadSurfaceRecord,
                               &gPoisonSurfaceRecord,
                               &gScrollZoneMarkerRecord,
                               &gKindRecord283,
                               &gAttributeEdgeRowMarkerRecord,
                               &gRegionPartMarkerRecord,
                               &gRegionPartEntryMarkerRecord,
                               &gHazeQuadGridRecord,
                               &gCloudQuadGridRecord,
                               &gSeaFirstQuadGridRecord,
                               &gSeaSecondQuadGridRecord,
                               &gSnowFirstQuadGridRecord,
                               &gSnowSecondQuadGridRecord,
                               &gSnowThirdQuadGridRecord,
                               &gSparkFirstQuadGridRecord,
                               &gSparkSecondQuadGridRecord,
                               &gSparkThirdQuadGridRecord,
                               &gTreeFirstQuadGridRecord,
                               &gTreeSecondQuadGridRecord,
                               &gTcloudFirstQuadGridRecord,
                               &gTcloudSecondQuadGridRecord,
                               &gObjWakameRecord,
                               &gEfWaterRecord,
                               &gTileMapViewProcessRecord,
                               &gKindRecord304,
                               &gTitleFlasherRecord,
                               &gTitleKoopajrRecord,
                               &gShellGreenBRecord,
                               &gTitleCharacterRecord,
                               &gPeachRecord,
                               &gKinojiRecord,
                               &gSLogoRecord,
                               &gSHanaRecord,
                               &gTtlBirdRecord,
                               &gStaffrollAndEndRecord,
                               &gGameOverScreenRecord,
                               &gCourseCameraRecord,
                               &gWorldSelectRingRecord,
                               &gWorldSelectCameraRecord,
                               &gWorldMapRecord,
                               &gScriptedCursorRecord,
                               &gNodeMarkerProcessRecord,
                               &gWorldMapCameraRecord,
                               &gOrthographicCameraRecord,
                               &gFixedOrthographicCameraRecord,
                               &gSceneDriverRecord,
                               &gSecondStartupScreenRecord,
                               &gNameplateScreenRecord,
                               &gTitleScreenRecord,
                               &gKindRecord329,
                               &gHubScreenRecord,
                               &gEntryScreenRecord,
                               &gKindRecord332,
                               &gLobbyKindScreenRecord,
                               &gKindRecord334,
                               &gTallyScreenKind,
                               &gEntryPickScreenRecord,
                               &gPickedEntryScreenRecord,
                               &gKindRecord338,
                               &gPlainEntryPickScreenRecord,
                               &gPairSceneRecord,
                               &gFindSceneRecord,
                               &gShotSceneRecord,
                               &gCatcherSceneRecord,
                               &gPieceZoneSceneRecord,
                               &gLaneBridgeSceneRecord,
                               &gKindRecord346,
                               &gBallSceneRecord,
                               &gDropBinSceneRecord,
                               &gDiceSceneRecord,
                               &gGridSceneRecord,
                               &gPieceSceneRecord,
                               &gRibbonSceneRecord,
                               &gChainSceneRecord,
                               &gRoamerTrapSceneRecord,
                               &gClimbSceneRecord,
                               &gRisingTargetSceneRecord,
                               &gKindRecord357,
                               &gMultiChainSceneRecord,
                               &gMultiLivesSceneRecord,
                               &gMultiJumpSceneRecord,
                               &gMultiBallSceneRecord,
                               &gKindRecord362,
                               &gKindRecord363,
                               &gMultiRingPieceSceneRecord,
                               &gMultiDropBinSceneRecord,
                               &gMultiPairSceneRecord,
                               &gMultiPieceZoneSceneRecord,
                               &gPaddleBallSceneRecord,
                               &gMultiFlyerShotSceneRecord,
                               &gMultiCatcherSceneRecord,
                               &gMultiRoamerTrapSceneRecord,
                               &gMultiDiceSceneRecord,
                               &gMultiDraggableCardSceneRecord,
                               &gCardHandSceneRecord,
                               &gMultiGridSceneRecord,
                               &gMultiFallOutSceneRecord,
                               &gMultiRisingTargetSceneRecord,
                               &gMultiDraggedActorSceneRecord,
                               &gMultiPlayerCardSceneRecord,
                               &gBoardSceneRecord,
                               &gKindRecord381,
                               &gMultiMissileSceneRecord,
                               &gKindRecord383,
                               &gMultiFindSceneRecord};

const u16 gDefaultToonTable[32] = {0x315f, 0x315f, 0x29df, 0x16ff, 0x7ff,  0x7ff,  0x7ff,  0x7ff,
                                   0x33ff, 0x7fff, 0x7fff, 0x7fff, 0x6ff8, 0x4fea, 0x4fea, 0x4fea,
                                   0x4fea, 0x4fea, 0x4fea, 0x672b, 0x7e6d, 0x7e6d, 0x7e6d, 0x7e6d,
                                   0x7db6, 0x7d9c, 0x7d9c, 0x7d9c, 0x381f, 0x381f, 0x381f, 0x381f};

void FlushCacheRangeOrAll(const void *startAddress, u32 byteSize) {
    if (byteSize < 0x2000) {
        DC_FlushRange(startAddress, byteSize);
    } else {
        DC_FlushAll();
    }
}

void StoreCacheRangeOrAll(const void *startAddress, u32 byteSize) {
    if (byteSize < 0x2000) {
        DC_StoreRange(startAddress, byteSize);
    } else {
        DC_StoreAll();
    }
}

void ResetBgScroll(void) {
    s32 i;

    gBgScrollModeBits = 0;
    for (i = 0; i < 3; i++) {
        gBgScrollExtraX[i] = 0;
        gBgScrollExtraY[i] = 0;
    }
}

void NopAfterGeometryReset(void) {}

void WriteBgScrollRegisters(void) {
    if ((gBgScrollModeBits & 3) == 1) {
        reg_G2_BG0OFS = (0x1ff & ((gBgScrollBaseX[0] + gBgScrollExtraX[0]) >> 12)) |
                        (0x01ff0000 & (((gBgScrollBaseY[0] + gBgScrollExtraY[0]) >> 12) << 16));
    }
    if ((gBgScrollModeBits & 12) == 4) {
        reg_G2_BG1OFS = (0x1ff & ((gBgScrollBaseX[1] + gBgScrollExtraX[1]) >> 12)) |
                        (0x01ff0000 & (((gBgScrollBaseY[1] + gBgScrollExtraY[1]) >> 12) << 16));
    }
    if ((gBgScrollModeBits & 48) == 16) {
        reg_G2_BG2OFS = (0x1ff & ((gBgScrollBaseX[2] + gBgScrollExtraX[2]) >> 12)) |
                        (0x01ff0000 & (((gBgScrollBaseY[2] + gBgScrollExtraY[2]) >> 12) << 16));
    } else if ((gBgScrollModeBits & 48) == 32) {
        G2x_SetBGyAffine_(&reg_G2_BG2PA, gBgAffineMatrices[2], gBgAffineCenterX[2], gBgAffineCenterY[2],
                          (gBgScrollBaseX[2] + gBgScrollExtraX[2]) >> 12,
                          (gBgScrollBaseY[2] + gBgScrollExtraY[2]) >> 12);
    }
    if ((gBgScrollModeBits & 192) == 64) {
        reg_G2_BG3OFS = (0x1ff & ((gBgScrollBaseX[3] + gBgScrollExtraX[3]) >> 12)) |
                        (0x01ff0000 & (((gBgScrollBaseY[3] + gBgScrollExtraY[3]) >> 12) << 16));
    } else if ((gBgScrollModeBits & 192) == 128) {
        G2x_SetBGyAffine_(&reg_G2_BG3PA, gBgAffineMatrices[3], gBgAffineCenterX[3], gBgAffineCenterY[3],
                          (gBgScrollBaseX[3] + gBgScrollExtraX[3]) >> 12,
                          (gBgScrollBaseY[3] + gBgScrollExtraY[3]) >> 12);
    }
}

void InitOrthoView(void) {
    InitG3d();
    NNS_G3dGeFlushBuffer();
    G3X_InitTable();
    G3X_InitMtxStack();
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 8;
    G3X_SetClearColor(0, 0, 0x7fff, 63, 0);
    reg_G3_VIEWPORT = 0xbfff0000;
    G3i_OrthoW_(0x60000, -0x60000, -0x80000, 0x80000, 0x1000, 0x3e8000, 0x1000, 1, NULL);
    reg_G3_MTX_STORE = 0;
    reg_G3_SWAP_BUFFERS = (gSwapBuffersBit1 << 1) | gSwapBuffersBit0;
}

void ResetGeometryEngineIfPowered(void) {
    u32 powerBits;

    powerBits = reg_GX_POWCNT & 0x20e;
    if ((powerBits & 12) == 12) {
        G3X_Reset();
    }
}

void WriteMatrixAndInverse(const MtxFx43 *matrix) {
    gViewMatrix = *matrix;
    MTX_Inverse43(&gViewMatrix, &gViewMatrixInverse);
}

void ResetToonTable(void) {
    s32 i;

    gToonTableRotationCounter = 0;
    for (i = 0; i < 32; i++) {
        gToonTable[i] = gDefaultToonTable[i];
    }
    reg_G3X_DISP3DCNT = reg_G3X_DISP3DCNT & 0xffffcffd;
    G3X_SetToonTable(gToonTable);
}

void AdvanceToonTable(void) {
    u16 *tablePtr;
    s32 stepCounter;
    s32 i;
    s32 startIndex;

    stepCounter = gToonTableRotationCounter;
    startIndex = stepCounter >> 1;
    gToonTableRotationCounter = stepCounter + 1;
    startIndex &= 31;
    tablePtr = gToonTable;
    for (i = 0; i < 32; i++) {
        *tablePtr++ = gDefaultToonTable[startIndex];
        startIndex = (startIndex + 1) & 31;
    }
    G3X_SetToonTable(gToonTable);
}

void InitDisplay(void) {
    s32 brightness;
    s32 paletteFill;
    u32 displayControl;

    NopInitDisplay();
    reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
    reg_GX_DISPSTAT = 8;
    GX_SetBankForLCDC(0x1ff);
    MIi_CpuClearFast(0, (u32 *) HW_PTR(0x06800000), 0xa4000);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(0xc0, (u32 *) HW_PTR(0x07000000), 0x400);
    if (GetStartupScreenValue() == 0) {
        paletteFill = -1;
        brightness = 16;
    } else {
        paletteFill = 0;
        brightness = -16;
    }
    MIi_CpuClearFast(paletteFill, BG_PLTT_PTR, 0x400);
    MIi_CpuClearFast(paletteFill, SUB_BG_PLTT_PTR, 0x400);
    GX_SetBankForTex(3);
    GX_SetBankForTexPltt(16);
    GX_SetBankForBG(4);
    GX_SetBankForOBJ(0x60);
    GX_SetBankForLCDC(8);
    GX_SetGraphicsMode(1, 0, 1);
    displayControl = reg_GX_DISPCNT;
    displayControl &= ~0x1f00;
    displayControl |= 0x1f00;
    reg_GX_DISPCNT = displayControl;
    G2x_SetBlendBrightness_(&reg_G2S_DB_BLDCNT, 0x3f, brightness);
    reg_GXS_DB_DISPCNT |= 0x10000;
    gFrameHook = NULL;
    gScreenTransition = NULL;
    gActiveWindowSwitch = NULL;
    InitOrthoView();
    ResetBgScroll();
}

BOOL ResetGeometryAndUpdateTransition(void) {
    ResetGeometryEngineIfPowered();
    NopAfterGeometryReset();
    RunFrameHookIfSet();
    UpdateScreenTransition();
    WriteActiveWindowSwitchRegisters();
    NNS_G3dGeFlushBuffer();
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_MTX_MODE = 2;
    return TRUE;
}

void ResetOamBuffersWrapper(void) {
    ResetOamBuffers();
}

void WriteBgScrollThenBuildAndUploadOam(void) {
    WriteBgScrollRegisters();
    BuildAndUploadOam();
    if (gCurrentKind == 3) {
        gTileMapView->ApplyPendingScreenChanges();
    }
}

void RunFrameHookIfSet(void) {
    if (gFrameHook != NULL) {
        gFrameHook();
    }
}

void UpdateScreenTransition(void) {
    if (gScreenTransition != NULL) {
        gScreenTransition->UpdateTransition();
    }
}

void WriteActiveWindowSwitchRegisters(void) {
    if (gActiveWindowSwitch != NULL) {
        gActiveWindowSwitch->WriteWindowRegisters();
    }
}

RandomState::~RandomState() {}

void InitGlobalDefaults(void) {
    SetRandomSeed(&gCountedRandomState, 1);
    gIrqsPerFrame = 1;
    gButtonLayouts[0] = 1;
    gButtonLayouts[1] = 1;
    SetActionMasksByButtonLayout(gButtonLayouts[0], 0);
    SetActionMasksByButtonLayout(gButtonLayouts[1], 1);
    gWrapLevel = 0;
    gWrapLimit = 0;
    gCurrentViewLeft = 0;
    gCurrentSlot = 0;
    gUnreadPressToggle = 0;
    gLinkSessionKind = 0;
    gCurrentFlatItemIndex = 0;
    gCurrentGroup = 0;
    gCurrentSubgroup = 0;
    gFlagTableIndex = 0;
    gUnreadItemIndex = 0;
    gUnreadClearedByGlobalDefaultsFirst = 0;
    gUnreadClearedByGlobalDefaultsSecond = 0;
    gUnreadClearedByGlobalDefaultsThird = 0;
    gObjectRequestBits = 0;
    gUnreadClearedBySlotReset = 0;
    gWrapMask = -1;
    gWrapMaskAtLevel2 = -1;
    gCourseSetupFlags = 16;
    gUnreadClearedWithCourseSetupFlags = 0;
    gTransitionModelSlotBits = 0;
    gKeySetting = 0;
    gEntryMenuCycleValue = -1;
    gUnreadClearedByGlobalDefaultsFourth = 0;
    gCountedRandomAdvanceCount = 0;
    gSwapBuffersBit0 = 0;
    gSwapBuffersBit1 = 0;
    NopBeforeSetWrapPositionFunc();
    gFadeInBlendPlane1 = 1;
    gFadeInBlendPlane2 = 62;
    gFadeInBlendEv1 = 16;
    gFadeInBlendEv2 = 16;
    SetWrapPositionFunc(0);
}

void ResetSlotsAndRememberedState(void) {
    ResetAllSlots();
    ResetRevealPathAndFlagWord();
    ResetRememberedGameState();
    gPendingCourseLowBits = 0;
    gRememberedLowBits = 0;
    gStuckWatchEnabled = 0;
    gStuckWatchMode = 0;
}

void ResetRevealPathAndFlagWord(void) {
    SetRevealPathRowFromFlagWord(0);
    gSceneStateFlags = 0;
}

void ResetFlagsSlotsAndRandom(void) {
    s32 i;
    s32 lifeRemovalCount = 0;
    s32 collectedCoinCount = 0;
    s32 starCoinCount = 0;
    s32 invincibleTimer = 0;
    s32 initialValue = 0;
    s32 initialPosition = 0;
    s32 initialCopiedFlag = 0;

    gIsChildCreatePending = 1;
    gUnreadClearedWithChildPending = 0;
    ClearFlagsAndTimers();
    ClearUnreadByteArray();
    for (i = 0; i < 2; i++) {
        SetLifeRemovalCount(i, lifeRemovalCount);
        SetCollectedCoinCount(i, collectedCoinCount);
        SetStarCoinCount(i, starCoinCount);
        SetInvincibleTimer(i, invincibleTimer);
        SetSlotUnreadValue(i, initialValue);
        gSlotFlags[i] = initialPosition;
        SetSlotPositionAndCopyFlag(i, initialPosition, initialPosition);
        gSlotCopiedFlags[i] = initialCopiedFlag;
    }
    gCurrentFlatItemIndex = -1;
    SetRandomSeed(&gCountedRandomState, 1);
    gCountedRandomAdvanceCount = 0;
    gContentObjectMode5Exists = 0;
}

u32 gSwapBuffersBit0;
u32 gUnusedWord;
u32 gSceneStateFlags;
u8 gRevealSetIndices[4];
s32 gWorldMapCreationValue;
u32 gRandomSeed;
u32 gCourseSetupFlags;
u32 gRememberedProgress;
s32 gCurrentViewLeft;
s32 gWrapLimit;
u32 gUnreadClearedByGlobalDefaultsFourth;
s32 gWrapMaskAtLevel2;
u32 gWrapMask;
s32 gLinkSessionKind;
u32 gSwapBuffersBit1;
s32 gNodeKind;
s32 gWrapLevel;
s32 gCurrentFlatItemIndex;
s32 gEntryMenuCycleValue;
s32 gUnreadSetByTwoPlayerIntro;
u32 gDispcntLayerBits;
RandomState gCountedRandomState;
s32 gUnreadPressToggle;
s32 gCurrentSlot;
s32 gTimeRemainingRoundedUp;
u32 gButtonLayouts[2];
u8 gUnreadBytes[8];
SavedGameState gSavedGameState;

inline RandomState::RandomState() {
    SetRandomSeed(this, 1);
}
