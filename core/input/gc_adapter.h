// GameCube adapter service: one background thread that finds the adapter, reads it and drives the motors.
//
// Sharing: the adapter is opened only while the service is enabled, and a device another program holds is left alone
// (state BUSY, tried again later). The service never resets the device.
#pragma once
#include <stdint.h>
#include "gc_protocol.h"

namespace gc {

// One open adapter. Reads run in the background and signal read_event, so the thread can wait for reads, rumble
// requests and the stop signal at the same time. Tests provide their own Link and never touch USB.
class Link {
public:
    virtual ~Link() {}
    virtual void *read_event() = 0;                           // Win32 event, set when a report is ready or the read failed
    virtual int take(uint8_t *buffer, int size) = 0;          // bytes of the next report, 0 = nothing yet, -1 = device lost
    virtual bool send(const uint8_t *data, int size) = 0;     // false = could not be sent
    virtual void restart() = 0;                               // the adapter is silent: clear the pipe before a new start
};

enum State { OFF, SEARCHING, BUSY, NO_DRIVER, CONNECTED };

// Looks for the adapter once. Returns null and sets state to SEARCHING, BUSY or NO_DRIVER if it cannot be opened.
typedef Link *(*Opener)(State *state);
Link *open_usb(State *state);  // the real one (usb_win.cpp)

struct Status {
    State state;
    int reports_per_second;
};

class Service {
public:
    explicit Service(Opener opener);
    ~Service();
    void set_enabled(bool on);  // off closes the adapter so other programs can use it
    bool read(Pad out[4]);      // newest report; false = no adapter
    Status status();
    void rumble(int port, bool on);
    void recalibrate(int port);  // measure the neutral position again
    void inject(const uint8_t *report, int size);  // tests: treat these bytes as a report from the adapter
    void set_listener(void (*fn)(const Pad pads[4]));  // called from the reading thread for every report, at once

    struct Impl;

private:
    Impl *impl_;
};

}  // namespace gc
