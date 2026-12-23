    .section .data
    .balign 4

// Data of overlay 129 up to the first virtual table: one 4-byte number, then 29
//   constants of 8 bytes each. Each constant is a pointer to a member function: the address of the function, then a
//   zero word.
// Kept as asm: these 30 objects must stand in this address order. The C file that uses them cannot give them this
//   order, so they are defined here and that file declares them extern.

    .extern _ZN12TeamRoulette19AdvanceSlideAndTickEv
    .extern _ZN12TeamRoulette27AdvanceHoldThenStartPlayersEv
    .extern _ZN12TeamRoulette29AdvanceTickThenEnterHoldStateEv
    .extern _ZN17MultiMissileScene10NopHandlerEv
    .extern _ZN17MultiMissileScene26AdvanceSecondsThenEnterEndEv
    .extern _ZN17MultiMissileScene29AdvanceCountdownThenEnterMainEv
    .extern _ZN17MultiMissileScene30AdvanceEndTimerThenEnterResultEv
    .extern _ZN17MultiMissileScene33AdvanceRouletteThenEnterCountdownEv
    .extern _ZN6Supply10NopHandlerEv
    .extern _ZN6Supply20NopHandlerAfterBurstEv
    .extern _ZN6Supply30AdvanceScaleDownThenEnterReadyEv
    .extern _ZN6Supply30AdvanceTouchNearThenEnterBurstEv
    .extern _ZN6Supply32AdvanceScaleUpThenEnterScaleDownEv
    .extern _ZN7Thrower10NopHandlerEv
    .extern _ZN7Thrower29AdvanceRotationToFrontInLoserEv
    .extern _ZN7Thrower22AdvanceRotationToFrontEv
    .extern _ZN7Thrower31AdvanceThrowThenEnterReadyOrRunEv
    .extern _ZN7Thrower31AdvanceTouchThenEnterRunOrThrowEv
    .extern _ZN7Thrower32AdvanceRunToTargetThenEnterStandEv
    .extern _ZN7Thrower32AdvanceStruckThenEnterReadyOrRunEv
    .extern _ZN7Thrower35AdvanceRunTowardTouchThenEnterReadyEv

    .global gScreenOffset
gScreenOffset:
    // 4-byte number, value 0x28
    .word 0x28
    .global gAdvanceRouletteFunc
gAdvanceRouletteFunc:
    // pointer to member function AdvanceRouletteThenEnterCountdown of MultiMissileScene
    .word _ZN17MultiMissileScene33AdvanceRouletteThenEnterCountdownEv
    .word 0x0
    .global gAdvanceTouchNearInMissileFunc
gAdvanceTouchNearInMissileFunc:
    // pointer to member function AdvanceTouchNearThenEnterBurst of Supply
    .word _ZN6Supply30AdvanceTouchNearThenEnterBurstEv
    .word 0x0
    .global gSupplyNopHandlerFunc
gSupplyNopHandlerFunc:
    // pointer to member function NopHandler of Supply
    .word _ZN6Supply10NopHandlerEv
    .word 0x0
    .global gAdvanceSlideAndTickFunc
gAdvanceSlideAndTickFunc:
    // pointer to member function AdvanceSlideAndTick of TeamRoulette
    .word _ZN12TeamRoulette19AdvanceSlideAndTickEv
    .word 0x0
    .global gSupplyNopAfterBurstFunc
gSupplyNopAfterBurstFunc:
    // pointer to member function NopHandlerAfterBurst of Supply
    .word _ZN6Supply20NopHandlerAfterBurstEv
    .word 0x0
    .global gSupplyNopAfterBurstCheckFunc
gSupplyNopAfterBurstCheckFunc:
    // pointer to member function NopHandlerAfterBurst of Supply
    .word _ZN6Supply20NopHandlerAfterBurstEv
    .word 0x0
    .global gAdvanceTouchNearInPushFunc
gAdvanceTouchNearInPushFunc:
    // pointer to member function AdvanceTouchNearThenEnterBurst of Supply
    .word _ZN6Supply30AdvanceTouchNearThenEnterBurstEv
    .word 0x0
    .global gNopHandlerAfterResultFunc
gNopHandlerAfterResultFunc:
    // pointer to member function NopHandler of MultiMissileScene
    .word _ZN17MultiMissileScene10NopHandlerEv
    .word 0x0
    .global gAdvanceRotationToFrontFunc
gAdvanceRotationToFrontFunc:
    // pointer to member function AdvanceRotationToFront of Thrower
    .word _ZN7Thrower22AdvanceRotationToFrontEv
    .word 0x0
    .global gAdvanceSecondsThenEnterEndFunc
gAdvanceSecondsThenEnterEndFunc:
    // pointer to member function AdvanceSecondsThenEnterEnd of MultiMissileScene
    .word _ZN17MultiMissileScene26AdvanceSecondsThenEnterEndEv
    .word 0x0
    .global gAdvanceEndTimerThenEnterResultFunc
