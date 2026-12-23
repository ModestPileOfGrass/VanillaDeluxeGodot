    .text
    .global data_02000000
    .type data_02000000, @object
data_02000000:
    .incbin "extract/usa/arm9/arm9.bin", 0x0, 0x74
    .size data_02000000, . - data_02000000
    .thumb

// BIOS Huffman decompression with the input read through callbacks (r0 source, r1 destination, r2 passed through, r3
//   the callback table).
    .global SVC_UncompressHuffmanFromDevice
    .type SVC_UncompressHuffmanFromDevice, @function
SVC_UncompressHuffmanFromDevice:
    // BIOS call 0x13: Huffman decompression, input through callbacks
    swi 19
    bx lr
    .size SVC_UncompressHuffmanFromDevice, . - SVC_UncompressHuffmanFromDevice
    .global data_02000078
    .type data_02000078, @object
data_02000078:
    .incbin "extract/usa/arm9/arm9.bin", 0x78, 0x6a
    .size data_02000078, . - data_02000078

// BIOS LZ77 decompression from memory r0 to r1, written 8 bits at a time.
    .global SVC_UncompressLZ8
    .type SVC_UncompressLZ8, @function
SVC_UncompressLZ8:
    // BIOS call 0x11: LZ77 decompression, 8-bit writes
    swi 17
    bx lr
    .size SVC_UncompressLZ8, . - SVC_UncompressLZ8
    .global data_020000e6
    .type data_020000e6, @object
data_020000e6:
    .incbin "extract/usa/arm9/arm9.bin", 0xe6, 0x6e
    .size data_020000e6, . - data_020000e6

// BIOS check for debugger hardware: returns nonzero in r0 when running on it.
    .global SVC_IsMmemExpanded
    .type SVC_IsMmemExpanded, @function
SVC_IsMmemExpanded:
    // BIOS call 0x0f: is a debugger present
    swi 15
    bx lr
    .size SVC_IsMmemExpanded, . - SVC_IsMmemExpanded
    .global data_02000158
    .type data_02000158, @object
data_02000158:
    .incbin "extract/usa/arm9/arm9.bin", 0x158, 0x64
    .size data_02000158, . - data_02000158

// Waits in the BIOS until the next VBlank interrupt (r2 = 0 for the call).
    .global SVC_WaitVBlankIntr
    .type SVC_WaitVBlankIntr, @function
SVC_WaitVBlankIntr:
    // r2 = 0 for the BIOS call
    mov r2, #0
    // BIOS call 0x05: wait for VBlank
    swi 5
    bx lr
    .size SVC_WaitVBlankIntr, . - SVC_WaitVBlankIntr
    .global data_020001c2
    .type data_020001c2, @object
data_020001c2:
    .incbin "extract/usa/arm9/arm9.bin", 0x1c2, 0x74
    .size data_020001c2, . - data_020001c2

// BIOS signed divide r0 / r1, returning the remainder.
    .global SVC_DivRem
    .type SVC_DivRem, @function
SVC_DivRem:
    // BIOS call 0x09: r0 = quotient, r1 = remainder
    swi 9
    // return the remainder
    add r0, r1, #0
    bx lr
    .size SVC_DivRem, . - SVC_DivRem
    .global data_0200023c
    .type data_0200023c, @object
data_0200023c:
    .incbin "extract/usa/arm9/arm9.bin", 0x23c, 0x6e
    .size data_0200023c, . - data_0200023c

// BIOS copy or fill in 32-byte blocks: r0 source, r1 destination, r2 word count and mode (bit 24: fill with the word
//   at r0).
    .global SVC_CpuSetFast
    .type SVC_CpuSetFast, @function
SVC_CpuSetFast:
    // BIOS call 0x0c: fast copy/fill
    swi 12
    bx lr
    .size SVC_CpuSetFast, . - SVC_CpuSetFast
    .global data_020002ae
    .type data_020002ae, @object
data_020002ae:
    .incbin "extract/usa/arm9/arm9.bin", 0x2ae, 0x50
    .size data_020002ae, . - data_020002ae

// BIOS CRC-16: r0 initial value, r1 data, r2 length in bytes; returns the CRC in r0.
    .global SVC_GetCRC16
    .type SVC_GetCRC16, @function
SVC_GetCRC16:
    // BIOS call 0x0e: CRC-16
    swi 14
    bx lr
    .size SVC_GetCRC16, . - SVC_GetCRC16
    .global data_02000302
    .type data_02000302, @object
data_02000302:
    .incbin "extract/usa/arm9/arm9.bin", 0x302, 0x7e
    .size data_02000302, . - data_02000302

// Halts the CPU in the BIOS until an interrupt arrives.
    .global SVC_Halt
    .type SVC_Halt, @function
SVC_Halt:
    // BIOS call 0x06: halt
    swi 6
    bx lr
    .size SVC_Halt, . - SVC_Halt
    .global data_02000384
    .type data_02000384, @object
data_02000384:
    .incbin "extract/usa/arm9/arm9.bin", 0x384, 0x58
    .size data_02000384, . - data_02000384

// BIOS signed divide r0 / r1: quotient in r0, remainder in r1.
    .global SVC_Div
    .type SVC_Div, @function
SVC_Div:
    // BIOS call 0x09: r0 = quotient, r1 = remainder
    swi 9
    bx lr
    .size SVC_Div, . - SVC_Div
    .global data_020003e0
    .type data_020003e0, @object
