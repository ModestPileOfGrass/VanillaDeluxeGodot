    .text
    .arm

// Float three-way compare: 0 equal, 1 less, 2 greater, 3 unordered.
    .global CompareFloatsThreeWay
    .type CompareFloatsThreeWay, @function
CompareFloatsThreeWay:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    movcc r0, #3
    bxcc lr
    // is b a NaN?
    cmp r3, r1, lsl #1
    movcc r0, #3
    bxcc lr
    // negative a: sign-magnitude to two's complement, -(a & 0x7fffffff); same for b below
    cmp r0, #0
    bicmi r0, r0, #-2147483648
    rsbmi r0, r0, #0
    cmp r1, #0
    bicmi r1, r1, #-2147483648
    rsbmi r1, r1, #0
    // compare the converted values
    cmp r0, r1
    moveq r0, #0
    movlt r0, #1
    movgt r0, #2
    bx lr
    .size CompareFloatsThreeWay, . - CompareFloatsThreeWay

// Float three-way compare like CompareFloatsThreeWay, with the two NaN tests merged (cmpcs).
    .global CompareFloatsThreeWayMerged
    .type CompareFloatsThreeWayMerged, @function
CompareFloatsThreeWayMerged:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    // if a is not, is b a NaN?
    cmpcs r3, r1, lsl #1
    movcc r0, #3
    bxcc lr
    // negative a: sign-magnitude to two's complement, -(a & 0x7fffffff); same for b below
    cmp r0, #0
    bicmi r0, r0, #-2147483648
    rsbmi r0, r0, #0
    cmp r1, #0
    bicmi r1, r1, #-2147483648
    rsbmi r1, r1, #0
    // compare the converted values
    cmp r0, r1
    moveq r0, #0
    movlt r0, #1
    movgt r0, #2
    bx lr
    .size CompareFloatsThreeWayMerged, . - CompareFloatsThreeWayMerged

// Float a != b: 1 when unordered or different, 0 when equal (+0 and -0 equal).
    .global _fneq
    .type _fneq, @function
_fneq:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    movcc r0, #1
    bxcc lr
    // is b a NaN?
    cmp r3, r1, lsl #1
    movcc r0, #1
    bxcc lr
    // +0 and -0: both zero apart from the sign bits counts as equal
    orr r3, r0, r1
    movs r3, r3, lsl #1
    moveq r0, #0
    bxeq lr
    // compare the converted values
    cmp r0, r1
    // different gives 1, equal gives 0
    movne r0, #1
    moveq r0, #0
    bx lr
    .size _fneq, . - _fneq

// Float a == b: 1 when equal (+0 and -0 equal), 0 when unordered or different.
    .global _feq
    .type _feq, @function
_feq:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    movcc r0, #0
    bxcc lr
    // is b a NaN?
    cmp r3, r1, lsl #1
    movcc r0, #0
    bxcc lr
    // +0 and -0: both zero apart from the sign bits counts as equal
    orr r3, r0, r1
    movs r3, r3, lsl #1
    moveq r0, #1
    bxeq lr
    // compare the converted values
    cmp r0, r1
    moveq r0, #1
    // equal gives 1, different gives 0
    movne r0, #0
    bx lr
    .size _feq, . - _feq

// Float equality into the Z flag; unordered sets ne (movs r2, #1).
    .global CompareFloatsEqualFlags
    .type CompareFloatsEqualFlags, @function
CompareFloatsEqualFlags:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    bcs func_0207d60c_check_b
    // unordered: the flags say not equal
    movs r2, #1
    bx lr
func_0207d60c_check_b:
    // is b a NaN?
    cmp r3, r1, lsl #1
    bcs func_0207d60c_compare
    // unordered: the flags say not equal
    movs r2, #1
    bx lr
func_0207d60c_compare:
    // +0 and -0: both zero apart from the sign bits counts as equal
    orr r3, r0, r1
    movs r3, r3, lsl #1
    bxeq lr
    // compare the converted values
    cmp r0, r1
    bx lr
    .size CompareFloatsEqualFlags, . - CompareFloatsEqualFlags

// Float a < b: 1 or 0, 0 when unordered.
    .global _fls
    .type _fls, @function
_fls:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    // if a is not, is b a NaN?
    cmpcs r3, r1, lsl #1
    movcc r0, #0
    bxcc lr
    // negative a: sign-magnitude to two's complement, -(a & 0x7fffffff); same for b below
    cmp r0, #0
    bicmi r0, r0, #-2147483648
    rsbmi r0, r0, #0
    cmp r1, #0
    bicmi r1, r1, #-2147483648
    rsbmi r1, r1, #0
    // compare the converted values
    cmp r0, r1
    movlt r0, #1
    movge r0, #0
    bx lr
    .size _fls, . - _fls

// Float a <= b: 1 or 0, 0 when unordered.
    .global _fleq
    .type _fleq, @function
