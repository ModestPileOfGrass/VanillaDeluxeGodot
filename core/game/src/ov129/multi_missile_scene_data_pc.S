// PORT: multi_missile_scene_data.s for x86. Same objects in the same order; C names get a leading underscore.
    .section .data,"dw"
    .p2align 2
    .globl _gScreenOffset
_gScreenOffset:
    // 4-byte number, value 0x28
    .long 0x28
    .globl _gAdvanceRouletteFunc
_gAdvanceRouletteFunc:
    // pointer to member function AdvanceRouletteThenEnterCountdown of MultiMissileScene
    .long __ZN17MultiMissileScene33AdvanceRouletteThenEnterCountdownEv
    .long 0x0
    .globl _gAdvanceTouchNearInMissileFunc
_gAdvanceTouchNearInMissileFunc:
    // pointer to member function AdvanceTouchNearThenEnterBurst of Supply
    .long __ZN6Supply30AdvanceTouchNearThenEnterBurstEv
    .long 0x0
    .globl _gSupplyNopHandlerFunc
_gSupplyNopHandlerFunc:
    // pointer to member function NopHandler of Supply
    .long __ZN6Supply10NopHandlerEv
    .long 0x0
    .globl _gAdvanceSlideAndTickFunc
_gAdvanceSlideAndTickFunc:
    // pointer to member function AdvanceSlideAndTick of TeamRoulette
    .long __ZN12TeamRoulette19AdvanceSlideAndTickEv
    .long 0x0
    .globl _gSupplyNopAfterBurstFunc
_gSupplyNopAfterBurstFunc:
    // pointer to member function NopHandlerAfterBurst of Supply
    .long __ZN6Supply20NopHandlerAfterBurstEv
    .long 0x0
    .globl _gSupplyNopAfterBurstCheckFunc
_gSupplyNopAfterBurstCheckFunc:
    // pointer to member function NopHandlerAfterBurst of Supply
    .long __ZN6Supply20NopHandlerAfterBurstEv
    .long 0x0
    .globl _gAdvanceTouchNearInPushFunc
_gAdvanceTouchNearInPushFunc:
    // pointer to member function AdvanceTouchNearThenEnterBurst of Supply
    .long __ZN6Supply30AdvanceTouchNearThenEnterBurstEv
    .long 0x0
    .globl _gNopHandlerAfterResultFunc
_gNopHandlerAfterResultFunc:
    // pointer to member function NopHandler of MultiMissileScene
    .long __ZN17MultiMissileScene10NopHandlerEv
    .long 0x0
    .globl _gAdvanceRotationToFrontFunc
_gAdvanceRotationToFrontFunc:
    // pointer to member function AdvanceRotationToFront of Thrower
    .long __ZN7Thrower22AdvanceRotationToFrontEv
    .long 0x0
    .globl _gAdvanceSecondsThenEnterEndFunc
_gAdvanceSecondsThenEnterEndFunc:
    // pointer to member function AdvanceSecondsThenEnterEnd of MultiMissileScene
    .long __ZN17MultiMissileScene26AdvanceSecondsThenEnterEndEv
    .long 0x0
    .globl _gAdvanceEndTimerThenEnterResultFunc
_gAdvanceEndTimerThenEnterResultFunc:
    // pointer to member function AdvanceEndTimerThenEnterResult of MultiMissileScene
    .long __ZN17MultiMissileScene30AdvanceEndTimerThenEnterResultEv
    .long 0x0
    .globl _gAdvanceHoldThenStartPlayersFunc
_gAdvanceHoldThenStartPlayersFunc:
    // pointer to member function AdvanceHoldThenStartPlayers of TeamRoulette
    .long __ZN12TeamRoulette27AdvanceHoldThenStartPlayersEv
    .long 0x0
    .globl _gAdvanceRunToTargetInClampFunc
_gAdvanceRunToTargetInClampFunc:
    // pointer to member function AdvanceRunToTargetThenEnterStand of Thrower
    .long __ZN7Thrower32AdvanceRunToTargetThenEnterStandEv
    .long 0x0
    .globl _gNopHandlerInClampFunc
_gNopHandlerInClampFunc:
    // pointer to member function NopHandler of Thrower
    .long __ZN7Thrower10NopHandlerEv
    .long 0x0
    .globl _gAdvanceScaleUpInDrawFunc
