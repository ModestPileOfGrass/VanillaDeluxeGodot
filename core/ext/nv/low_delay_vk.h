// The Vulkan half of low_delay.cpp.
#pragma once
#include <stdint.h>
struct LowDelayReport;

bool vk_open(uint64_t device, uint64_t queue);
void vk_close(void);
void vk_wait_for_card(void);            // until the card has done everything it was given so far

// Marks behind the work of a picture, numbered 1, 2, 3 ..
bool vk_marks_begin(void);
void vk_marks_end(void);
bool vk_marks_put(uint64_t number);     // engine's thread. False: no room, the mark does not exist
bool vk_marks_wait(uint64_t number);    // other thread. False: not reached within a fifth of a second

// VK_NV_low_latency2
bool vk_reflex_open(void);
bool vk_reflex_set(bool on, bool boost, uint32_t interval);
void vk_reflex_sleep(void);
void vk_reflex_mark(uint64_t frame, int mark);
void vk_reflex_report(LowDelayReport *out);
