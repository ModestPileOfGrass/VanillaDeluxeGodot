    .text
    .extern rtcWork
    .arm

// Waits while the word at rtcWork is 1.
    .global RtcWaitBusy
    .type RtcWaitBusy, @function
RtcWaitBusy:
    // ip = its address
    ldr ip, func_0206d6dc_word
func_0206d6dc_loop:
    // read it again as long as it is 1
    ldr r0, [ip]
    cmp r0, #1
    beq func_0206d6dc_loop
    // done
    bx lr
func_0206d6dc_word:
    // the word watched
    .word rtcWork
    .size RtcWaitBusy, . - RtcWaitBusy
