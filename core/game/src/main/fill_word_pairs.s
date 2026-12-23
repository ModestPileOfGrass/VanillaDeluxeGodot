    .text
    .arm

// Fills r3 bytes at r2 with the words r0 and r1 in turn, 32 bytes at a time, then the rest 8 bytes at a time.
    .global FillWordPairs
    .type FillWordPairs, @function
FillWordPairs:
    // save the registers that hold the copies of the pair
    stmfd sp!, {r4, r5, r6, r7, r8, lr}
    // lr = end; ip = end of the whole 32-byte blocks
    add lr, r2, r3
    mov ip, r3, lsr #5
    add ip, r2, ip, lsl #5
    // four copies of the pair: r0/r1, r3/r4, r5/r6, r7/r8
    mov r3, r0
    mov r4, r1
    mov r5, r0
    mov r6, r1
    mov r7, r0
    mov r8, r1
FillWordPairs_blocks:
    // whole blocks: four pairs at a time
    cmp r2, ip
    stmltia r2!, {r0, r1, r3, r4, r5, r6, r7, r8}
    blt FillWordPairs_blocks
FillWordPairs_pairs:
    // rest: one pair at a time
    cmp r2, lr
    stmltia r2!, {r0, r1}
    blt FillWordPairs_pairs
    // done
    ldmfd sp!, {r4, r5, r6, r7, r8, pc}
    .size FillWordPairs, . - FillWordPairs
