    .text
    .arm

// Fills r2 bytes at r1 with the word r0, a word at a time.
    .global MIi_CpuClear32
    .type MIi_CpuClear32, @function
MIi_CpuClear32:
    // ip = end address
    add ip, r1, r2
MIi_CpuClear32_loop:
    // below the end: store the word, step 4 bytes, go round
    cmp r1, ip
    stmltia r1!, {r0}
    blt MIi_CpuClear32_loop
    bx lr
    .size MIi_CpuClear32, . - MIi_CpuClear32

// Copies r2 bytes from r0 to r1, a word at a time.
    .global MIi_CpuCopy32
    .type MIi_CpuCopy32, @function
MIi_CpuCopy32:
    // ip = end of the output
    add ip, r1, r2
MIi_CpuCopy32_loop:
    // below the end: move one word, step both pointers
    cmp r1, ip
    ldmltia r0!, {r2}
    stmltia r1!, {r2}
    blt MIi_CpuCopy32_loop
    bx lr
    .size MIi_CpuCopy32, . - MIi_CpuCopy32

// Sends r2 bytes from r0 to the one address r1, a word at a time.
    .global MIi_CpuSend32
    .type MIi_CpuSend32, @function
MIi_CpuSend32:
    // ip = end of the source
    add ip, r0, r2
MIi_CpuSend32_loop:
    // below the end: load a word, step the source, store it at the same address
    cmp r0, ip
    ldmltia r0!, {r2}
    strlt r2, [r1]
    blt MIi_CpuSend32_loop
    bx lr
    .size MIi_CpuSend32, . - MIi_CpuSend32

// Fills r2 bytes at r1 with the word r0, 32 bytes at a time, then the rest a word at a time.
    .global MIi_CpuClearFast
    .type MIi_CpuClearFast, @function
MIi_CpuClearFast:
    // save the registers that hold the copies of the word
    stmfd sp!, {r4, r5, r6, r7, r8, r9}
    // r9 = end; ip = end of the whole 32-byte blocks
    add r9, r1, r2
    mov ip, r2, lsr #5
    add ip, r1, ip, lsl #5
    // eight copies of the word: r0 and r2 to r8
    mov r2, r0
    mov r3, r2
    mov r4, r2
    mov r5, r2
    mov r6, r2
    mov r7, r2
    mov r8, r2
MIi_CpuClearFast_blocks:
    // whole blocks: eight words at a time
    cmp r1, ip
    stmltia r1!, {r0, r2, r3, r4, r5, r6, r7, r8}
    blt MIi_CpuClearFast_blocks
MIi_CpuClearFast_words:
    // rest: one word at a time
    cmp r1, r9
    stmltia r1!, {r0}
    blt MIi_CpuClearFast_words
    // done
    ldmfd sp!, {r4, r5, r6, r7, r8, r9}
    bx lr
    .size MIi_CpuClearFast, . - MIi_CpuClearFast

// Copies r2 bytes from r0 to r1, 32 bytes at a time, then the rest a word at a time.
    .global MIi_CpuCopyFast
    .type MIi_CpuCopyFast, @function
MIi_CpuCopyFast:
    // save the registers the blocks go through
    stmfd sp!, {r4, r5, r6, r7, r8, r9, sl}
    // sl = end of the output; ip = end of the whole 32-byte blocks
    add sl, r1, r2
    mov ip, r2, lsr #5
    add ip, r1, ip, lsl #5
MIi_CpuCopyFast_blocks:
    // whole blocks: eight words at a time
    cmp r1, ip
    ldmltia r0!, {r2, r3, r4, r5, r6, r7, r8, r9}
    stmltia r1!, {r2, r3, r4, r5, r6, r7, r8, r9}
    blt MIi_CpuCopyFast_blocks
MIi_CpuCopyFast_words:
    // rest: one word at a time
    cmp r1, sl
    ldmltia r0!, {r2}
    stmltia r1!, {r2}
    blt MIi_CpuCopyFast_words
    // done
    ldmfd sp!, {r4, r5, r6, r7, r8, r9, sl}
    bx lr
    .size MIi_CpuCopyFast, . - MIi_CpuCopyFast

// Copies 32 bytes (8 words) from r0 to r1.
    .global MI_Copy32B
    .type MI_Copy32B, @function
MI_Copy32B:
    // words 0 to 2
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 3 to 5
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 6 and 7
    ldmia r0!, {r2, r3}
    stmia r1!, {r2, r3}
    bx lr
    .size MI_Copy32B, . - MI_Copy32B

// Copies 36 bytes (9 words) from r0 to r1.
    .global MI_Copy36B
    .type MI_Copy36B, @function
MI_Copy36B:
    // words 0 to 2
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 3 to 5
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 6 to 8
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    bx lr
    .size MI_Copy36B, . - MI_Copy36B

// Copies 48 bytes (12 words) from r0 to r1.
    .global MI_Copy48B
    .type MI_Copy48B, @function
MI_Copy48B:
    // words 0 to 2
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 3 to 5
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 6 to 8
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 9 to 11
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    bx lr
    .size MI_Copy48B, . - MI_Copy48B

// Copies 64 bytes (16 words) from r0 to r1.
    .global MI_Copy64B
    .type MI_Copy64B, @function
MI_Copy64B:
    // words 0 to 2
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 3 to 5
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 6 to 8
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 9 to 11
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // words 12 to 15
    ldmia r0, {r0, r2, r3, ip}
    stmia r1!, {r0, r2, r3, ip}
    bx lr
    .size MI_Copy64B, . - MI_Copy64B
