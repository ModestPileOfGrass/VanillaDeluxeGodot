// Plays a 440 Hz square wave on the game's emulated DS sound chip and takes it out the way the Mac host will.
// clang++ --target=wasm32-wasi -O2 -fno-exceptions -nostdlib++ -Icore/hw core/hw/snd_spu.cpp core/hw/snd_host_wasm.cpp tools/wasm_audio_test.cpp -o audio_test.wasm && wasmtime audio_test.wasm
#include <stdio.h>
#include "snd_internal.h"

int snd_muted = 0;  // normally in snd.cpp, which this test leaves out
extern "C" int16_t *snd_host_buffer(void);
extern "C" int snd_host_take(int);
int main() {
    spu_reset();
    spu_set_timer(8, 0x10000 - 16756991 / (440 * 8));  // a square wave has 8 samples per period
    spu_set_cnt(8, SPU_BUSY | 3u << 29 | 3u << 24 | 64u << 16 | 127);  // PSG, half duty, centre, full volume
    int frames = 0, rises = 0, peak = 0, last = 0;
    for (int step = 0; step < 600; step++) {  // 10 seconds at 60 steps
        spu_run(16756991 / 60);
        const int n = snd_host_take(-1);
        for (int i = 0; i < n; i++) {
            const int v = snd_host_buffer()[i * 2];
            rises += last <= 0 && v > 0;
            if (v > peak) peak = v;
            last = v;
        }
        frames += n;
    }
    const double seconds = frames / 32728.5;
    printf("%d frames, %.2f s, tone %.1f Hz, peak %d\n", frames, seconds, rises / seconds, peak);
    return !(peak > 0);
}
