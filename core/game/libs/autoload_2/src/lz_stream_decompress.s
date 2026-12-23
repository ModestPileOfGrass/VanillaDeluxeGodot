    .text
    .arm

// LZ77 decompression of one chunk of input, resumable: r0 = state (output pointer, bytes still to write, current flag
// byte, flag bits left in it, first byte of a match, 1 when that first byte was read but not the second), r1 = input,
// r2 = input size. Stops when the input runs out or the output is complete, stores the state back and returns the bytes
// still to write. Output bytes are written with swpb.
    .global MI_ReadUncompLZ8
    .type MI_ReadUncompLZ8, @function
MI_ReadUncompLZ8:
    stmfd sp!, {r4, r5, r6, r7, r8, r9, sl}
    // load the state: r3 output pointer, r4 bytes still to write, r5 flag byte, r6 flag bits left, r7 pending match
    //   byte, r8 its pending flag
    ldr r3, [r0]
    ldr r4, [r0, #4]
    ldrb r5, [r0, #11]
    ldrb r6, [r0, #12]
    ldrb r7, [r0, #13]
    ldrb r8, [r0, #14]
func_020673bc_next_flags:
    // output complete: save and return
    cmp r4, #0
    ble func_020673bc_save_state
    // no flag bits left: read a new flag byte
    cmp r6, #0
    beq func_020673bc_read_flags
func_020673bc_next_block:
    // input used up: save and return
    cmp r2, #0
    beq func_020673bc_save_state
    // flag bit 7 set: a match
    tst r5, #128
    bne func_020673bc_match
    // flag bit 7 clear: copy one literal byte
    ldrb r9, [r1], #1
    sub r4, r4, #1
    sub r2, r2, #1
    swpb r9, r9, [r3]
    add r3, r3, #1
    b func_020673bc_block_done
func_020673bc_match:
    // first byte already read in an earlier chunk: go on to the second
    cmp r8, #0
    bne func_020673bc_second_match_byte
    // read the first byte (length and offset high nibble) and mark it pending
    ldrb r7, [r1], #1
    mov r8, #1
    sub r2, r2, #1
func_020673bc_second_match_byte:
    // input used up: save and return with the first byte pending
    cmp r2, #0
    beq func_020673bc_save_state
    // r9 = offset: ((first byte & 0xf) << 8 | second byte) + 1; the match is now complete (r8 = 0)
    and r9, r7, #15
    mov sl, r9, lsl #8
    ldrb r9, [r1], #1
    mov r8, #0
    sub r2, r2, #1
    orr r9, r9, sl
    add r9, r9, #1
    // r7 = length: (first byte >> 4) + 3 (a length of 0 copies nothing)
    mov sl, #3
    adds r7, sl, r7, asr #4
    beq func_020673bc_block_done
func_020673bc_copy_match_byte:
    // copy one byte from r9 bytes back in the output
    ldrb sl, [r3, -r9]
    sub r4, r4, #1
    swpb sl, sl, [r3]
    add r3, r3, #1
    subs r7, r7, #1
    bgt func_020673bc_copy_match_byte
func_020673bc_block_done:
    // output complete: save and return
    cmp r4, #0
    beq func_020673bc_save_state
    // shift the next flag bit into bit 7; flag bits left: next block
    mov r5, r5, lsl #1
    subs r6, r6, #1
    bne func_020673bc_next_block
func_020673bc_read_flags:
    // input used up: save and return
    cmp r2, #0
    beq func_020673bc_save_state
    // r5 = the next flag byte, r6 = its 8 bits
    ldrb r5, [r1], #1
    mov r6, #8
    sub r2, r2, #1
    b func_020673bc_next_flags
func_020673bc_save_state:
    // store the state back and return the bytes still to write
    str r3, [r0]
    str r4, [r0, #4]
    strb r5, [r0, #11]
    strb r6, [r0, #12]
    strb r7, [r0, #13]
    strb r8, [r0, #14]
    mov r0, r4
    ldmfd sp!, {r4, r5, r6, r7, r8, r9, sl}
    bx lr
    .size MI_ReadUncompLZ8, . - MI_ReadUncompLZ8