data_020003e0:
    .incbin "extract/usa/arm9/arm9.bin", 0x3e0, 0x56
    .size data_020003e0, . - data_020003e0

// BIOS copy or fill: r0 source, r1 destination, r2 count and mode (bit 24: fill, bit 26: 32-bit units, else 16-bit).
    .global SVC_CpuSet
    .type SVC_CpuSet, @function
SVC_CpuSet:
    // BIOS call 0x0b: copy/fill
    swi 11
    bx lr
    .size SVC_CpuSet, . - SVC_CpuSet
    .global data_0200043a
    .type data_0200043a, @object
data_0200043a:
    .incbin "extract/usa/arm9/arm9.bin", 0x43a, 0x72
    .size data_0200043a, . - data_0200043a

// BIOS run-length decompression with the input read through callbacks (r0 source, r1 destination, r2 callback
//   argument, r3 the callback table), written 16 bits at a time.
    .global SVC_UncompressRL16FromDevice
    .type SVC_UncompressRL16FromDevice, @function
SVC_UncompressRL16FromDevice:
    // BIOS call 0x15: run-length decompression, input through callbacks, 16-bit writes
    swi 21
    bx lr
    .size SVC_UncompressRL16FromDevice, . - SVC_UncompressRL16FromDevice
    .global data_020004b0
    .type data_020004b0, @object
data_020004b0:
    .incbin "extract/usa/arm9/arm9.bin", 0x4b0, 0x78
    .size data_020004b0, . - data_020004b0

// Resets through the BIOS (does not return).
    .global SVC_SoftReset
    .type SVC_SoftReset, @function
SVC_SoftReset:
    // BIOS call 0x00: soft reset
    swi 0
    bx lr
    .size SVC_SoftReset, . - SVC_SoftReset
    .global data_0200052c
    .type data_0200052c, @object
data_0200052c:
    .incbin "extract/usa/arm9/arm9.bin", 0x52c, 0x54
    .size data_0200052c, . - data_0200052c

// BIOS run-length decompression from memory r0 to r1, written 8 bits at a time.
    .global SVC_UncompressRL8
    .type SVC_UncompressRL8, @function
SVC_UncompressRL8:
    // BIOS call 0x14: run-length decompression, 8-bit writes
    swi 20
    bx lr
    .size SVC_UncompressRL8, . - SVC_UncompressRL8
    .global data_02000584
    .type data_02000584, @object
data_02000584:
    .incbin "extract/usa/arm9/arm9.bin", 0x584, 0x62
    .size data_02000584, . - data_02000584

// BIOS integer square root of r0, result in r0.
    .global SVC_Sqrt
    .type SVC_Sqrt, @function
SVC_Sqrt:
    // BIOS call 0x0d: square root
    swi 13
    bx lr
    .size SVC_Sqrt, . - SVC_Sqrt
    .global data_020005ea
    .type data_020005ea, @object
data_020005ea:
    .incbin "extract/usa/arm9/arm9.bin", 0x5ea, 0x62
    .size data_020005ea, . - data_020005ea

// BIOS bit unpacking: r0 source, r1 destination, r2 the unpack parameters (source length, source and destination bit
//   widths, offset).
    .global SVC_UnpackBits
    .type SVC_UnpackBits, @function
SVC_UnpackBits:
    // BIOS call 0x10: bit unpack
    swi 16
    bx lr
    .size SVC_UnpackBits, . - SVC_UnpackBits
    .global data_02000650
    .type data_02000650, @object
data_02000650:
    .incbin "extract/usa/arm9/arm9.bin", 0x650, 0x7e
    .size data_02000650, . - data_02000650

// BIOS LZ77 decompression with the input read through callbacks (r0 source, r1 destination, r2 callback argument, r3
//   the callback table), written 16 bits at a time.
    .global SVC_UncompressLZ16FromDevice
    .type SVC_UncompressLZ16FromDevice, @function
SVC_UncompressLZ16FromDevice:
    // BIOS call 0x12: LZ77 decompression, input through callbacks, 16-bit writes
    swi 18
    bx lr
    .size SVC_UncompressLZ16FromDevice, . - SVC_UncompressLZ16FromDevice
    .global data_020006d2
    .type data_020006d2, @object
data_020006d2:
    .incbin "extract/usa/arm9/arm9.bin", 0x6d2, 0x66
    .size data_020006d2, . - data_020006d2

// Busy-waits in the BIOS for r0 loop iterations.
    .global SVC_WaitByLoop
    .type SVC_WaitByLoop, @function
SVC_WaitByLoop:
    // BIOS call 0x03: delay loop
    swi 3
    bx lr
    .size SVC_WaitByLoop, . - SVC_WaitByLoop
    .global data_0200073c
    .type data_0200073c, @object
data_0200073c:
    .incbin "extract/usa/arm9/arm9.bin", 0x73c, 0x66
    .size data_0200073c, . - data_0200073c

// Waits in the BIOS for an interrupt: r0 nonzero discards flags already set, r1 the interrupt flags to wait for.
    .global SVC_WaitIntr
    .type SVC_WaitIntr, @function
SVC_WaitIntr:
    // BIOS call 0x04: wait for interrupt
    swi 4
    bx lr
    .size SVC_WaitIntr, . - SVC_WaitIntr
    .global data_020007a6
    .type data_020007a6, @object
data_020007a6:
    .incbin "extract/usa/arm9/arm9.bin", 0x7a6, 0x5a
    .size data_020007a6, . - data_020007a6