_gAdvanceScaleUpInDrawFunc:
    // pointer to member function AdvanceScaleUpThenEnterScaleDown of Supply
    .long __ZN6Supply32AdvanceScaleUpThenEnterScaleDownEv
    .long 0x0
    .globl _gAdvanceRotationToFrontInLoserFunc
_gAdvanceRotationToFrontInLoserFunc:
    // pointer to member function AdvanceRotationToFrontInLoser of Thrower
    .long __ZN7Thrower29AdvanceRotationToFrontInLoserEv
    .long 0x0
    .globl _gAdvanceScaleUpFunc
_gAdvanceScaleUpFunc:
    // pointer to member function AdvanceScaleUpThenEnterScaleDown of Supply
    .long __ZN6Supply32AdvanceScaleUpThenEnterScaleDownEv
    .long 0x0
    .globl _gNopHandlerInContactFunc
_gNopHandlerInContactFunc:
    // pointer to member function NopHandler of Thrower
    .long __ZN7Thrower10NopHandlerEv
    .long 0x0
    .globl _gAdvanceTickThenEnterHoldStateFunc
_gAdvanceTickThenEnterHoldStateFunc:
    // pointer to member function AdvanceTickThenEnterHoldState of TeamRoulette
    .long __ZN12TeamRoulette29AdvanceTickThenEnterHoldStateEv
    .long 0x0
    .globl _gAdvanceThrowFunc
_gAdvanceThrowFunc:
    // pointer to member function AdvanceThrowThenEnterReadyOrRun of Thrower
    .long __ZN7Thrower31AdvanceThrowThenEnterReadyOrRunEv
    .long 0x0
    .globl _gAdvanceTouchNearThenEnterBurstFunc
_gAdvanceTouchNearThenEnterBurstFunc:
    // pointer to member function AdvanceTouchNearThenEnterBurst of Supply
    .long __ZN6Supply30AdvanceTouchNearThenEnterBurstEv
    .long 0x0
    .globl _gAdvanceStruckFunc
_gAdvanceStruckFunc:
    // pointer to member function AdvanceStruckThenEnterReadyOrRun of Thrower
    .long __ZN7Thrower32AdvanceStruckThenEnterReadyOrRunEv
    .long 0x0
    .globl _gAdvanceRunTowardTouchFunc
_gAdvanceRunTowardTouchFunc:
    // pointer to member function AdvanceRunTowardTouchThenEnterReady of Thrower
    .long __ZN7Thrower35AdvanceRunTowardTouchThenEnterReadyEv
    .long 0x0
    .globl _gAdvanceTouchFunc
_gAdvanceTouchFunc:
    // pointer to member function AdvanceTouchThenEnterRunOrThrow of Thrower
    .long __ZN7Thrower31AdvanceTouchThenEnterRunOrThrowEv
    .long 0x0
    .globl _gAdvanceRunToTargetFunc
_gAdvanceRunToTargetFunc:
    // pointer to member function AdvanceRunToTargetThenEnterStand of Thrower
    .long __ZN7Thrower32AdvanceRunToTargetThenEnterStandEv
    .long 0x0
    .globl _gNopHandlerInStandFunc
_gNopHandlerInStandFunc:
    // pointer to member function NopHandler of Thrower
    .long __ZN7Thrower10NopHandlerEv
    .long 0x0
    .globl _gAdvanceCountdownThenEnterMainFunc
_gAdvanceCountdownThenEnterMainFunc:
    // pointer to member function AdvanceCountdownThenEnterMain of MultiMissileScene
    .long __ZN17MultiMissileScene29AdvanceCountdownThenEnterMainEv
    .long 0x0
    .globl _gAdvanceSlideAndTickInDrawFunc
_gAdvanceSlideAndTickInDrawFunc:
    // pointer to member function AdvanceSlideAndTick of TeamRoulette
    .long __ZN12TeamRoulette19AdvanceSlideAndTickEv
    .long 0x0
    .globl _gAdvanceScaleDownThenEnterReadyFunc
_gAdvanceScaleDownThenEnterReadyFunc:
    // pointer to member function AdvanceScaleDownThenEnterReady of Supply
    .long __ZN6Supply30AdvanceScaleDownThenEnterReadyEv
    .long 0x0
