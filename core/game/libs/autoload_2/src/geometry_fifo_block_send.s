    .text
    .arm

// Sends 48 bytes (12 words) from r0 to the one address r1.
    .global GX_SendFifo48B
    .type GX_SendFifo48B, @function
GX_SendFifo48B:
    // words 0 to 2
    ldmia r0!, {r2, r3, ip}
    stmia r1, {r2, r3, ip}
    // words 3 to 5
    ldmia r0!, {r2, r3, ip}
    stmia r1, {r2, r3, ip}
    // words 6 to 8
    ldmia r0!, {r2, r3, ip}
    stmia r1, {r2, r3, ip}
    // words 9 to 11
    ldmia r0!, {r2, r3, ip}
    stmia r1, {r2, r3, ip}
    bx lr
    .size GX_SendFifo48B, . - GX_SendFifo48B