_fleq:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    // if a is not, is b a NaN?
    cmpcs r3, r1, lsl #1
    movcc r0, #0
    bxcc lr
    // negative a: sign-magnitude to two's complement, -(a & 0x7fffffff); same for b below
    cmp r0, #0
    bicmi r0, r0, #-2147483648
    rsbmi r0, r0, #0
    cmp r1, #0
    bicmi r1, r1, #-2147483648
    rsbmi r1, r1, #0
    // compare the converted values
    cmp r0, r1
    movle r0, #1
    movgt r0, #0
    bx lr
    .size _fleq, . - _fleq

// Float ordered compare into the flags; unordered sets the flags with adds (0xff000000 + 0x10000000).
    .global CompareFloatsOrderedFlags
    .type CompareFloatsOrderedFlags, @function
CompareFloatsOrderedFlags:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    // if a is not, is b a NaN?
    cmpcs r3, r1, lsl #1
    bcs func_0207d6bc_compare
    // unordered: set the flags with the add below
    mov r2, #-16777216
    adds r2, r2, #268435456
    bx lr
func_0207d6bc_compare:
    // +0 and -0: both zero apart from the sign bits counts as equal
    orr r3, r0, r1
    movs r3, r3, lsl #1
    cmpeq r0, r0
    bxeq lr
    // a sign bit set: the raw words compare the other way round
    orrs r2, r0, r1
    bmi func_0207d6bc_sign_set
    // compare the converted values
    cmp r0, r1
    bx lr
func_0207d6bc_sign_set:
    cmp r1, r0
    bx lr
    .size CompareFloatsOrderedFlags, . - CompareFloatsOrderedFlags

// Float a > b: 1 or 0, 0 when unordered.
    .global _fgr
    .type _fgr, @function
_fgr:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    // if a is not, is b a NaN?
    cmpcs r3, r1, lsl #1
    movcc r0, #0
    bxcc lr
    // negative a: sign-magnitude to two's complement, -(a & 0x7fffffff); same for b below
    cmp r0, #0
    bicmi r0, r0, #-2147483648
    rsbmi r0, r0, #0
    cmp r1, #0
    bicmi r1, r1, #-2147483648
    rsbmi r1, r1, #0
    // compare the converted values
    cmp r0, r1
    movgt r0, #1
    movle r0, #0
    bx lr
    .size _fgr, . - _fgr

// Float a >= b: 1 or 0, 0 when unordered.
    .global _fgeq
    .type _fgeq, @function
_fgeq:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    // if a is not, is b a NaN?
    cmpcs r3, r1, lsl #1
    movcc r0, #0
    bxcc lr
    // negative a: sign-magnitude to two's complement, -(a & 0x7fffffff); same for b below
    cmp r0, #0
    bicmi r0, r0, #-2147483648
    rsbmi r0, r0, #0
    cmp r1, #0
    bicmi r1, r1, #-2147483648
    rsbmi r1, r1, #0
    // compare the converted values
    cmp r0, r1
    movge r0, #1
    movlt r0, #0
    bx lr
    .size _fgeq, . - _fgeq

// Float ordered compare into the flags; unordered returns the flags of the NaN test.
    .global CompareFloatsOrderedFlagsKeepNanTest
    .type CompareFloatsOrderedFlagsKeepNanTest, @function
CompareFloatsOrderedFlagsKeepNanTest:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    // if a is not, is b a NaN?
    cmpcs r3, r1, lsl #1
    bcs func_0207d778_compare
    bx lr
func_0207d778_compare:
    // +0 and -0: both zero apart from the sign bits counts as equal
    orr r3, r0, r1
    movs r3, r3, lsl #1
    cmpeq r0, r0
    bxeq lr
    // a sign bit set: the raw words compare the other way round
    orrs r2, r0, r1
    bmi func_0207d778_sign_set
    // compare the converted values
    cmp r0, r1
    bx lr
func_0207d778_sign_set:
    cmp r1, r0
    bx lr
    .size CompareFloatsOrderedFlagsKeepNanTest, . - CompareFloatsOrderedFlagsKeepNanTest

// Float unordered test: 1 when either argument is a NaN, else 0.
    .global FloatsAreUnordered
    .type FloatsAreUnordered, @function
FloatsAreUnordered:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    movcc r0, #1
    bxcc lr
    // is b a NaN?
    cmp r3, r1, lsl #1
    movcc r0, #1
    bxcc lr
    mov r0, #0
    bx lr
    .size FloatsAreUnordered, . - FloatsAreUnordered

// Float ordered test: 0 when either argument is a NaN, else 1.
    .global FloatsAreOrdered
    .type FloatsAreOrdered, @function
FloatsAreOrdered:
    // r3 = 0xff000000: a float shifted left by one is above this only when it is a NaN
    mov r3, #-16777216
    // is a a NaN? (carry clear: yes)
    cmp r3, r0, lsl #1
    movcc r0, #0
    bxcc lr
    // is b a NaN?
    cmp r3, r1, lsl #1
    movcc r0, #0
    bxcc lr
    mov r0, #1
    bx lr
    .size FloatsAreOrdered, . - FloatsAreOrdered

// Double three-way compare (r1:r0 against r3:r2): 0 equal, 1 less, 2 greater, 3 unordered.
    .global CompareDoublesThreeWay
    .type CompareDoublesThreeWay, @function
