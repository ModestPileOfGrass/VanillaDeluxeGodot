#pragma once

#include "types.h"
#include "types.h"

class Vector;

class PlaneVector;

s32 ComputeSquareRoot(u64 value);

PlaneVector ComputePairDifference(PlaneVector *vector, s32 *subtrahend);

Vector ComputeVectorSum(const Vector &vector, const Vec3 &addend);

Vector ComputeVectorDifference(const Vector &vector, const Vec3 &subtrahend);
