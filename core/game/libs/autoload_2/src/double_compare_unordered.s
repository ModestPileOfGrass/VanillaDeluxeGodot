    .text
    .extern CompareDoublesOrderedFlagsZeroAdd
    .arm

// Entry to CompareDoublesOrderedFlagsZeroAdd past its NaN tests.
    .global CompareDoublesZeroAddNoNanTest
    .type CompareDoublesZeroAddNoNanTest, @function
CompareDoublesZeroAddNoNanTest:
    // func_0207dd68_compare
    b CompareDoublesOrderedFlagsZeroAdd+0x14
    .size CompareDoublesZeroAddNoNanTest, . - CompareDoublesZeroAddNoNanTest

// Double unordered test: 1 when either argument is a NaN, else 0.
    .global DoublesAreUnordered
    .type DoublesAreUnordered, @function
DoublesAreUnordered:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207de00_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207de00_check_b_nan
func_0207de00_ordered:
    mov r0, #0
    bx lr
func_0207de00_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #1
    bxne lr
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    movhi r0, #1
    bxhi lr
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207de00_ordered
func_0207de00_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #1
    bxne lr
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    movhi r0, #1
    bxhi lr
    b func_0207de00_ordered
    .size DoublesAreUnordered, . - DoublesAreUnordered

// Double ordered test: 0 when either argument is a NaN, else 1.
    .global DoublesAreOrdered
    .type DoublesAreOrdered, @function
DoublesAreOrdered:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207de50_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207de50_check_b_nan
func_0207de50_ordered:
    mov r0, #1
    bx lr
func_0207de50_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    movhi r0, #0
    bxhi lr
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207de50_ordered
func_0207de50_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    movhi r0, #0
    bxhi lr
    b func_0207de50_ordered
    .size DoublesAreOrdered, . - DoublesAreOrdered
