    .section .rodata
    .balign 4

// Three .rodata blocks the code reads whole, included with .incbin: the repository holds none of their bytes.
    .global gMenuCommonArchiveMemory
gMenuCommonArchiveMemory:
    .incbin "extract/usa/arm9/arm9.bin", 0x26ce0, 0xb99c
    .global gMessageCommonArchiveMemory
gMessageCommonArchiveMemory:
    .incbin "extract/usa/arm9/arm9.bin", 0x3267c, 0x4dd4
    .global gSoundArchiveMemory
gSoundArchiveMemory:
    .incbin "extract/usa/arm9/arm9.bin", 0x37450, 0x1d20
