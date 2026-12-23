    .text
    .arm

// Count of leading zero bits of r0 (32 for 0).
    .global OsCountZeroBits
    .type OsCountZeroBits, @function
OsCountZeroBits:
    // r0 = number of zero bits above the highest set bit
    clz r0, r0
    bx lr
    .size OsCountZeroBits, . - OsCountZeroBits
