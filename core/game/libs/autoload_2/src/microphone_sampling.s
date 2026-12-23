    .text
    .extern micWork
    .arm

// Waits while the word at micWork is 1.
    .global MicWaitBusy
    .type MicWaitBusy, @function
MicWaitBusy:
    // ip = its address
    ldr ip, func_0206c4c0_word
func_0206c4c0_loop:
    // read it again as long as it is 1
    ldr r0, [ip]
    cmp r0, #1
    beq func_0206c4c0_loop
    // done
    bx lr
func_0206c4c0_word:
    // the word watched
    .word micWork
    .size MicWaitBusy, . - MicWaitBusy