gAdvanceEndTimerThenEnterResultFunc:
    // pointer to member function AdvanceEndTimerThenEnterResult of MultiMissileScene
    .word _ZN17MultiMissileScene30AdvanceEndTimerThenEnterResultEv
    .word 0x0
    .global gAdvanceHoldThenStartPlayersFunc
gAdvanceHoldThenStartPlayersFunc:
    // pointer to member function AdvanceHoldThenStartPlayers of TeamRoulette
    .word _ZN12TeamRoulette27AdvanceHoldThenStartPlayersEv
    .word 0x0
    .global gAdvanceRunToTargetInClampFunc
gAdvanceRunToTargetInClampFunc:
    // pointer to member function AdvanceRunToTargetThenEnterStand of Thrower
    .word _ZN7Thrower32AdvanceRunToTargetThenEnterStandEv
    .word 0x0
    .global gNopHandlerInClampFunc
gNopHandlerInClampFunc:
    // pointer to member function NopHandler of Thrower
    .word _ZN7Thrower10NopHandlerEv
    .word 0x0
    .global gAdvanceScaleUpInDrawFunc
gAdvanceScaleUpInDrawFunc:
    // pointer to member function AdvanceScaleUpThenEnterScaleDown of Supply
    .word _ZN6Supply32AdvanceScaleUpThenEnterScaleDownEv
    .word 0x0
    .global gAdvanceRotationToFrontInLoserFunc
gAdvanceRotationToFrontInLoserFunc:
    // pointer to member function AdvanceRotationToFrontInLoser of Thrower
    .word _ZN7Thrower29AdvanceRotationToFrontInLoserEv
    .word 0x0
    .global gAdvanceScaleUpFunc
gAdvanceScaleUpFunc:
    // pointer to member function AdvanceScaleUpThenEnterScaleDown of Supply
    .word _ZN6Supply32AdvanceScaleUpThenEnterScaleDownEv
    .word 0x0
    .global gNopHandlerInContactFunc
gNopHandlerInContactFunc:
    // pointer to member function NopHandler of Thrower
    .word _ZN7Thrower10NopHandlerEv
    .word 0x0
    .global gAdvanceTickThenEnterHoldStateFunc
gAdvanceTickThenEnterHoldStateFunc:
    // pointer to member function AdvanceTickThenEnterHoldState of TeamRoulette
    .word _ZN12TeamRoulette29AdvanceTickThenEnterHoldStateEv
    .word 0x0
    .global gAdvanceThrowFunc
gAdvanceThrowFunc:
    // pointer to member function AdvanceThrowThenEnterReadyOrRun of Thrower
    .word _ZN7Thrower31AdvanceThrowThenEnterReadyOrRunEv
    .word 0x0
    .global gAdvanceTouchNearThenEnterBurstFunc
gAdvanceTouchNearThenEnterBurstFunc:
    // pointer to member function AdvanceTouchNearThenEnterBurst of Supply
    .word _ZN6Supply30AdvanceTouchNearThenEnterBurstEv
    .word 0x0
    .global gAdvanceStruckFunc
gAdvanceStruckFunc:
    // pointer to member function AdvanceStruckThenEnterReadyOrRun of Thrower
    .word _ZN7Thrower32AdvanceStruckThenEnterReadyOrRunEv
    .word 0x0
    .global gAdvanceRunTowardTouchFunc
gAdvanceRunTowardTouchFunc:
    // pointer to member function AdvanceRunTowardTouchThenEnterReady of Thrower
    .word _ZN7Thrower35AdvanceRunTowardTouchThenEnterReadyEv
    .word 0x0
    .global gAdvanceTouchFunc
gAdvanceTouchFunc:
    // pointer to member function AdvanceTouchThenEnterRunOrThrow of Thrower
    .word _ZN7Thrower31AdvanceTouchThenEnterRunOrThrowEv
    .word 0x0
    .global gAdvanceRunToTargetFunc
gAdvanceRunToTargetFunc:
    // pointer to member function AdvanceRunToTargetThenEnterStand of Thrower
    .word _ZN7Thrower32AdvanceRunToTargetThenEnterStandEv
    .word 0x0
    .global gNopHandlerInStandFunc
gNopHandlerInStandFunc:
    // pointer to member function NopHandler of Thrower
    .word _ZN7Thrower10NopHandlerEv
    .word 0x0
    .global gAdvanceCountdownThenEnterMainFunc
gAdvanceCountdownThenEnterMainFunc:
    // pointer to member function AdvanceCountdownThenEnterMain of MultiMissileScene
    .word _ZN17MultiMissileScene29AdvanceCountdownThenEnterMainEv
    .word 0x0
    .global gAdvanceSlideAndTickInDrawFunc
gAdvanceSlideAndTickInDrawFunc:
    // pointer to member function AdvanceSlideAndTick of TeamRoulette
    .word _ZN12TeamRoulette19AdvanceSlideAndTickEv
    .word 0x0
    .global gAdvanceScaleDownThenEnterReadyFunc
gAdvanceScaleDownThenEnterReadyFunc:
    // pointer to member function AdvanceScaleDownThenEnterReady of Supply
    .word _ZN6Supply30AdvanceScaleDownThenEnterReadyEv
    .word 0x0
