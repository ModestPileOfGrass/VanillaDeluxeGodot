// Runs the linked core module without a ROM. A real ROM is needed to exercise a game boot.
#include <stdint.h>
#include <stdio.h>

extern "C" int hw_boot(const uint8_t *rom, uint32_t rom_size);
extern "C" void hw_step(uint32_t pad_bits, int touch_x, int touch_y);
extern "C" int game_is_booted(void);

int main() {
    hw_step(0, -1, -1);  // exercises the Asyncify host entry before a game is booted
    const int error = hw_boot(nullptr, 0);
    hw_step(0, -1, -1);
    if (error != 1 || game_is_booted()) {
        printf("unexpected invalid-ROM result: %d, booted=%d\n", error, game_is_booted());
        return 1;
    }
    puts("WASI core module ran; invalid-ROM boot was rejected; hw_step returned through Asyncify");
    return 0;
}
