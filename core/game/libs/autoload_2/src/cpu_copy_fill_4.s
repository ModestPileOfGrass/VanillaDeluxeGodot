    .text
    .arm

// Atomic exchange: stores r0 at the word [r1] and returns the word that was there, in one bus operation.
    .global MI_SwapWord
    .type MI_SwapWord, @function
MI_SwapWord:
    // r0 = old [r1], [r1] = r0
    swp r0, r0, [r1]
    bx lr
    .size MI_SwapWord, . - MI_SwapWord

// LZ77 decompression from r0 to r1 (header word: size << 8; then flag bytes, bit 7 first, 0 = one literal byte, 1 = a 2-byte match: length (high nibble) + 3, offset (12 bits) + 1). Every output byte is written with swpb.
    .global MI_UncompressLZ8
    .type MI_UncompressLZ8, @function
MI_UncompressLZ8:
    stmfd sp!, {r4, r5, r6, lr}
    // r2 = the decompressed size: the header word >> 8
    ldr r5, [r0], #4
    mov r2, r5, lsr #8
func_020671c4_next_flags:
    // all bytes written: done
    cmp r2, #0
    ble func_020671c4_done
    // lr = the next flag byte, r4 = the 8 blocks it covers
    ldrb lr, [r0], #1
    mov r4, #8
func_020671c4_next_block:
    // the 8 blocks of this flag byte done: read the next flag byte
    subs r4, r4, #1
    blt func_020671c4_next_flags
    // flag bit 7 set: a match
    tst lr, #128
    bne func_020671c4_match
    // flag bit 7 clear: copy one literal byte
    ldrb r6, [r0], #1
    swpb r6, r6, [r1]
    add r1, r1, #1
    sub r2, r2, #1
    b func_020671c4_block_done
func_020671c4_match:
    // r3 = length: (first byte >> 4) + 3
    ldrb r5, [r0]
    mov r6, #3
    add r3, r6, r5, asr #4
    // ip = offset: ((first byte & 0xf) << 8 | second byte) + 1
    ldrb r6, [r0], #1
    and r5, r6, #15
    mov ip, r5, lsl #8
    ldrb r6, [r0], #1
    orr r5, r6, ip
    add ip, r5, #1
    sub r2, r2, r3
func_020671c4_copy_match_byte:
    // copy one byte from ip bytes back in the output
    ldrb r5, [r1, -ip]
    swpb r5, r5, [r1]
    add r1, r1, #1
    subs r3, r3, #1
    bgt func_020671c4_copy_match_byte
func_020671c4_block_done:
    // bytes left: shift the next flag bit into bit 7 and do the next block
    cmp r2, #0
    movgt lr, lr, lsl #1
    bgt func_020671c4_next_block
    b func_020671c4_next_flags
func_020671c4_done:
    ldmfd sp!, {r4, r5, r6, lr}
    bx lr
    .size MI_UncompressLZ8, . - MI_UncompressLZ8
