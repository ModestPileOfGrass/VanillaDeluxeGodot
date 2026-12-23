// The short way from the core's sound to the speakers, for the display's process. No engine code in here.
//
//   snd_out_open()                  starts the output; the game's thread then calls after every step:
//   snd_out_push(frames, count)     everything the step made (snd_mix, 547 frames on average)
//   snd_out_close()
//
// Delay: a step makes the sound of a whole picture at once, so a piece must arrive before the one in front of it has been
// played. What is left at that moment is the safety margin, and it is the only waiting time apart from the sound card.
// SndOutQueue measures how unevenly the steps come and keeps the margin as small as that allows: a few milliseconds on a
// quiet PC, more for half a minute after a disturbance. The speed of the sound follows by at most 0.5 %.
//
// snd_out.cpp      the queue, the change of the sample rate and the control of the margin. No system calls
// snd_out_win.cpp  Windows: WASAPI, shared with the other programs, smallest period the driver offers
#pragma once
#include <stdint.h>

// 32728.5 frames per second belong to 59.8261 pictures. The game runs at 60 steps per second, so the sound does too.
#define SND_OUT_RATE (33513982.0 / 1024.0 / (33513982.0 / (355.0 * 6.0 * 263.0)) * 60.0)

typedef struct SndOutStats {
    float queue_ms;    // wait of a step's first sample in the queue, average
    float device_ms;   // queue of the sound card and what the driver reports behind it
    float target_ms;   // the wait it aims at
    float period_ms;   // of the sound card
    float speed;       // 1 = nominal
    int rate;          // of the sound card, 0 = no device open
    unsigned dry;      // times there was nothing to play although steps were coming
    unsigned skipped;  // times too much was waiting and a part was left out
    unsigned opened;   // times a device was opened (another one after headphones were plugged in, for example)
} SndOutStats;

// ---------------------------------------------------------------- the queue: one thread pushes, one thread pulls
class SndOutQueue {
public:
    void reset(double device_rate);                   // before the first pull. Pushing may go on meanwhile
    void push(const int16_t (*frames)[2], int count);
    void pull(float (*out)[2], int count);            // always fills everything
    void set_volume(float v) { volume_ = v; }
    void get_stats(SndOutStats *out) const;

private:
    enum { SIZE = 1 << 14, TAPS = 24, PHASES = 256 };
    void step_arrived();
    void remember(double uneven);
    void frame_at(double from, float *left, float *right) const;

    int16_t ring_[SIZE][2] = {};
    volatile uint32_t written_ = 0;
    uint32_t read_ = 0;           // first frame the next output sample needs
    double part_ = 0;             // 0..1 behind it
    double ratio_ = 1;            // source frames per output frame at speed 1
    double rate_ = 48000;
    volatile float volume_ = 1;
    float gain_ = 1;              // volume in use, follows slowly
    float table_[PHASES + 1][TAPS];
    double tableFor_ = 0;

    uint32_t seen_ = 0;           // written_ at the last pull
    double low_ = 1e9;            // least that was left since the last step came, in ms
    double left_ = 4;             // average of these
    enum { SPANS = 8, SPAN = 240 };  // remembers 8 spans of 4 seconds
    double worst_[SPANS] = {3};   // how far a step came below the average, for each span
    double uneven_ = 3;           // the largest of them
    int span_ = 0, steps_ = 0;
    double trim_ = 0;             // learned difference of the clocks
    double speed_ = 1;
    double fade_ = 0;             // 0 = silent, 1 = playing
    float last_[2] = {};          // last output, fades away when nothing is there
    bool playing_ = false, ranDry_ = false;
    double dryFor_ = 0;           // ms without sound
    double startIn_ = -1;         // ms until it plays again, below 0 = waits for a step
    double since_ = 0;            // ms since a step came
    unsigned dry_ = 0, skipped_ = 0;
};

// ---------------------------------------------------------------- the device
// 0 = ok. Not opened when the environment variable VD_MUTE is set. The device may still be missing or appear later: the
// output then waits for one. name: part of the device's name, NULL = the system's default device, follows its changes.
int snd_out_open(const wchar_t *name);
void snd_out_close(void);
void snd_out_push(const int16_t (*frames)[2], int count);
// Instead of pushing: the sound card's thread asks for new sound itself, right before it needs it. Then the drawing rate
// has no influence. source returns how many frames it gave. NULL takes it away; after that it is not running any more.
typedef int (*SndOutSource)(int16_t (*frames)[2], int most);
void snd_out_source(SndOutSource source);
void snd_out_volume(float volume);  // 0..1
void snd_out_get_stats(SndOutStats *out);
