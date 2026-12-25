// Replaces multi_missile_scene_data_pc.S: the same objects in the same order. Build with -fno-access-control.
#ifdef __wasm__
#include "ov129/multi_missile_scene.h"

__typeof__(gScreenOffset) gScreenOffset = 0x28;
__typeof__(gAdvanceRouletteFunc) gAdvanceRouletteFunc = &MultiMissileScene::AdvanceRouletteThenEnterCountdown;
__typeof__(gAdvanceTouchNearInMissileFunc) gAdvanceTouchNearInMissileFunc = &Supply::AdvanceTouchNearThenEnterBurst;
__typeof__(gSupplyNopHandlerFunc) gSupplyNopHandlerFunc = &Supply::NopHandler;
__typeof__(gAdvanceSlideAndTickFunc) gAdvanceSlideAndTickFunc = &TeamRoulette::AdvanceSlideAndTick;
__typeof__(gSupplyNopAfterBurstFunc) gSupplyNopAfterBurstFunc = &Supply::NopHandlerAfterBurst;
__typeof__(gSupplyNopAfterBurstCheckFunc) gSupplyNopAfterBurstCheckFunc = &Supply::NopHandlerAfterBurst;
__typeof__(gAdvanceTouchNearInPushFunc) gAdvanceTouchNearInPushFunc = &Supply::AdvanceTouchNearThenEnterBurst;
__typeof__(gNopHandlerAfterResultFunc) gNopHandlerAfterResultFunc = &MultiMissileScene::NopHandler;
__typeof__(gAdvanceRotationToFrontFunc) gAdvanceRotationToFrontFunc = &Thrower::AdvanceRotationToFront;
__typeof__(gAdvanceSecondsThenEnterEndFunc) gAdvanceSecondsThenEnterEndFunc = &MultiMissileScene::AdvanceSecondsThenEnterEnd;
__typeof__(gAdvanceEndTimerThenEnterResultFunc) gAdvanceEndTimerThenEnterResultFunc = &MultiMissileScene::AdvanceEndTimerThenEnterResult;
__typeof__(gAdvanceHoldThenStartPlayersFunc) gAdvanceHoldThenStartPlayersFunc = &TeamRoulette::AdvanceHoldThenStartPlayers;
__typeof__(gAdvanceRunToTargetInClampFunc) gAdvanceRunToTargetInClampFunc = &Thrower::AdvanceRunToTargetThenEnterStand;
__typeof__(gNopHandlerInClampFunc) gNopHandlerInClampFunc = &Thrower::NopHandler;
__typeof__(gAdvanceScaleUpInDrawFunc) gAdvanceScaleUpInDrawFunc = &Supply::AdvanceScaleUpThenEnterScaleDown;
__typeof__(gAdvanceRotationToFrontInLoserFunc) gAdvanceRotationToFrontInLoserFunc = &Thrower::AdvanceRotationToFrontInLoser;
__typeof__(gAdvanceScaleUpFunc) gAdvanceScaleUpFunc = &Supply::AdvanceScaleUpThenEnterScaleDown;
__typeof__(gNopHandlerInContactFunc) gNopHandlerInContactFunc = &Thrower::NopHandler;
__typeof__(gAdvanceTickThenEnterHoldStateFunc) gAdvanceTickThenEnterHoldStateFunc = &TeamRoulette::AdvanceTickThenEnterHoldState;
__typeof__(gAdvanceThrowFunc) gAdvanceThrowFunc = &Thrower::AdvanceThrowThenEnterReadyOrRun;
__typeof__(gAdvanceTouchNearThenEnterBurstFunc) gAdvanceTouchNearThenEnterBurstFunc = &Supply::AdvanceTouchNearThenEnterBurst;
__typeof__(gAdvanceStruckFunc) gAdvanceStruckFunc = &Thrower::AdvanceStruckThenEnterReadyOrRun;
__typeof__(gAdvanceRunTowardTouchFunc) gAdvanceRunTowardTouchFunc = &Thrower::AdvanceRunTowardTouchThenEnterReady;
__typeof__(gAdvanceTouchFunc) gAdvanceTouchFunc = &Thrower::AdvanceTouchThenEnterRunOrThrow;
__typeof__(gAdvanceRunToTargetFunc) gAdvanceRunToTargetFunc = &Thrower::AdvanceRunToTargetThenEnterStand;
__typeof__(gNopHandlerInStandFunc) gNopHandlerInStandFunc = &Thrower::NopHandler;
__typeof__(gAdvanceCountdownThenEnterMainFunc) gAdvanceCountdownThenEnterMainFunc = &MultiMissileScene::AdvanceCountdownThenEnterMain;
__typeof__(gAdvanceSlideAndTickInDrawFunc) gAdvanceSlideAndTickInDrawFunc = &TeamRoulette::AdvanceSlideAndTick;
__typeof__(gAdvanceScaleDownThenEnterReadyFunc) gAdvanceScaleDownThenEnterReadyFunc = &Supply::AdvanceScaleDownThenEnterReady;
#endif
