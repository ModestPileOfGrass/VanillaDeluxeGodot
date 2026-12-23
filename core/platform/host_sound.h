// Sound of an online game. The game runs steps with guessed buttons and runs them again when the real ones arrive, so its
// own sound would jump, start effects twice or cut them off. Here a second copy of the sound driver plays what is heard.
// It never goes back. It gets the commands of the game's steps:
//   sounds of the own player      at once
//   everything else and music     when the step is final. That is as much later as the partner's buttons need
// After a correction a sound that was already started is found again and not started twice. One that turns out not to have
// happened plays to its end. One that was missed starts late.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

void sound_levels(int music, int effects);  // 0..10 each, for both drivers. 10 = as the game has it
void sound_show_start(void);             // takes over what sounds now. Call when the game stands at a certain step
void sound_show_stop(void);
void sound_show_own(int player);         // 0, 1: who is at this PC
void sound_log_begin(uint32_t step);     // around every hw_step, also when it runs again
void sound_log_end(void);
// The next step that is heard. final: newest step that cannot change any more. Returns sound frames.
int sound_show(uint32_t step, uint32_t final, int16_t *stereo, int max_frames);

typedef struct SoundShowStats { uint32_t started, waited, kept, late, unreal; } SoundShowStats;
void sound_show_stats(SoundShowStats *out);
// For tests: called when a sound starts to be heard. key: which sound, owner: 0 nobody, 1 + player
extern void (*sound_show_heard)(uint32_t step, uint32_t from_step, uint32_t key, int owner);
extern void (*sound_show_ended)(uint32_t step, uint32_t from_step, uint32_t key, int by_command);

#ifdef __cplusplus
}
#endif
