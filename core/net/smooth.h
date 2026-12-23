// Hides corrections in the picture, never in the game.
//
// When a step runs again with better inputs, things are suddenly in another place. The display adds an offset that puts
// each thing where it was drawn before and lets the offset fade. The own character must answer at once and exactly, so its
// offsets fade within two displayed frames; everything that others caused fades within about a tenth of a second.
//
//   smooth.moved(id, old - new, now)      for every AheadSteer of a new picture version (ahead.h)
//   smooth.offset(id, now, xyz)           for every object of every displayed frame: add it to the position
#pragma once
#include <math.h>
#include <stdint.h>

namespace net {

class Smooth {
public:
    enum { PLACES = 256 };
    double own_ms = 4, other_ms = 35;     // the offset falls to 37 % in this time
    double largest = 64;                  // DS pixels: farther is another place, not a motion. Then it jumps, as it should
    uint32_t own[2] = {0, 0};             // objects that follow the own buttons: the own character, 0xffffffff = the camera

    void moved(uint32_t id, const double by[3], double now_ms) {
        Place *p = find(id, true);
        if (!p) return;
        fade(*p, now_ms);
        p->used = true;
        for (int i = 0; i < 3; i++) p->at[i] += by[i];
        if (fabs(p->at[0]) > largest || fabs(p->at[1]) > largest) p->at[0] = p->at[1] = p->at[2] = 0;
    }
    bool offset(uint32_t id, double now_ms, double out[3]) {
        out[0] = out[1] = out[2] = 0;
        Place *p = find(id, false);
        if (!p) return false;
        fade(*p, now_ms);
        for (int i = 0; i < 3; i++) out[i] = p->at[i];
        return p->used;
    }
    void clear() { for (Place &p : place_) p = Place(); }   // another scene

private:
    struct Place { bool used = false; uint32_t id = 0; double at[3] = {0, 0, 0}, time = 0; };
    Place *find(uint32_t id, bool add) {
        Place *free = nullptr;
        for (int i = 0; i < PLACES; i++) {
            Place &p = place_[(id + (uint32_t) i) % PLACES];
            if (p.used && p.id == id) return &p;
            if (!p.used && !free) free = &p;
        }
        if (!add || !free) return nullptr;
        *free = Place();
        free->used = true;
        free->id = id;
        return free;
    }
    void fade(Place &p, double now) {
        const double ms = p.id == own[0] || p.id == own[1] ? own_ms : other_ms, k = now > p.time ? exp((p.time - now) / ms) : 1;
        double most = 0;
        for (double &v : p.at) {
            v *= k;
            if (fabs(v) > most) most = fabs(v);
        }
        p.time = now;
        if (most < 0.05) p.used = false;      // less than a twentieth of a pixel
    }
    Place place_[PLACES];
};

}  // namespace net
