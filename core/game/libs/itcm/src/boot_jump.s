    .text
    .extern gWordBase
    .extern OSi_CpuClear32

    .arm

// Disables interrupts, waits on the register at OSi_DoBoot_reg, clears two blocks, then loads r0 to sl from
// memory and jumps to an address read through OSi_DoBoot_target_base.
    .global OSi_DoBoot
    .type OSi_DoBoot, @function
OSi_DoBoot:
    // write the register base address to IME: bit 0 is 0, interrupts off
    mov ip, #67108864
    str ip, [ip, #520]
    // r1 = the last word of the gWordBase block: clear it
    ldr r1, OSi_DoBoot_base
    add r1, r1, #16320
    add r1, r1, #60
    mov r0, #0
    str r0, [r1]
    // r1 = the register waited on
    ldr r1, OSi_DoBoot_reg
OSi_DoBoot_wait_for_1:
    // wait until the low 4 bits read are 1
    ldrh r0, [r1]
    and r0, r0, #15
    cmp r0, #1
    bne OSi_DoBoot_wait_for_1
    // write 0x100 (the 1 in bits 8 to 11)
    mov r0, #256
    strh r0, [r1]
    // clear 0x80 bytes at the first block, keeping one word of it (OSi_DoBoot_kept)
    mov r0, #0
    ldr r3, OSi_DoBoot_kept
    ldr r4, [r3]
    ldr r1, OSi_DoBoot_block_a
    mov r2, #128
    bl OSi_CpuClear32
    str r4, [r3]
    // clear 0x80 bytes at the second block
    ldr r1, OSi_DoBoot_block_b
    mov r2, #128
    bl OSi_CpuClear32
    // wait until the low 4 bits read are no longer 1
    ldr r1, OSi_DoBoot_reg
OSi_DoBoot_wait_while_1:
    ldrh r0, [r1]
    and r0, r0, #15
    cmp r0, #1
    beq OSi_DoBoot_wait_while_1
    // write 0
    mov r0, #0
    strh r0, [r1]
    // ip = lr = the address to jump to
    ldr r3, OSi_DoBoot_target_base
    ldr ip, [r3, #36]
    mov lr, ip
    // r0 to sl = the cleared second block: all zero
    ldr fp, OSi_DoBoot_block_b
    ldmia fp, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, sl}
    // fp = 0; jump
    mov fp, #0
    bx ip
OSi_DoBoot_base:
    .word gWordBase
OSi_DoBoot_reg:
    .word 0x04000180
OSi_DoBoot_kept:
    .word 0x027ffd9c
OSi_DoBoot_block_a:
    .word 0x027ffd80
OSi_DoBoot_block_b:
    .word 0x027fff80
OSi_DoBoot_target_base:
    .word 0x027ffe00
    .size OSi_DoBoot, . - OSi_DoBoot
