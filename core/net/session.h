// One online game between 2 to 4 PCs that all run the same steps. Only inputs travel. See docs/ONLINE.md.
//
// Threads: a network thread calls pump() about once per millisecond and input() when the controllers were read. The game
// thread calls work(). A lock inside keeps them apart, and is not held while the game runs, so inputs leave on time even
// when the game is busy.
#pragma once
#include <mutex>
#include <string>
#include <vector>
#include "latch.h"
#include "timeline.h"

namespace net {

// Moves bytes between the PCs. Packets may get lost, arrive twice or in another order.
struct Transport {
    virtual ~Transport() {}
    virtual void tick(Micros now) { (void) now; }
    virtual bool up(int peer) = 0;                                // there is a way to this player
    virtual void send(int peer, const uint8_t *data, int size, Micros now) = 0;
    virtual int receive(int *peer, uint8_t *out, int room, Micros *arrived) = 0;  // 0 = nothing (more)
};

// What the host decides and everybody must have equal before the first step.
struct Setup {
    int delay = -1;                     // steps between an input and its effect, -1 = choose from the connection
    int back = 0;                       // most steps to run on guesses, 0 = choose from the connection
    int period = 16667;                 // microseconds per step
    std::vector<uint8_t> game;          // for the game: mode, level, clock, save data ...
};

struct Config {
    int players = 2;                    // PCs
    int local = 0;                      // own place, 0 = the host
    int seats[MAX_PLAYERS] = {1, 1, 1, 1};   // how many players sit at each PC. The same on all of them
    uint32_t build = 0;                 // number of the core program, must be equal
    uint8_t rom[20] = {};               // SHA-1 of the game file, must be equal
    std::string name;
    Setup setup;                        // only the host's counts
    int countdown = 1000;               // milliseconds between "all are ready" and the first step
    int lost_after = 15000;             // milliseconds without a sign of a player until the others may go on alone
    bool early = true;                  // send a button change at once, not at the next step
    bool early_back = true;             // correct at once when an early input arrives
    bool go_on_alone = true;
    bool outside = false;               // another scheduler runs the game, see Outside
    int most_back = 15;                 // the most this PC can run again within one step
};

enum class State : uint8_t { Meeting, Checking, Preparing, Countdown, Playing, Ended };

struct PeerStatus {
    bool up = false, gone = false;
    std::string name;
    double ping_ms = 0;                 // there and back
    double loss = 0;                    // of the packets that this peer sent, 0..1
    double ahead = 0;                   // steps: this PC's clock is ahead of the peer's
    double transit = 0;                 // steps until a packet arrives, one way
    double silent_ms = 0;
};
struct Status {
    State state = State::Meeting;
    std::string message;                // plain words for the player, empty = nothing to say
    int waiting_for = -1;               // the game stands still because of this player
    int delay = 0, back = 0;
    Step step = -1, solid = -1;         // newest step; newest step that is final
    double clock = 0;
    int differences = 0, repairs = 0;   // the PCs had different games; how many times that was healed
    int stalls = 0;                     // times the game had to stand still
    TimelineStats lines;
    PeerStatus peer[MAX_PLAYERS];
};

// What a scheduler outside the session needs, see net_ahead.h
struct Outside {
    bool playing = false;
    int players = 0, back = 0;
    Step gone[MAX_PLAYERS] = {-1, -1, -1, -1};   // first step without this player
    double clock = 0, rate = 1;         // step k is due when the clock reaches k; at the time `at` it was `clock`
    Micros at = 0;
    int period = 16667;
    std::vector<Event> events;          // inputs that became known since the last call, in order
    Step keep = 0;                      // the game must still be able to go back to before this step
    Step redo = -1;                     // run everything from this step on again: the PCs had different games
    bool rebuild = false;               // the same from the very beginning, with Session::log()
};

struct WorkDone {
    bool new_step = false;              // the newest step changed: a new picture
    bool corrected = false;             // the same step again with better inputs: a better picture
    Step from = 0, to = -1;
};

class Session {
public:
    Session(Game &game, Transport &transport, const Config &config);

    // ---- any thread
    void input(const Input &now, Micros time);     // a reading of the own controller, as often as possible
    void pump(Micros now);                         // receives, moves the clock, sends what is due
    Status status();
    // true: this PC is not ready yet, for example its display still prepares the graphics. Nobody starts before it is.
    void hold_start(bool on) { std::lock_guard<std::mutex> hold(lock_); hold_start_ = on; }
    void leave(const char *reason, Micros now);    // says goodbye. The connection ends
    // After leave(): keeps saying goodbye. true = everybody has confirmed it, or nobody is there any more.
    bool goodbye(Micros now);
    std::vector<std::string> take_log();           // what happened, for a log file

