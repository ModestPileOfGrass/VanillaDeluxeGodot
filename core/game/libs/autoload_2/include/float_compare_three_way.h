#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

u32 CompareFloatsThreeWay(u32 a, u32 b);
u32 CompareFloatsThreeWayMerged(u32 a, u32 b);
u32 _fneq(u32 a, u32 b);
u32 _feq(u32 a, u32 b);
u32 CompareFloatsEqualFlags(u32 a, u32 b);
s32 _fls(s32 a, s32 b);
u32 _fleq(u32 a, u32 b);
u32 CompareFloatsOrderedFlags(u32 a, u32 b);
u32 _fgr(u32 a, u32 b);
u32 _fgeq(u32 a, u32 b);
u32 CompareFloatsOrderedFlagsKeepNanTest(u32 a, u32 b);
u32 FloatsAreUnordered(u32 a, u32 b);
u32 FloatsAreOrdered(u32 a, u32 b);
u32 CompareDoublesThreeWay(u32 a0, u32 a1, u32 b0, u32 b1);
u32 CompareDoublesThreeWayCopy(u32 a0, u32 a1, u32 b0, u32 b1);
u32 _dneq(u32 a0, u32 a1, u32 b0, u32 b1);
u32 _deq(u32 a0, u32 a1, u32 b0, u32 b1);
u32 CompareDoublesEqualFlags(u32 a0, u32 a1, u32 b0, u32 b1);
void CompareDoublesEqualNoNanTest(void);
u32 _dls(u32 a0, u32 a1, u32 b0, u32 b1);
u32 _dleq(u32 a0, u32 a1, u32 b0, u32 b1);
u32 CompareDoublesOrderedFlags(u32 a0, u32 a1, u32 b0, u32 b1);
void CompareDoublesOrderedNoNanTest(void);
u32 _dgr(u32 a0, u32 a1, u32 b0, u32 b1);
u32 _dgeq(u32 a0, u32 a1, u32 b0, u32 b1);
u32 CompareDoublesOrderedFlagsZeroAdd(u32 a0, u32 a1, u32 b0, u32 b1);
void CompareDoublesZeroAddNoNanTest(void);
u32 DoublesAreUnordered(u32 a0, u32 a1, u32 b0, u32 b1);
u32 DoublesAreOrdered(u32 a0, u32 a1, u32 b0, u32 b1);

#ifdef __cplusplus
}
#endif
