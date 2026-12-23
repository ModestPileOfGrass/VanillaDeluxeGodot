    .text
    .arm

// Waits r0 / 4 + 1 turns of an empty loop.
    .global OS_SpinWait
    .type OS_SpinWait, @function
OS_SpinWait:
OS_SpinWait_loop:
    // count down by 4 until the subtraction borrows
    subs r0, r0, #4
    bcs OS_SpinWait_loop
    bx lr
    .size OS_SpinWait, . - OS_SpinWait