    // ---- game thread
    // Called before the first step with the host's choice. Must bring the game to the same start on every PC.
    // Returns false when it cannot. Set before pump().
    bool (*prepare)(void *user, const Setup &setup) = nullptr;
    void *prepare_user = nullptr;
    // Runs what is due: corrections and new steps. ahead = steps to show beyond the clock (0 = none).
    // false = nothing was due.
    bool work(WorkDone *done, int ahead = 0);
    // Until when work() has nothing to do if nothing arrives.
    Micros next_step(Micros now);

    // ---- game thread, instead of work(), when a scheduler outside runs the game (Config::outside)
    void take(Outside *out);
    bool wants_work();                                      // take() has something new
    bool real_input(int player, Step s, Input *out);        // false = not known (yet)
    Step known(int player);                                 // newest step with real buttons of this player
    void ran(Step newest);
    void final(Step s, uint32_t sum);                       // in order: this step can never change again
    void different(Step at, const char *text, int size);    // describes the game after the first different step

    const Setup &setup() const { return setup_; }
    const std::vector<Input> &log(int player) const { return lines_.log(player); }
    Timeline &timeline() { return lines_; }

private:
    struct Message { uint32_t id; uint8_t type; std::vector<uint8_t> body; Micros sent; };
    struct Peer {
        bool here = false;               // its introduction arrived
        bool ready = false;
        bool gone = false, said_bye = false;
        std::string name;
        uint32_t digest = 0, first_sum = 0;
        // time
        uint32_t last_stamp = 0; Micros last_stamp_at = 0;
        Micros heard = 0, sent = 0;
        double rtt = 0, rtt_all[16] = {}; int rtt_count = 0;
        // Arrival by the own time minus sending by the peer's time. It holds the difference of the two PC clocks and the
        // way; the peer measures the same in the other direction, so both parts can be told apart.
        double gap[64] = {}; int gaps = 0;
        double my_gap = 0, its_gap = 0; bool gaps_ok = false;
        Micros its_time = 0;                      // of the newest packet, by the peer's time
        double clock = 0;                         // its game clock then
        uint32_t seq_in = 0; int got = 0, missed = 0; double loss = 0, its_loss = 0;
        uint32_t seq_out = 0;
        // game
        Step ack[MAX_PLAYERS];           // what it knows of each player
        uint32_t direct = 0;             // players that it hears itself
        Step sums_ack = -1;              // newest of my checksums it has
        Step sums_to = -1;               // newest of its checksums I have
        uint32_t sums[RING];
        Step agreed = -1;                // up to here both games were equal
        // messages that must arrive
        std::vector<Message> out;
        uint32_t next_out = 1, next_in = 1;
        std::vector<Message> early;      // arrived before their turn
        std::vector<uint8_t> blob;       // large message in parts
        std::string its_text; Step its_text_at = -1;
        Peer() { for (auto &a : ack) a = -1; }
    };

    void log(const char *format, ...);
    void end(const std::string &why);
    void tell(int peer, uint8_t type, const uint8_t *body, int size);
    void tell_all(uint8_t type, const uint8_t *body, int size);
    bool prepare_game(std::unique_lock<std::mutex> &hold);
    Step keep() const;
    void send(int q, Micros now);
    void send_all(Micros now);
    void take(int q, const uint8_t *data, int size, Micros at);
    void take_play(int q, Reader &r, Micros at, bool newest);
    void take_message(int q, const Message &m, Micros now);
    void move_clock(Micros now);
    void commit(Micros now);
    void compare(int q);
    void difference(int q, Step at);
    void repair(Step at, uint8_t epoch);
    void watch(Micros now);
    void begin_play();
    bool host() const;
    Step limit() const;                  // no step after this one may run now
    double transit(int q) const;         // steps
    double ahead_of(int q, Micros now) const;

    std::mutex lock_;
    Game &game_;
    Transport &net_;
    Config config_;
    Setup setup_;
    Timeline lines_;
    Latch latch_;
    Peer peer_[MAX_PLAYERS];
    State state_ = State::Meeting;
    std::string message_;
    std::vector<std::string> log_;
    bool prepare_now_ = false, prepared_ = false, ready_sent_ = false, hold_start_ = false;
    int delay_ = 0, back_ = 7;
    double clock_ = -1e9, rate_ = 1;     // in steps; step k is due when the clock reaches k
    Micros clock_at_ = 0;
    bool running_ = false;               // the clock runs
    Step committed_ = -1;                // newest step the own input was given for
    uint8_t epoch_ = 0;                  // counts repairs
    Step epoch_step_ = -1;
    Step repaired_at_ = -1; int repaired_times_ = 0;
    Step describe_ = -1;                 // the game thread writes a report about this step
    std::string my_text_; Step my_text_at_ = -1;
    int differences_ = 0, repairs_ = 0, stalls_ = 0;
    bool rebuild_ = false;
    int waiting_for_ = -1; Micros waiting_since_ = 0;
    Micros second_send_ = 0;
    uint32_t my_digest_ = 0, my_first_sum_ = 0;
    Micros now_ = 0, zero_ = 0;          // zero_: the time in packets counts from here
};

}  // namespace net
