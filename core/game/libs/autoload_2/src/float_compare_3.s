    .text
    .extern CompareDoublesOrderedFlags
    .arm

// Entry to CompareDoublesOrderedFlags past its NaN tests.
    .global CompareDoublesOrderedNoNanTest
    .type CompareDoublesOrderedNoNanTest, @function
CompareDoublesOrderedNoNanTest:
    // func_0207dbc0_compare
    b CompareDoublesOrderedFlags+0x14
    .size CompareDoublesOrderedNoNanTest, . - CompareDoublesOrderedNoNanTest

// Double a > b: 1 or 0, 0 when unordered.
    .global _dgr
    .type _dgr, @function
_dgr:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207dc58_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207dc58_check_b_nan
func_0207dc58_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207dc58_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    movhi r0, #1
    movls r0, #0
    bx lr
func_0207dc58_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    moveq r0, #0
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    movhi r0, #1
    movls r0, #0
    bx lr
func_0207dc58_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    movhi r0, #0
    bxhi lr
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207dc58_compare
func_0207dc58_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    movhi r0, #0
    bxhi lr
    b func_0207dc58_compare
    .size _dgr, . - _dgr

// Double a >= b: 1 or 0, 0 when unordered.
    .global _dgeq
    .type _dgeq, @function
_dgeq:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207dce0_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207dce0_check_b_nan
func_0207dce0_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207dce0_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    movcs r0, #1
    movcc r0, #0
    bx lr
func_0207dce0_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    moveq r0, #1
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    movcs r0, #1
    movcc r0, #0
    bx lr
func_0207dce0_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    movhi r0, #0
    bxhi lr
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207dce0_compare
func_0207dce0_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    movhi r0, #0
    bxhi lr
    b func_0207dce0_compare
    .size _dgeq, . - _dgeq

// Double ordered compare into the flags; unordered sets the flags with adds ip, #0.
    .global CompareDoublesOrderedFlagsZeroAdd
    .type CompareDoublesOrderedFlagsZeroAdd, @function
CompareDoublesOrderedFlagsZeroAdd:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207dd68_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207dd68_check_b_nan
func_0207dd68_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207dd68_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    bx lr
func_0207dd68_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    cmpeq r1, r1
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    bx lr
func_0207dd68_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    beq func_0207dd68_a_low_word
    // unordered: set the flags with the add below
    mov ip, #0
    adds ip, ip, #0
    bx lr
func_0207dd68_a_low_word:
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    bls func_0207dd68_check_b
    // unordered: set the flags with the add below
    mov ip, #0
    adds ip, ip, #0
    bx lr
func_0207dd68_check_b:
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207dd68_compare
func_0207dd68_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    beq func_0207dd68_b_low_word
    // unordered: set the flags with the add below
    mov ip, #0
    adds ip, ip, #0
    bx lr
func_0207dd68_b_low_word:
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    bls func_0207dd68_compare
    // unordered: set the flags with the add below
    mov ip, #0
    adds ip, ip, #0
    bx lr
    .size CompareDoublesOrderedFlagsZeroAdd, . - CompareDoublesOrderedFlagsZeroAdd