CompareDoublesThreeWay:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207d7fc_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207d7fc_check_b_nan
func_0207d7fc_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207d7fc_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    moveq r0, #0
    movcc r0, #1
    movhi r0, #2
    bx lr
func_0207d7fc_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    moveq r0, #0
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    moveq r0, #0
    movcc r0, #1
    movhi r0, #2
    bx lr
func_0207d7fc_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #3
    bxne lr
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    movhi r0, #3
    bxhi lr
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207d7fc_compare
func_0207d7fc_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #3
    bxne lr
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    movhi r0, #3
    bxhi lr
    b func_0207d7fc_compare
    .size CompareDoublesThreeWay, . - CompareDoublesThreeWay

// Double three-way compare, same as CompareDoublesThreeWay.
    .global CompareDoublesThreeWayCopy
    .type CompareDoublesThreeWayCopy, @function
CompareDoublesThreeWayCopy:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207d88c_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207d88c_check_b_nan
func_0207d88c_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207d88c_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    moveq r0, #0
    movcc r0, #1
    movhi r0, #2
    bx lr
func_0207d88c_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    moveq r0, #0
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    moveq r0, #0
    movcc r0, #1
    movhi r0, #2
    bx lr
func_0207d88c_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #3
    bxne lr
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    movhi r0, #3
    bxhi lr
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207d88c_compare
func_0207d88c_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #3
    bxne lr
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    movhi r0, #3
    bxhi lr
    b func_0207d88c_compare
    .size CompareDoublesThreeWayCopy, . - CompareDoublesThreeWayCopy

// Double a != b: 1 when unordered or different, 0 when equal.
    .global _dneq
    .type _dneq, @function
_dneq:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207d91c_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207d91c_check_b_nan
func_0207d91c_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207d91c_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    // different gives 1, equal gives 0
    movne r0, #1
    moveq r0, #0
    bx lr
func_0207d91c_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    moveq r0, #0
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    // different gives 1, equal gives 0
    movne r0, #1
    moveq r0, #0
    bx lr
func_0207d91c_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #1
    bxne lr
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    movhi r0, #1
    bxhi lr
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207d91c_compare
func_0207d91c_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #1
    bxne lr
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    movhi r0, #1
    bxhi lr
    b func_0207d91c_compare
    .size _dneq, . - _dneq

// Double a == b: 1 when equal, 0 when unordered or different.
    .global _deq
    .type _deq, @function
_deq:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207d9a4_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207d9a4_check_b_nan
func_0207d9a4_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207d9a4_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    moveq r0, #1
    // equal gives 1, different gives 0
    movne r0, #0
    bx lr
func_0207d9a4_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    moveq r0, #1
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    moveq r0, #1
    // equal gives 1, different gives 0
    movne r0, #0
    bx lr
func_0207d9a4_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    movhi r0, #0
    bxhi lr
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207d9a4_compare
func_0207d9a4_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    movne r0, #0
    bxne lr
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    movhi r0, #0
    bxhi lr
    b func_0207d9a4_compare
    .size _deq, . - _deq

// Double equality into the Z flag; unordered sets ne (movs ip, #1).
    .global CompareDoublesEqualFlags
    .type CompareDoublesEqualFlags, @function
CompareDoublesEqualFlags:
    // ip = 0x00200000: cmn ip, hi << 1 carries when the exponent is all ones (infinity or NaN)
    mov ip, #2097152
    // a's exponent all ones?
    cmn ip, r1, lsl #1
    bcs func_0207da2c_check_a_nan
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcs func_0207da2c_check_b_nan
func_0207da2c_compare:
    // a sign bit set in either high word: compare the other way round
    orrs ip, r3, r1
    bmi func_0207da2c_sign_set
    // compare the high words, then the low words
    cmp r1, r3
    cmpeq r0, r2
    bx lr
func_0207da2c_sign_set:
    // +0 and -0: high words that are only sign bits and zero low words count as equal
    orr ip, r0, ip, lsl #1
    orrs ip, ip, r2
    bxeq lr
    // reversed: compare the high words, then the low words
    cmp r3, r1
    cmpeq r2, r0
    bx lr
func_0207da2c_check_a_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    beq func_0207da2c_a_low_word
    // unordered: the flags say not equal
    movs ip, #1
    bx lr
func_0207da2c_a_low_word:
    // a's mantissa low word set: a NaN, not infinity
    cmp r0, #0
    bls func_0207da2c_check_b
    // unordered: the flags say not equal
    movs ip, #1
    bx lr
func_0207da2c_check_b:
    // b's exponent all ones?
    cmn ip, r3, lsl #1
    bcc func_0207da2c_compare
func_0207da2c_check_b_nan:
    // exponent all ones: mantissa bits in the high word make it a NaN (the unordered result)
    beq func_0207da2c_b_low_word
    // unordered: the flags say not equal
    movs ip, #1
    bx lr
func_0207da2c_b_low_word:
    // b's mantissa low word set: a NaN, not infinity
    cmp r2, #0
    bls func_0207da2c_compare
    // unordered: the flags say not equal
    movs ip, #1
    bx lr
    .size CompareDoublesEqualFlags, . - CompareDoublesEqualFlags
