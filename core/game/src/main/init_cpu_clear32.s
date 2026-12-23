    .text
    .arm

// Fills r2 bytes at r1 with the word r0, a word at a time.
    .global INITi_CpuClear32
    .type INITi_CpuClear32, @function
INITi_CpuClear32:
    // ip = end address
    add ip, r1, r2
INITi_CpuClear32_loop:
    // below the end: store the word, step 4 bytes, go round
    cmp r1, ip
    stmltia r1!, {r0}
    blt INITi_CpuClear32_loop
    bx lr
    .size INITi_CpuClear32, . - INITi_CpuClear32
