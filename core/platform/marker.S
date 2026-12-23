// Marks where an overlay's data begins or ends in the program. build.py links one pair around each overlay.
#define CAT2(a, b, c) a##b##c
#define CAT(a, b, c) CAT2(a, b, c)
#ifdef MARK_BEGIN
#define NAME(part) CAT(_hw_begin_, part, GROUP)
#else
#define NAME(part) CAT(_hw_end_, part, GROUP)
#endif
    .section .data,"dw"
    .p2align 5
    .globl NAME(data_)
NAME(data_):
    .long 0
    .p2align 5
    .section .bss,"bw"
    .p2align 5
    .globl NAME(bss_)
NAME(bss_):
    .long 0
    .p2align 5
    .section .ctors,"dw"
    .globl NAME(ctors_)
NAME(ctors_):
    .long 0
