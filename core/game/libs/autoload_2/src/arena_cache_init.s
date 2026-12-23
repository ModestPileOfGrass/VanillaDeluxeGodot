    .text
    .arm

// Invalidates the whole data cache (CP15 c7, c6, 0) without writing it back.
    .global InvalidateEntireDataCache
    .type InvalidateEntireDataCache, @function
InvalidateEntireDataCache:
    // CP15 c7, c6, 0: invalidate the entire data cache (the value written is ignored)
    mov r0, #0
    mcr p15, 0, r0, c7, c6, 0
    bx lr
    .size InvalidateEntireDataCache, . - InvalidateEntireDataCache

// Writes back (cleans) the whole data cache line by line, by set and way (CP15 c7, c10, 2).
    .global DC_StoreAll
    .type DC_StoreAll, @function
DC_StoreAll:
    // r1 = the way in bits 30..31, from way 0
    mov r1, #0
func_02065c50_each_way:
    // r0 = the set index in bits 5..9 (32-byte lines), from set 0
    mov r0, #0
func_02065c50_each_set:
    // CP15 c7, c10, 2: clean the line of this set and way
    orr r2, r1, r0
    mcr p15, 0, r2, c7, c10, 2
    // next set, up to 1024 (32 sets of 32 bytes)
    add r0, r0, #32
    cmp r0, #1024
    blt func_02065c50_each_set
    // next way (0x40000000 per way); after way 3 it wraps to 0: done
    add r1, r1, #1073741824
    cmp r1, #0
    bne func_02065c50_each_way
    bx lr
    .size DC_StoreAll, . - DC_StoreAll

// Writes back and invalidates the whole data cache line by line, by set and way (CP15 c7, c14, 2), draining the write
//   buffer before each line.
    .global DC_FlushAll
    .type DC_FlushAll, @function
DC_FlushAll:
    // ip = 0: the value for the drain write buffer operation
    mov ip, #0
    // r1 = the way in bits 30..31, from way 0
    mov r1, #0
func_02065c7c_each_way:
    // r0 = the set index in bits 5..9 (32-byte lines), from set 0
    mov r0, #0
func_02065c7c_each_set:
    // CP15 c7, c10, 4: drain the write buffer; then c7, c14, 2: clean and invalidate the line of this set and way
    orr r2, r1, r0
    mcr p15, 0, ip, c7, c10, 4
    mcr p15, 0, r2, c7, c14, 2
    // next set, up to 1024 (32 sets of 32 bytes)
    add r0, r0, #32
    cmp r0, #1024
    blt func_02065c7c_each_set
    // next way (0x40000000 per way); after way 3 it wraps to 0: done
    add r1, r1, #1073741824
    cmp r1, #0
    bne func_02065c7c_each_way
    bx lr
    .size DC_FlushAll, . - DC_FlushAll

// Invalidates the data cache lines covering r1 bytes from address r0 (CP15 c7, c6, 1), without writing them back.
    .global DC_InvalidateRange
    .type DC_InvalidateRange, @function
DC_InvalidateRange:
    // r1 = end address; r0 = start rounded down to a 32-byte line
    add r1, r1, r0
    bic r0, r0, #31
DC_InvalidateRange_each_line:
    // CP15 c7, c6, 1: invalidate the data cache line holding address r0
    mcr p15, 0, r0, c7, c6, 1
    // next line until the end address
    add r0, r0, #32
    cmp r0, r1
    blt DC_InvalidateRange_each_line
    bx lr
    .size DC_InvalidateRange, . - DC_InvalidateRange

// Writes back (cleans) the data cache lines covering r1 bytes from address r0 (CP15 c7, c10, 1).
    .global DC_StoreRange
    .type DC_StoreRange, @function
DC_StoreRange:
    // r1 = end address; r0 = start rounded down to a 32-byte line
    add r1, r1, r0
    bic r0, r0, #31
DC_StoreRange_each_line:
    // CP15 c7, c10, 1: clean the data cache line holding address r0
    mcr p15, 0, r0, c7, c10, 1
    // next line until the end address
    add r0, r0, #32
    cmp r0, r1
    blt DC_StoreRange_each_line
    bx lr
    .size DC_StoreRange, . - DC_StoreRange

// Writes back and invalidates the data cache lines covering r1 bytes from address r0 (CP15 c7, c14, 1), draining the
//   write buffer before each line.
    .global DC_FlushRange
    .type DC_FlushRange, @function
DC_FlushRange:
    // ip = 0: the value for the drain write buffer operation
    mov ip, #0
    // r1 = end address; r0 = start rounded down to a 32-byte line
    add r1, r1, r0
    bic r0, r0, #31
DC_FlushRange_each_line:
    // CP15 c7, c10, 4: drain the write buffer; then c7, c14, 1: clean and invalidate the line holding address r0
    mcr p15, 0, ip, c7, c10, 4
    mcr p15, 0, r0, c7, c14, 1
    // next line until the end address
    add r0, r0, #32
    cmp r0, r1
    blt DC_FlushRange_each_line
    bx lr
    .size DC_FlushRange, . - DC_FlushRange

// Drains the write buffer (CP15 c7, c10, 4): waits until every buffered write has reached memory.
    .global DC_WaitWriteBufferEmpty
    .type DC_WaitWriteBufferEmpty, @function
DC_WaitWriteBufferEmpty:
    // CP15 c7, c10, 4: drain the write buffer (the value written is ignored)
    mov r0, #0
    mcr p15, 0, r0, c7, c10, 4
    bx lr
    .size DC_WaitWriteBufferEmpty, . - DC_WaitWriteBufferEmpty

// Invalidates the whole instruction cache (CP15 c7, c5, 0).
    .global IC_InvalidateAll
    .type IC_InvalidateAll, @function
IC_InvalidateAll:
    // CP15 c7, c5, 0: invalidate the entire instruction cache (the value written is ignored)
    mov r0, #0
    mcr p15, 0, r0, c7, c5, 0
    bx lr
    .size IC_InvalidateAll, . - IC_InvalidateAll

// Invalidates the instruction cache lines covering r1 bytes from address r0 (CP15 c7, c5, 1).
    .global IC_InvalidateRange
    .type IC_InvalidateRange, @function
IC_InvalidateRange:
    // r1 = end address; r0 = start rounded down to a 32-byte line
    add r1, r1, r0
    bic r0, r0, #31
IC_InvalidateRange_each_line:
    // CP15 c7, c5, 1: invalidate the instruction cache line holding address r0
    mcr p15, 0, r0, c7, c5, 1
    // next line until the end address
    add r0, r0, #32
    cmp r0, r1
    blt IC_InvalidateRange_each_line
    bx lr
    .size IC_InvalidateRange, . - IC_InvalidateRange
