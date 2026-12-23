    .text
    .arm

// Unpacks the data at r0 to r1 with halfword stores only: a size word, then groups of eight items, each a plain byte or a
// copy of 3 to 18 bytes already written.
    .global UncompressToHalfwords
    .type UncompressToHalfwords, @function
UncompressToHalfwords:
    // r3 = the halfword being built, r2 = the bit position of its next byte (0 or 8)
    stmfd sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
    mov r3, #0
    // sl = the size of the output, the upper three bytes of the first word
    ldr r8, [r0], #4
    mov sl, r8, lsr #8
    mov r2, #0
func_02067258_flags:
    // all written: done; else r6 = the next eight flags
    cmp sl, #0
    ble func_02067258_done
    ldrb r6, [r0], #1
    mov r7, #8
func_02067258_item:
    // eight items done: the next flags; a set top bit is a back copy
    subs r7, r7, #1
    blt func_02067258_flags
    tst r6, #128
    bne func_02067258_back_copy
    // one plain byte: put it into the halfword; store the halfword when it is full
    ldrb r9, [r0], #1
    orr r3, r3, r9, lsl r2
    sub sl, sl, #1
    eors r2, r2, #8
    streqh r3, [r1], #2
    moveq r3, #0
    b func_02067258_next
func_02067258_back_copy:
    // r5 = the count: the upper four bits plus 3
    ldrb r9, [r0]
    mov r8, #3
    add r5, r8, r9, asr #4
    // r4 = the distance: the other twelve bits plus 1
    ldrb r9, [r0], #1
    and r8, r9, #15
    mov r4, r8, lsl #8
    ldrb r9, [r0], #1
    orr r8, r9, r4
    add r4, r8, #1
    // lr = (8 - r2) xor ((r4 & 1) << 3)
    rsb r8, r2, #8
    and r9, r4, #1
    eor lr, r8, r9, lsl #3
    // the count comes off the size
    sub sl, sl, r5
func_02067258_copy_loop:
    // r8 = the distance back to the source halfword, rounded to a halfword
    eor lr, lr, #8
    rsb r8, r2, #8
    add r8, r4, r8, lsr #3
    mov r8, r8, lsr #1
    mov r8, r8, lsl #1
    // take its byte at lr and put it into the halfword; store the halfword when it is full
    ldrh r9, [r1, -r8]
    mov r8, #255
    and r8, r9, r8, lsl lr
    mov r8, r8, asr lr
    orr r3, r3, r8, lsl r2
    eors r2, r2, #8
    streqh r3, [r1], #2
    moveq r3, #0
    // until the count is done
    subs r5, r5, #1
    bgt func_02067258_copy_loop
func_02067258_next:
    // bytes left: the next item
    cmp sl, #0
    movgt r6, r6, lsl #1
    bgt func_02067258_item
    b func_02067258_flags
func_02067258_done:
    // restore and return
    ldmfd sp!, {r4, r5, r6, r7, r8, r9, sl, lr}
    bx lr
    .size UncompressToHalfwords, . - UncompressToHalfwords
