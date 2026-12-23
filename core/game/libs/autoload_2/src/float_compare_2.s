    .text
    .extern CompareDoublesEqualFlags
    .arm

// Entry to CompareDoublesEqualFlags past its NaN tests.
    .global CompareDoublesEqualNoNanTest
    .type CompareDoublesEqualNoNanTest, @function
CompareDoublesEqualNoNanTest:
    // continue in CompareDoublesEqualFlags, past its NaN tests
    b CompareDoublesEqualFlags+0x14
    .size CompareDoublesEqualNoNanTest, . - CompareDoublesEqualNoNanTest

// Double a < b: 1 or 0, 0 when unordered.
    .global _dls
    .type _dls, @function
_dls:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207dab0_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207dab0_check_b_nan
func_0207dab0_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207dab0_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    movcc r0, #1
    movcs r0, #0
    bx lr
func_0207dab0_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    moveq r0, #0
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    movcc r0, #1
    movcs r0, #0
    bx lr
func_0207dab0_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    movhi r0, #0
    bxhi lr
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207dab0_compare
func_0207dab0_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    movhi r0, #0
    bxhi lr
    b func_0207dab0_compare
    .size _dls, . - _dls

// Double a <= b: 1 or 0, 0 when unordered.
    .global _dleq
    .type _dleq, @function
_dleq:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207db38_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207db38_check_b_nan
func_0207db38_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207db38_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    movls r0, #1
    movhi r0, #0
    bx lr
func_0207db38_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    moveq r0, #1
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    movls r0, #1
    movhi r0, #0
    bx lr
func_0207db38_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    movhi r0, #0
    bxhi lr
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207db38_compare
func_0207db38_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    movhi r0, #0
    bxhi lr
    b func_0207db38_compare
    .size _dleq, . - _dleq

// Double ordered compare into the flags; unordered sets the flags with adds (0xff000000 + 0x10000000).
    .global CompareDoublesOrderedFlags
    .type CompareDoublesOrderedFlags, @function
CompareDoublesOrderedFlags:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207dbc0_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207dbc0_check_b_nan
func_0207dbc0_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207dbc0_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    bx lr
func_0207dbc0_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    cmpeq r1, r1
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    bx lr
func_0207dbc0_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    beq func_0207dbc0_a_low_word
    // unordered: set the flags with the add below
    mov ip, #-16777216
    adds ip, ip, #268435456
    bx lr
func_0207dbc0_a_low_word:
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    bls func_0207dbc0_check_b
    // unordered: set the flags with the add below
    mov ip, #-16777216
    adds ip, ip, #268435456
    bx lr
func_0207dbc0_check_b:
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207dbc0_compare
func_0207dbc0_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    beq func_0207dbc0_b_low_word
    // unordered: set the flags with the add below
    mov ip, #-16777216
    adds ip, ip, #268435456
    bx lr
func_0207dbc0_b_low_word:
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    bls func_0207dbc0_compare
    // unordered: set the flags with the add below
    mov ip, #-16777216
    adds ip, ip, #268435456
    bx lr
    .size CompareDoublesOrderedFlags, . - CompareDoublesOrderedFlags
