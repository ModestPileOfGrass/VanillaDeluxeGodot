// WebAssembly: how the native host gets the sound. After each hw_step it calls
//   snd_host_take(most)   returns the number of stereo frames written to snd_host_buffer() (int16 pairs, 32728.5 Hz)
// The host turns them into floats (/ 32768) for core_audio.gd's take_audio(), which already handles rate and buffering.
#ifdef __wasm__
#include "hw.h"

enum { MOST = 8192 };  // the whole queue of snd_spu.cpp
static int16_t sOut[MOST * 2];

extern "C" __attribute__((export_name("snd_host_buffer"))) int16_t *snd_host_buffer(void) { return sOut; }

extern "C" __attribute__((export_name("snd_host_take"))) int snd_host_take(int most) {
    int n = snd_ready();
    if (most >= 0 && n > most) n = most;
    if (n > MOST) n = MOST;
    if (n > 0) snd_mix(sOut, n);
    return n;
}
#endif
