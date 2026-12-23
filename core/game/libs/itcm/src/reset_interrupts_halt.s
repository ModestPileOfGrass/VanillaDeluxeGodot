    .text
    .arm

// Disables IRQ (sets cpsr bit 7) and returns the old IRQ-disable bit (0x80 or 0).
    .global OS_DisableInterrupts
    .type OS_DisableInterrupts, @function
OS_DisableInterrupts:
    // cpsr |= 0x80 (IRQ disabled)
    mrs r0, cpsr
    orr r1, r0, #128
    msr cpsr_c, r1
    // return the old IRQ bit
    and r0, r0, #128
    bx lr
    .size OS_DisableInterrupts, . - OS_DisableInterrupts

// Disables IRQ and FIQ (sets cpsr bits 6 and 7) and returns the old bits (cpsr & 0xc0).
    .global OS_DisableInterrupts_IrqAndFiq
    .type OS_DisableInterrupts_IrqAndFiq, @function
OS_DisableInterrupts_IrqAndFiq:
    // cpsr |= 0xc0 (IRQ and FIQ disabled)
    mrs r0, cpsr
    orr r1, r0, #192
    msr cpsr_c, r1
    // return the old IRQ and FIQ bits
    and r0, r0, #192
    bx lr
    .size OS_DisableInterrupts_IrqAndFiq, . - OS_DisableInterrupts_IrqAndFiq

// Enables IRQ (clears cpsr bit 7) and returns the old IRQ-disable bit (0x80 or 0).
    .global OS_EnableInterrupts
    .type OS_EnableInterrupts, @function
OS_EnableInterrupts:
    // cpsr &= ~0x80 (IRQ enabled)
    mrs r0, cpsr
    bic r1, r0, #128
    msr cpsr_c, r1
    // return the old IRQ bit
    and r0, r0, #128
    bx lr
    .size OS_EnableInterrupts, . - OS_EnableInterrupts

// Enables IRQ and FIQ (clears cpsr bits 6 and 7) and returns the old bits (cpsr & 0xc0).
    .global EnableIrqAndFiq
    .type EnableIrqAndFiq, @function
EnableIrqAndFiq:
    // cpsr &= ~0xc0 (IRQ and FIQ enabled)
    mrs r0, cpsr
    bic r1, r0, #192
    msr cpsr_c, r1
    // return the old IRQ and FIQ bits
    and r0, r0, #192
    bx lr
    .size EnableIrqAndFiq, . - EnableIrqAndFiq
