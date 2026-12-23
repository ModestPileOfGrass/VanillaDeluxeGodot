// Private to core/hw/snd*.cpp and core/tests/snd_test.cpp. Everything else uses hw.h.
//
// snd_spu.cpp  the 16 channel sound hardware: registers, channel timers, sample fetch, mixer, capture
// snd.cpp      the driver that ran on the second CPU: commands, sequences, instruments, envelopes, alarms
#pragma once
#include "hw.h"

// All times are in cycles of the channel timers: 33.513982 MHz / 2 = 16.756991 MHz.
enum {
    SPU_FRAME_CYCLES = 512,       // one output frame (1024 bus cycles, so the exact rate is 32728.498 Hz)
    SND_OS_TICK_CYCLES = 32,      // one operating system tick (64 bus cycles), the unit of alarms
    SND_TICK_CYCLES = 32 * 2728,  // one driver step (64 * 2728 bus cycles, 191.956 per second, 170.5 output frames)
};
#define SND_BUS_PER_FRAME (355u * 6u * 263u)  // bus cycles in one picture (59.8261 per second)
#define SND_BUS_PER_TICK (64u * 2728u)

#define SPU_BUSY 0x80000000u
#define SPU_HOLD 0x00008000u

// The registers of one channel (0x04000400 + 16 * channel on the second CPU). sad is a PC pointer.
struct SpuRegs {
    uint32_t cnt, sad;
    uint16_t tmr, pnt;
    uint32_t len;
};

// The game's own driver reads what the game gave it. The second driver of an online game (core/platform/host_sound.cpp) is a
// few steps behind the game, so what it plays may have been freed and used for something else: it looks before it reads.
#ifndef SND_READABLE
#define SND_READABLE(address, size) true
#define SND_SECOND 0
#endif

void spu_reset(void);
void spu_run(uint32_t cycles);             // lets the hardware run; output goes to the queue that snd_mix empties
const SpuRegs *spu_regs(int ch);
bool spu_busy_after(int ch, uint32_t cycles);  // would the busy bit still be set that much later?
void spu_set_cnt(int ch, uint32_t value);  // busy bit 0 -> 1 starts the channel, 1 -> 0 stops it
void spu_set_timer(int ch, uint16_t reload);
void spu_set_kind(int ch, int kind);       // index in snd_gain
void spu_set_source(int ch, uint32_t address, uint16_t loopStart, uint32_t length);
void spu_set_output(int left, int right, int ch1NotToMixer, int ch3NotToMixer);
void spu_set_master_volume(int volume);
void spu_capture_setup(int unit, uint8_t cnt, uint32_t address, uint16_t words);
void spu_capture_start(uint32_t mask);
void spu_capture_stop(int unit);
int spu_capture_busy(int unit);
// For the game's output effect, see snd_spu.cpp. snd_direct belongs to the host, the pointer to the platform.
extern int snd_output_10bit;               // 1 = the coarse 10 bit steps of the console's output, 0 = full precision

// For a second copy of the driver that plays what an online game lets hear (core/platform/host_sound.cpp).
void spu_always_effect(int on);            // the mixer goes through the output effect whatever the game has set up
int spu_copy_state(void *out);             // what sounds now. Both return the size
int spu_take_state(const void *in);
enum { SND_STATE_SIZE = 16384 };
void snd_copy_state(void *out);
void snd_take_state(const void *in);

// Test only, to line up with a recording of the original: the random number and the bus cycles that have gone by since
// the last step when the next picture begins.
void snd_set_start(uint32_t random, uint32_t cyclesSinceStep);

// Test only: the driver's state in the layout of the original, pointers replaced by numbers, so that it can be
// compared byte for byte with the original driver's memory.
enum { SND_DUMP_SIZE = 16 * 16 + 16 * 0x54 + 16 * 0x24 + 32 * 0x40 + 8 };
void snd_dump_state(uint8_t out[SND_DUMP_SIZE]);
