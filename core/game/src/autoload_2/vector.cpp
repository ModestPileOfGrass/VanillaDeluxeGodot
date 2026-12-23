#include "autoload_2/vector.h"
#include "autoload_2/vector_arithmetic.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "fixed_vector_math_3.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "fixed12.h"

u32 AdvanceRandomState(u32 *state) {
    u32 seed;
    u32 increment;
    u32 multiplier;

    seed = *state;
    multiplier = 0x19660d;
    increment = 0x3c6ef35f;
    // PORT: was umull, adds, adc. The sum's carry goes into the high word together with the sum itself.
    u64 product = (u64) seed * multiplier;
    u64 sum = (u64) increment + (u32) product;
    increment = (u32) sum;
    multiplier = (u32) (product >> 32) + increment + (u32) (sum >> 32);
    *state = multiplier;
    return multiplier;
}

TouchPoint TouchPoint::ComputeDifference(TouchPoint *other) {
    return TouchPoint(mPosX - other->mPosX, mPosY - other->mPosY);
}

s32 Vector::ApproachTarget(Vector *target, s32 fraction, s32 maxLength, s32 minLength) {
    Vector offset;

    if (IsNotEqualTo((Vec3 *) &target->x)) {
        offset = ComputeVectorDifference(*this, *target);
        s32 distance = offset.ComputeLength();
        if (distance < minLength) {
            x = target->x;
            y = target->y;
            z = target->z;
        } else {
            s32 length = MUL_FIXED12_ROUNDED(distance, fraction);
            offset.MultiplyInPlace(fraction);
            if (length != 0) {
                if (length > maxLength) {
                    offset.MultiplyInPlace(FX_Div(maxLength, length));
                } else if (length < minLength) {
                    offset.MultiplyInPlace(FX_Div(minLength, length));
                }
                VEC_Subtract(this, &offset, this);
            } else {
                x = target->x;
                y = target->y;
                z = target->z;
            }
        }
    }
    return ComputeDistanceTo((Vec3 *) &target->x);
}

s32 PlaneVector::ApproachTarget(PlaneVector *target, s32 fraction, s32 maxLength, s32 minLength) {
    PlaneVector offset;

    if (IsNotEqualTo(&target->mX)) {
        offset = ComputePairDifference(this, &target->mX);
        s32 distance = offset.ComputeLength();
        if (distance < minLength) {
            mX = target->mX;
            mY = target->mY;
        } else {
            s32 length = MUL_FIXED12_ROUNDED(distance, fraction);
            offset.MultiplyInPlace(fraction);
            if (length != 0) {
                if (length > maxLength) {
                    offset.MultiplyInPlace(FX_Div(maxLength, length));
                } else if (length < minLength) {
                    offset.MultiplyInPlace(FX_Div(minLength, length));
                }
                mX -= offset.mX;
                mY -= offset.mY;
            } else {
                mX = target->mX;
                mY = target->mY;
            }
        }
    }
    return ComputeDistanceTo(&target->mX);
}
