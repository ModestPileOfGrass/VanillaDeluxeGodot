    .text
    .extern CP_SaveContext
    .extern CPi_RestoreContext
    .extern gWordBase
    .extern OSi_IrqThreadQueue
    .extern OSi_ThreadInfo
    .arm

// IRQ dispatch: when IME is on and IE & IF has a bit set, takes the lowest set bit, acknowledges it in IF, and jumps to
// its handler in the table at gWordBase (one word per bit) with lr = OS_IrqHandler_ThreadSwitch, which runs when
// the handler returns.
    .global OS_IrqHandler
    .type OS_IrqHandler, @function
OS_IrqHandler:
    stmfd sp!, {lr}
    // ip = the IE register
    mov ip, #67108864
    add ip, ip, #528
    // IME off: return
    ldr r1, [ip, #-8]
    cmp r1, #0
    ldmeqfd sp!, {pc}
    // r1 = IE & IF: enabled and pending; none: return
    ldmia ip, {r1, r2}
    ands r1, r1, r2
    ldmeqfd sp!, {pc}
    // r3 = 0x80000000, shifted right by r0 to make bit (31 - r0)
    mov r3, #-2147483648
func_01ffd5e4_find_lowest_bit:
    // clear the highest set bit until none is left; r0 = clz of the last one cleared, the lowest
    clz r0, r1
    bics r1, r1, r3, lsr r0
    bne func_01ffd5e4_find_lowest_bit
    // acknowledge it: write that bit to IF
    mov r1, r3, lsr r0
    str r1, [ip, #4]
    // r0 = the bit number (31 - clz)
    rsbs r0, r0, #31
    // r0 = the handler for that bit from the table
    ldr r1, func_01ffd5e4_handler_table
    ldr r0, [r1, r0, lsl #2]
    // the handler returns into OS_IrqHandler_ThreadSwitch
    ldr lr, func_01ffd5e4_after_handler
    bx r0
func_01ffd5e4_handler_table:
    // the IRQ handler table, one word per IE bit
    .word gWordBase
func_01ffd5e4_after_handler:
    // runs when the handler returns
    .word OS_IrqHandler_ThreadSwitch
    .size OS_IrqHandler, . - OS_IrqHandler

// Runs when an IRQ handler returns: sets the state of the entries queued at OSi_IrqThreadQueue to 1; when the flag (the
// u16 at OSi_ThreadInfo) is set, switches to the first entry with state 1 of the list if it is not the current one,
// saving the old entry's context and loading the new one's so the IRQ return resumes the new one. Returns by popping
// OS_IrqHandler's saved lr.
    .global OS_IrqHandler_ThreadSwitch
    .type OS_IrqHandler_ThreadSwitch, @function
OS_IrqHandler_ThreadSwitch:
    // r2 = 1 (the state to set), r3 = 0
    mov r2, #1
    mov r3, #0
    // ip = the first entry of the queue at OSi_IrqThreadQueue; empty: skip
    ldr ip, func_01ffd63c_wait_queue
    ldr ip, [ip]
    cmp ip, #0
    beq func_01ffd63c_check_reschedule
func_01ffd63c_wake_thread:
    // set its state to 1, clear two words, take the next entry and clear its link
    str r2, [ip, #100]
    str r3, [ip, #120]
    str r3, [ip, #124]
    ldr r0, [ip, #128]
    str r3, [ip, #128]
    mov ip, r0
    cmp ip, #0
    bne func_01ffd63c_wake_thread
    // empty the queue (head and tail)
    ldr ip, func_01ffd63c_wait_queue
    str r3, [ip]
    str r3, [ip, #4]
    // set the flag
    ldr ip, func_01ffd63c_thread_info
    mov r1, #1
    strh r1, [ip]
func_01ffd63c_check_reschedule:
    // flag clear: return to the caller of OS_IrqHandler
    ldr ip, func_01ffd63c_thread_info
    ldrh r1, [ip]
    cmp r1, #0
    ldreq pc, [sp], #4
    // clear the flag
    mov r1, #0
    strh r1, [ip]
    // IRQ mode with IRQ and FIQ off (0xd2)
    mov r3, #210
    msr cpsr_c, r3
    // r1 = the first entry of the list
    add r2, ip, #8
    ldr r1, [r2]
func_01ffd63c_find_ready_thread:
    // stop at the end of the list or at an entry whose state is 1; else the next
    cmp r1, #0
    ldrneh r0, [r1, #100]
    cmpne r0, #1
    ldrne r1, [r1, #104]
    bne func_01ffd63c_find_ready_thread
    // found one: switch to it unless it is the current entry
    cmp r1, #0
    bne func_01ffd63c_found_ready_thread
func_01ffd63c_no_switch:
    // no switch: IRQ mode with IRQ off (0x92), return to the caller of OS_IrqHandler
    mov r3, #146
    msr cpsr_c, r3
    ldr pc, [sp], #4
func_01ffd63c_found_ready_thread:
    // r0 = the current entry; the same entry: no switch
    ldr r0, [ip, #4]
    cmp r1, r0
    beq func_01ffd63c_no_switch
    // callback set: call it with (current, new), keeping r0, r1 and ip
    ldr r3, [ip, #12]
    cmp r3, #0
    beq func_01ffd63c_switch_thread
    stmfd sp!, {r0, r1, ip}
    mov lr, pc
    bx r3
    ldmfd sp!, {r0, r1, ip}
func_01ffd63c_switch_thread:
    // the new entry becomes the current one
    str r1, [ip, #4]
    // the old entry's first word = the interrupted cpsr (spsr)
    mrs r2, spsr
    str r2, [r0, #0]!
    // pass the end of the old entry's context to CP_SaveContext
    stmfd sp!, {r0, r1}
    add r0, r0, #0
    add r0, r0, #72
    ldr r1, func_01ffd63c_save_cp_context
    blx r1
    ldmfd sp!, {r0, r1}
    // the next two words = the interrupted r0, r1 from the IRQ stack (above OS_IrqHandler's saved lr)
    ldmib sp!, {r2, r3}
    stmib r0!, {r2, r3}
    // r2, r3, r12 and the return address from the IRQ stack; then r2-r14 (sp, lr of the user/system bank)
    ldmib sp!, {r2, r3, ip, lr}
    stmib r0!, {r2, r3, r4, r5, r6, r7, r8, r9, sl, fp, ip, sp, lr}^
    // the return address (the interrupted pc + 4)
    stmib r0!, {lr}
    // the supervisor sp (supervisor mode, IRQ and FIQ off: 0xd3)
    mov r3, #211
    msr cpsr_c, r3
    stmib r0!, {sp}
    // pass the end of the new entry's context to CPi_RestoreContext
    stmfd sp!, {r1}
    add r0, r1, #0
    add r0, r0, #72
    ldr r1, func_01ffd63c_restore_cp_context
    blx r1
    ldmfd sp!, {r1}
    // supervisor sp from the new entry
    ldr sp, [r1, #68]
    // back to IRQ mode with IRQ and FIQ off (0xd2)
    mov r3, #210
    msr cpsr_c, r3
    // spsr = the new entry's cpsr; lr = its pc + 4
    ldr r2, [r1, #0]!
    msr spsr_fc, r2
    ldr lr, [r1, #64]
    // r0-r14 of the user/system bank from the new entry
    ldmib r1!, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, sl, fp, ip, sp, lr}^
    // no-op after the banked ldm
    mov r0, r0
    // rewrite the IRQ stack frame with the new r0-r3, r12 and return address, then pop OS_IrqHandler's saved lr
    stmda sp!, {r0, r1, r2, r3, ip, lr}
    ldmfd sp!, {pc}
func_01ffd63c_wait_queue:
    // the queue of entries set here: head, tail
    .word OSi_IrqThreadQueue
func_01ffd63c_thread_info:
    // the flag, the current entry, the entry list, the callback
    .word OSi_ThreadInfo
func_01ffd63c_save_cp_context:
    // the function called on the end of a context
    .word CP_SaveContext
func_01ffd63c_restore_cp_context:
    // the function called on the end of a context
    .word CPi_RestoreContext
    .size OS_IrqHandler_ThreadSwitch, . - OS_IrqHandler_ThreadSwitch
