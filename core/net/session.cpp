// See session.h
#include "session.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <algorithm>

namespace net {

namespace {
enum : uint32_t { PROTOCOL = 1 };
enum : uint8_t {                       // messages that must arrive
    MSG_INTRO = 1,                     // protocol, build, game file, name
    MSG_PART,                          // u8 what, u32 size of everything, then bytes
    MSG_READY,                         // digest of the setup, checksum of the first state
    MSG_START,
    MSG_BYE,                           // reason
    MSG_LEFT,                          // u8 player, step
};
enum : uint8_t { PART_SETUP = 1, PART_REPORT = 2 };
enum { PART_SIZE = 700, MAX_BLOB = 1 << 20, WINDOW = 32, MOST_SUMS = 12, LAG = 10 };
enum : uint8_t { HAS_PLAY = 1 };

uint32_t digest(const uint8_t *p, size_t n) {   // equality of what the host sent, the packets are already protected
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

void pack_setup(const Setup &s, std::vector<uint8_t> &out) {
    out.assign(s.game.size() + 16, 0);
    Writer w(out.data(), (int) out.size());
    w.u8((uint32_t) s.delay);
    w.u8((uint32_t) s.back);
    w.u32((uint32_t) s.period);
    w.u32((uint32_t) s.game.size());
    w.raw(s.game.data(), (int) s.game.size());
    out.resize((size_t) w.at);
}
bool unpack_setup(const std::vector<uint8_t> &in, Setup *s) {
    Reader r(in.data(), (int) in.size());
    s->delay = (int) r.u8();
    s->back = (int) r.u8();
    s->period = (int) r.u32();
    const uint32_t n = r.u32();
    if (r.bad || n != (uint32_t) r.left() || s->delay > 8 || s->back < 1 || s->back > MAX_BACK || s->period < 1000 || s->period > 100000)
        return false;
    s->game.assign(in.data() + r.at, in.data() + r.at + n);
    return true;
}

enum { HAND_SIZE = 4 };                     // most bytes of one player
void write_input(Writer &w, const Input &all, int seats) {
    for (int s = 0; s < seats; s++) {
        const Hand &i = all.of(s);
        w.u16((uint32_t) (i.pad & 0x7fff) | (i.touch ? 0x8000u : 0));
        if (i.touch) w.u8(i.x), w.u8(i.y);
    }
}
Input read_input(Reader &r, int seats) {
    Input all;
    for (int s = 0; s < seats; s++) {
        Hand &i = all.of(s);
        const uint32_t v = r.u16();
        i.pad = v & 0x7fff;
        if (v & 0x8000) {
            i.touch = 1;
            i.x = (uint8_t) r.u8();
            const uint32_t y = r.u8();
            i.y = (uint8_t) (y > 191 ? 191 : y);
        }
    }
    return all;
}

template <class T> T limits(T v, T lo, T hi) { return v < lo ? lo : v > hi ? hi : v; }
}  // namespace

Session::Session(Game &game, Transport &transport, const Config &config) : game_(game), net_(transport), config_(config), setup_(config.setup) {
    for (int &n : config_.seats) n = limits(n, 1, (int) MAX_PLAYERS);
    lines_.outside = config_.outside;
    lines_.begin(config_.players, config_.local);
}

void Session::log(const char *format, ...) {
    char text[600];
    va_list v;
    va_start(v, format);
    vsnprintf(text, sizeof text, format, v);
    va_end(v);
    char line[640];
    snprintf(line, sizeof line, "[step %d] %s", lines_.ran(), text);
    if (log_.size() < 2000) log_.push_back(line);
}

std::vector<std::string> Session::take_log() {
    std::lock_guard<std::mutex> hold(lock_);
    std::vector<std::string> out;
    out.swap(log_);
    return out;
}

void Session::end(const std::string &why) {
    if (state_ == State::Ended) return;
    state_ = State::Ended;
    running_ = false;
    message_ = why;
    log("ended: %s", why.c_str());
}

// The first place that is still taken decides for all.
bool Session::host() const {
    for (int p = 0; p < config_.local; p++)
        if (!peer_[p].gone) return false;
    return true;
}

double Session::transit(int q) const {
    const Peer &p = peer_[q];
    return (p.gaps_ok ? std::max(0.0, (p.my_gap + p.its_gap) / 2) : p.rtt / 2) / setup_.period;
}

// How far the own game clock is ahead of this player's, in steps. Both sides get the same number with the other sign.
double Session::ahead_of(int q, Micros now) const {
    const Peer &p = peer_[q];
    const double since = (double) (now - zero_ - p.its_time) - (p.my_gap - p.its_gap) / 2;   // since that packet left
    return clock_ + (double) (now - clock_at_) * rate_ / setup_.period - (p.clock + limits(since / setup_.period, 0.0, transit(q) + 3));
}

// ---------------------------------------------------------------- messages that must arrive
void Session::tell(int q, uint8_t type, const uint8_t *body, int size) {
    Peer &p = peer_[q];
    if (p.gone || q == config_.local) return;
    p.out.push_back({p.next_out++, type, std::vector<uint8_t>(body, body + size), 0});
}
void Session::tell_all(uint8_t type, const uint8_t *body, int size) {
    for (int q = 0; q < config_.players; q++)
        if (q != config_.local) tell(q, type, body, size);
}

static void split(std::vector<std::vector<uint8_t>> &parts, uint8_t what, const uint8_t *data, size_t size) {
    size_t at = 0;
    do {
        const size_t n = std::min(size - at, (size_t) PART_SIZE);
        std::vector<uint8_t> b(5 + n);
        Writer w(b.data(), (int) b.size());
        w.u8(what);
        w.u32((uint32_t) size);
        w.raw(data + at, (int) n);
        parts.push_back(b);
        at += n;
    } while (at < size);
}

// ---------------------------------------------------------------- sending
// Every packet says everything the other side may still miss, so a lost packet costs nothing as soon as the next arrives.
void Session::send(int q, Micros now) {
    Peer &p = peer_[q];
    if (q == config_.local || p.gone || !net_.up(q)) return;
    uint8_t data[MAX_PACKET];
    Writer w(data, sizeof data);
    w.u32(++p.seq_out);
    w.u32((uint32_t) (now - zero_) | 1);
    w.u32(p.last_stamp);
    w.u32((uint32_t) (now - p.last_stamp_at));
    w.u8((uint32_t) (limits(p.loss, 0.0, 1.0) * 255));
    w.var(p.next_in);
    const bool play = state_ == State::Playing || state_ == State::Countdown;
    w.u8(play ? HAS_PLAY : 0);
    w.u64((uint64_t) (int64_t) p.my_gap);
    // messages, ended by a 0
    const Micros wait = std::max((Micros) 40000, (Micros) (p.rtt * 1.3));
    for (size_t i = 0; i < p.out.size() && i < WINDOW; i++) {
        Message &m = p.out[i];
        if (m.sent && now - m.sent < wait) continue;
        if (w.at + (int) m.body.size() + 12 > w.size - (play ? 380 : 0)) break;  // the inputs need room, too
        w.var(m.id);
        w.u8(m.type);
        w.var((uint32_t) m.body.size());
        w.raw(m.body.data(), (int) m.body.size());
        m.sent = now;
    }
    w.var(0);
    if (play) {
        w.u8(epoch_);
        w.step(epoch_step_);
        const double c = running_ ? clock_ : -1e6;
        w.u32((uint32_t) (int32_t) limits(c * 256.0, -2e9, 2e9));
        uint32_t direct = 0;
        for (int k = 0; k < config_.players; k++) direct |= (uint32_t) (now - peer_[k].heard < 150000) << k;
        w.u8(direct);
        for (int k = 0; k < config_.players; k++) w.step(lines_.known(k));
        // checksums of final steps
        w.step(p.sums_to);
        Step first = p.sums_ack + 1;
        const Step last = lines_.solid();
        if (last - first >= RING - 64) first = last - (RING - 64);
        const int sums = limits(last - first + 1, 0, (int) MOST_SUMS);
        w.step(first);
        w.u8((uint32_t) sums);
        for (int k = 0; k < sums; k++) w.u32(lines_.sum(first + k));
        // the early input
        const bool promise = config_.early && latch_.fixed() && lines_.promised(config_.local) == committed_ + 1;
        w.u8(promise);
        if (promise) w.step(committed_ + 1), write_input(w, latch_.next(), config_.seats[config_.local]);
        // inputs: the own ones, and those of others that do not reach this player directly
        int streams = 0;
        for (int pass = 0; pass < 2; pass++) {
            if (pass) w.u8((uint32_t) streams);
            for (int k = 0; k < config_.players; k++) {
                const int missing = lines_.known(k) - p.ack[k];
                if (k == q || missing <= 0) continue;
                // Others: only when they do not reach this player, or when something seems to be lost.
                if (k != config_.local && !peer_[k].gone && (p.direct >> k & 1) && missing <= 3 + (int) transit(q)) continue;
                if (!pass) {
                    streams++;
                    continue;
                }
                const auto &all = lines_.log(k);
                const Step s = p.ack[k] + 1;
                const int room = std::max(w.size - w.at - 16, 0), most = std::min(missing, 240);
                uint8_t runs[MAX_PACKET];
                Writer t(runs, room);
                int count = 0;
                while (count < most && t.at + 3 + HAND_SIZE * config_.seats[k] <= room) {
                    int run = 1;
                    while (count + run < most && all[(size_t) (s + count + run)] == all[(size_t) (s + count)]) run++;
                    t.var((uint32_t) run);
                    write_input(t, all[(size_t) (s + count)], config_.seats[k]);
                    count += run;
                }
                w.u8((uint32_t) k);
                w.step(s);
                w.var((uint32_t) count);
                w.raw(runs, t.at);
            }
        }
    }
    if (w.bad) return;
    p.sent = now;
    net_.send(q, data, w.at, now);
}
void Session::send_all(Micros now) {
    for (int q = 0; q < config_.players; q++) send(q, now);
}

// ---------------------------------------------------------------- receiving
void Session::take(int q, const uint8_t *data, int size, Micros at) {
    if (q < 0 || q >= config_.players || q == config_.local) return;
    Peer &p = peer_[q];
    if (p.gone) return;
    Reader r(data, size);
    const uint32_t seq = r.u32(), stamp = r.u32(), echo = r.u32(), held = r.u32();
    const double its_loss = r.u8() / 255.0;
    const uint32_t acked = r.var();
    const uint32_t flags = r.u8();
    const double its_gap = (double) (int64_t) r.u64();
    if (r.bad) return;
    if (!p.said_bye) p.heard = at;  // the goodbye comes three times: the later ones are no sign of life
    const int32_t newer = (int32_t) (seq - p.seq_in);
    if (newer > 0) {
        if (p.seq_in) p.missed += newer - 1;
        p.seq_in = seq;
        p.last_stamp = stamp;
        p.last_stamp_at = at;
        p.its_loss = its_loss;
        p.its_gap = its_gap;
        p.its_time += (int32_t) (stamp - (uint32_t) p.its_time);
        p.gap[p.gaps++ & 63] = (double) (at - zero_ - p.its_time);
        double v[64];
        const int n = std::min(p.gaps, 64);
        memcpy(v, p.gap, sizeof v);
        std::nth_element(v, v + n / 4, v + n);  // the faster packets tell the truth, slow ones waited somewhere
        p.my_gap = v[n / 4];
        p.gaps_ok = n >= 8 && its_gap != 0;
    } else if (p.missed > 0) p.missed--;  // only late
    if (++p.got >= 100) {
        const double l = (double) p.missed / (p.got + p.missed);
        p.loss = p.loss ? p.loss * 0.5 + l * 0.5 : l;
        p.got = p.missed = 0;
    }
    if (echo) {
        const double rtt = (double) (int32_t) ((uint32_t) (at - zero_) - echo - held);
        if (rtt > -1000 && rtt < 5e6) {
            p.rtt_all[p.rtt_count++ & 15] = std::max(rtt, 0.0);
            double v[16];
            const int n = std::min(p.rtt_count, 16);
            memcpy(v, p.rtt_all, sizeof v);
            std::nth_element(v, v + n / 2, v + n);
            p.rtt = v[n / 2];
        }
    }
    while (!p.out.empty() && p.out[0].id < acked) p.out.erase(p.out.begin());
    for (;;) {
        Message m;
        m.id = r.var();
        if (r.bad) return;
        if (!m.id) break;
        m.type = (uint8_t) r.u8();
        const uint32_t n = r.var();
        if (r.bad || n > (uint32_t) r.left()) return;
        m.body.assign(r.p + r.at, r.p + r.at + n);
        r.at += (int) n;
        if (m.id < p.next_in || m.id > p.next_in + WINDOW * 2) continue;
        if (m.id == p.next_in) {
            p.next_in++;
            take_message(q, m, at);
            for (size_t i = 0; i < p.early.size();) {
                if (p.early[i].id != p.next_in) { i++; continue; }
                Message e = p.early[i];
                p.early.erase(p.early.begin() + (long) i);
                p.next_in++;
                take_message(q, e, at);
                i = 0;
            }
        } else if (std::none_of(p.early.begin(), p.early.end(), [&](const Message &e) { return e.id == m.id; })) p.early.push_back(m);
    }
    // While this PC has not started, the rest is skipped: it comes again.
    if ((flags & HAS_PLAY) && (state_ == State::Countdown || state_ == State::Playing)) take_play(q, r, at, newer > 0);
}

void Session::take_play(int q, Reader &r, Micros at, bool newest) {
    Peer &p = peer_[q];
    const uint8_t epoch = (uint8_t) r.u8();
    const Step epoch_step = r.step();
    const double clock = (int32_t) r.u32() / 256.0;
    const uint32_t direct = r.u8();
    Step ack[MAX_PLAYERS];
    for (int k = 0; k < config_.players; k++) ack[k] = r.step();
    const Step sums_ack = r.step(), sums_first = r.step();
    const int sums = (int) r.u8();
    if (r.bad || sums > MOST_SUMS || sums_first < 0) { r.bad = true; return; }
    uint32_t sum[MOST_SUMS];
    for (int i = 0; i < sums; i++) sum[i] = r.u32();
    const uint32_t promise = r.u8();
    Input promised;
    Step promised_step = -1;
    if (promise) promised_step = r.step(), promised = read_input(r, config_.seats[q]);
    const int streams = (int) r.u8();
    if (r.bad || promise > 1 || streams > config_.players) { r.bad = true; return; }
    for (int i = 0; i < streams; i++) {
        const int who = (int) r.u8();
        const Step first = r.step();
        const int count = (int) r.var();
        if (r.bad || who >= config_.players || who == config_.local || first < 0 || count > 240 || count < 0) { r.bad = true; return; }
        for (int k = 0; k < count;) {
            const int run = (int) r.var();
            const Input in = read_input(r, config_.seats[who]);
            if (r.bad || run < 1 || run > count - k) { r.bad = true; return; }
            for (int n = 0; n < run; n++, k++) {
                if (first + k > lines_.known(who) + 1) break;
                if (first + k > committed_ + 4 * RING) break;
                if (!lines_.put(who, first + k, in)) return end("The two games received different inputs. This should never happen.");
            }
        }
    }
    p.direct = direct;
    // Nobody can know more than there is.
    for (int k = 0; k < config_.players; k++)
        if (ack[k] > p.ack[k] && (k == q || ack[k] <= lines_.known(k))) p.ack[k] = ack[k];
    if (promise && newest) lines_.promise(q, promised_step, promised);
    if (sums_ack > p.sums_ack && sums_ack <= lines_.solid()) p.sums_ack = sums_ack;
    if (epoch != epoch_ && (int8_t) (epoch - epoch_) > 0) repair(epoch_step, epoch);
    if (epoch == epoch_)
        for (int i = 0; i < sums; i++)
            if (sums_first + i == p.sums_to + 1 && p.sums_to - p.agreed < RING - 1) p.sums[++p.sums_to & (RING - 1)] = sum[i];
    // clocks
    if (newest) p.clock = clock;
    if (clock > -1e5 && !running_ && state_ == State::Countdown && q == 0) {
        // The host's clock already runs: take it over.
        clock_ = clock + transit(q);
        clock_at_ = at;
        rate_ = 1;
        running_ = true;
        log("the clock starts at %.2f, %.1f steps from the host", clock_, transit(q));
    }
}

void Session::take_message(int q, const Message &m, Micros now) {
    Peer &p = peer_[q];
    Reader r(m.body.data(), (int) m.body.size());
    switch (m.type) {
        case MSG_INTRO: {
            const uint32_t protocol = r.u32(), build = r.u32();
            uint8_t rom[20], n;
            r.raw(rom, 20);
            n = (uint8_t) r.u8();
            char name[33] = {};
            r.raw(name, std::min((int) n, 32));
            if (r.bad) return end("The other PC sent something this version does not understand.");
            for (char &c : name)
                if (c && (uint8_t) c < 32) c = ' ';
            p.name = name[0] ? name : "Player " + std::to_string(q + 1);
            p.here = true;
            log("%s is here, protocol %u, core %08x", p.name.c_str(), protocol, build);
            char text[300];
            if (protocol != PROTOCOL || build != config_.build) {
                snprintf(text, sizeof text, "%s has another version of the game program (yours %u-%08x, theirs %u-%08x). Both need the same version.",
                         p.name.c_str(), (unsigned) PROTOCOL, config_.build, protocol, build);
                return end(text);
            }
            if (memcmp(rom, config_.rom, 20)) {
                snprintf(text, sizeof text, "%s uses another game file (yours %02x%02x%02x%02x, theirs %02x%02x%02x%02x). Both need the same USA version.",
                         p.name.c_str(), config_.rom[0], config_.rom[1], config_.rom[2], config_.rom[3], rom[0], rom[1], rom[2], rom[3]);
                return end(text);
            }
            break;
        }
        case MSG_PART: {
            const uint8_t what = (uint8_t) r.u8();
            const uint32_t size = r.u32();
            if (r.bad || size > MAX_BLOB || p.blob.size() + (size_t) r.left() > size) {
                p.blob.clear();
                return;
            }
            p.blob.insert(p.blob.end(), r.p + r.at, r.p + r.size);
            if (p.blob.size() < size) return;
            if (what == PART_SETUP && q == 0 && state_ <= State::Checking) {
                if (!unpack_setup(p.blob, &setup_)) return end("The host sent settings this version does not understand.");
                my_digest_ = digest(p.blob.data(), p.blob.size());
                state_ = State::Preparing;
                prepare_now_ = true;
            } else if (what == PART_REPORT && size > 4) {
                Reader b(p.blob.data(), (int) size);
                p.its_text_at = (Step) b.u32();
                p.its_text.assign((const char *) p.blob.data() + 4, size - 4);
                if (p.its_text_at == my_text_at_) {
                    // The first line that is not equal
                    size_t a = 0;
                    const std::string &x = my_text_, &y = p.its_text;
                    while (a < x.size() && a < y.size() && x[a] == y[a]) a++;
                    size_t line = x.rfind('\n', a ? a - 1 : 0);
                    line = line == std::string::npos ? 0 : line + 1;
                    auto cut = [&](const std::string &t) { return line < t.size() ? t.substr(line, std::min(t.find('\n', line), t.size()) - line).substr(0, 200) : std::string("(nothing)"); };
                    log("first difference after step %d. Here: %s | %s: %s", my_text_at_, cut(x).c_str(), p.name.c_str(), cut(y).c_str());
                }
            }
            p.blob.clear();
            break;
        }
        case MSG_READY:
            p.digest = r.u32();
            p.first_sum = r.u32();
            p.ready = !r.bad;
            break;
        case MSG_START:
            if (q == 0 && state_ == State::Preparing) begin_play();
            break;
        case MSG_BYE: {
            std::string why((const char *) m.body.data(), std::min(m.body.size(), (size_t) 200));
            log("%s left: %s", p.name.c_str(), why.c_str());
            p.said_bye = true;
            for (int i = 0; i < 3; i++) send(q, now);      // confirms it: this game may end now and send nothing more
            p.heard = now - (Micros) config_.lost_after * 1000 - 1;  // gone now, not after the wait
            if (state_ != State::Playing) end(p.name + " left. " + why);
            break;
        }
        case MSG_LEFT: {
            const int who = (int) r.u8();
            const Step from = r.step();
            if (r.bad || who >= config_.players || who == config_.local || from < 0) return;
            if (lines_.left(who)) return;
            lines_.leave(who, from);
            peer_[who].gone = true;
            log("%s is out of the game from step %d on", peer_[who].name.c_str(), from);
            break;
        }
    }
}

// ---------------------------------------------------------------- start
void Session::begin_play() {
    state_ = State::Countdown;
    delay_ = setup_.delay;
    back_ = setup_.back;
    lines_.begin(config_.players, config_.local);
    if (latch_.fixed()) latch_.commit();   // what was pressed before the start is held, not a new press
    for (Step s = 0; s < delay_; s++)
        for (int p = 0; p < config_.players; p++) lines_.put(p, s, Input());
    committed_ = delay_ - 1;
    for (auto &p : peer_)
        for (auto &a : p.ack) a = delay_ - 1;
}

void Session::watch(Micros now) {
    if (state_ == State::Meeting) {
        bool all = true;
        for (int q = 0; q < config_.players; q++) all &= q == config_.local || net_.up(q) || (q != 0 && config_.local != 0);
        if (!all) return;
        uint8_t b[80];
        Writer w(b, sizeof b);
        w.u32(PROTOCOL);
        w.u32(config_.build);
        w.raw(config_.rom, 20);
        const int n = std::min((int) config_.name.size(), 32);
        w.u8((uint32_t) n);
        w.raw(config_.name.data(), n);
        tell_all(MSG_INTRO, b, w.at);
        state_ = State::Checking;
    }
    if (state_ == State::Checking && config_.local == 0) {
        // Measure first: several pings to everybody.
        double worst = 0;
        for (int q = 1; q < config_.players; q++) {
            const Peer &p = peer_[q];
            if (!p.here || p.rtt_count < 12) return;
            double v[16];
            const int n = std::min(p.rtt_count, 16);
            memcpy(v, p.rtt_all, sizeof v);
            std::sort(v, v + n);
            worst = std::max(worst, v[n * 3 / 4]);
        }
        const double way = worst / 2 / setup_.period;  // in steps
        if (setup_.delay < 0) setup_.delay = 0;  // the own character answers at once. See docs/ONLINE.md for the numbers
        if (setup_.back <= 0) setup_.back = limits((int) ceil(way * 1.5) + 4 - setup_.delay, 6, config_.most_back);
        log("ping %.1f ms: delay %d, up to %d steps on guesses", worst / 1000, setup_.delay, setup_.back);
        std::vector<uint8_t> all;
        pack_setup(setup_, all);
        std::vector<std::vector<uint8_t>> parts;
        split(parts, PART_SETUP, all.data(), all.size());
        for (auto &b : parts) tell_all(MSG_PART, b.data(), (int) b.size());
        my_digest_ = digest(all.data(), all.size());
        state_ = State::Preparing;
        prepare_now_ = true;
    }
    if (prepared_ && !ready_sent_ && !hold_start_) {
        uint8_t b[8];
        Writer w(b, sizeof b);
        w.u32(my_digest_);
        w.u32(my_first_sum_);
        tell_all(MSG_READY, b, w.at);
        ready_sent_ = true;
    }
    // Before the game somebody who does not answer any more ends it for all
    if (state_ != State::Playing)
        for (int q = 0; q < config_.players; q++)
            if (q != config_.local && peer_[q].heard && now - peer_[q].heard > (Micros) config_.lost_after * 1000)
                return end(peer_[q].name + " does not answer any more.");
    if (state_ == State::Preparing && config_.local == 0 && ready_sent_) {
        for (int q = 1; q < config_.players; q++) {
            const Peer &p = peer_[q];
            if (!p.ready) return;
            if (p.digest != my_digest_ || p.first_sum != my_first_sum_)
                return end("The game did not start equal on both PCs (" + p.name + ").");
        }
        tell_all(MSG_START, nullptr, 0);
        begin_play();
        clock_ = -(double) config_.countdown * 1000 / setup_.period;
        clock_at_ = now;
        rate_ = 1;
        running_ = true;
    }
    if (state_ == State::Countdown && running_ && clock_ >= 0) state_ = State::Playing;
    if (state_ != State::Playing) return;

    // Somebody does not answer any more
    for (int q = 0; q < config_.players; q++) {
        Peer &p = peer_[q];
        if (q == config_.local || p.gone || now - p.heard < (Micros) config_.lost_after * 1000) continue;
        if (!config_.go_on_alone)
            return end(p.said_bye ? p.name + " left the game." : "The connection to " + p.name + " is lost. Nothing came for " + std::to_string(config_.lost_after / 1000) + " seconds.");
        if (!host()) {
            // The first of the others decides. If it was the host itself that got lost, all others see that, too.
            bool other = false;
            for (int k = 0; k < config_.local; k++) other |= k != q && !peer_[k].gone && now - peer_[k].heard < (Micros) config_.lost_after * 1000;
            if (other) continue;
        }
        Step most = lines_.known(q);
        for (int k = 0; k < config_.players; k++)
            if (k != config_.local && k != q && !peer_[k].gone) most = std::max(most, peer_[k].ack[q]);
        if (most > lines_.known(q)) continue;  // another player knows more of it and sends it to us
        uint8_t b[8];
        Writer w(b, sizeof b);
        w.u8((uint32_t) q);
        w.step(most + 1);
        p.gone = true;
        lines_.leave(q, most + 1);
        tell_all(MSG_LEFT, b, w.at);
        log("%s is out of the game from step %d on", p.name.c_str(), most + 1);
    }
}

// ---------------------------------------------------------------- the clock
Step Session::limit() const { return lines_.known_all() + back_; }

void Session::move_clock(Micros now) {
    if (!running_ || now <= clock_at_) return;
    double by = (double) (now - clock_at_) * rate_ / setup_.period;
    clock_at_ = now;
    // How far this PC is ahead of the others, on average. All do the same, so they meet in the middle.
    double ahead = 0;
    int n = 0;
    for (int q = 0; q < config_.players; q++) {
        const Peer &p = peer_[q];
        if (q == config_.local || p.gone || !p.gaps_ok || p.clock < -1e5 || now - p.heard > 300000) continue;
        ahead += ahead_of(q, now);
        n++;
    }
    if (n) ahead /= n;
    if (by > 3) {
        // This PC stood still. It goes on where the others are now, not where the time says.
        by = n ? limits(by - ahead * rate_, 0.0, by) : 3;
        ahead = 0;
    }
    clock_ += by;
    rate_ = fabs(ahead) < 0.05 ? 1 : ahead > 2 ? 0.5 : ahead < -2 ? 1.5 : 1 - limits(ahead * 0.05, -0.01, 0.01);
    if (state_ == State::Countdown) return;
    // Never further than the guesses may go, and never far away from the own game.
    const Step lim = std::min(limit(), lines_.ran() + LAG);
    if (clock_ > lim + 0.999) {
        clock_ = lim + 0.999;
        if (waiting_for_ < 0) {
            waiting_since_ = now;
            stalls_++;
            waiting_for_ = config_.local;
            for (int q = 0; q < config_.players; q++)
                if (!lines_.left(q) && lines_.known(q) == lines_.known_all()) waiting_for_ = q;
        }
    } else if (waiting_for_ >= 0 && clock_ < lim + 0.5) {
        if (now - waiting_since_ > 200000) log("stood still for %.0f ms because of player %d", (now - waiting_since_) / 1000.0, waiting_for_ + 1);
        waiting_for_ = -1;
    }
}

void Session::commit(Micros now) {
    if (state_ != State::Playing && !(state_ == State::Countdown && clock_ >= 0)) return;
    const Step due = (Step) floor(clock_) + delay_;
    bool any = false;
    while (committed_ < due) {
        lines_.put(config_.local, ++committed_, latch_.commit());
        any = true;
        if (latch_.fixed()) lines_.promise(config_.local, committed_ + 1, latch_.next());
    }
    if (!any) return;
    send_all(now);
    // On a bad connection everything goes out twice, half a step apart.
    double loss = 0;
    for (auto &p : peer_) loss = std::max(loss, std::max(p.loss, p.its_loss));
    second_send_ = loss > 0.01 ? now + setup_.period / 2 : 0;
}

void Session::input(const Input &in, Micros now) {
    std::lock_guard<std::mutex> hold(lock_);
    if (!latch_.read(in)) return;
    if (state_ != State::Playing && state_ != State::Countdown) return;
    lines_.promise(config_.local, committed_ + 1, latch_.next());
    if (config_.early) send_all(now);
}

void Session::pump(Micros now) {
    std::lock_guard<std::mutex> hold(lock_);
    if (!zero_) zero_ = now - 1000;
    now_ = now;
    net_.tick(now);
    uint8_t data[MAX_PACKET + 64];
    int q;
    Micros at;
    for (int i = 0; i < 256; i++) {
        const int n = net_.receive(&q, data, sizeof data, &at);
        if (!n) break;
        take(q, data, n, at);
    }
    if (state_ == State::Ended) return;
    watch(now);
    move_clock(now);
    commit(now);
    lines_.settle();
    for (int k = 0; k < config_.players; k++)
        if (k != config_.local && !peer_[k].gone) compare(k);
    if (second_send_ && now >= second_send_) {
        second_send_ = 0;
        send_all(now);
    }
    // Waiting messages, and a sign of life when nothing else went out
    for (int k = 0; k < config_.players; k++) {
        Peer &p = peer_[k];
        const Micros quiet = state_ == State::Playing || state_ == State::Countdown ? setup_.period : 20000;
        bool waiting = false;
        for (size_t i = 0; i < p.out.size() && i < WINDOW; i++) waiting |= !p.out[i].sent;
        if (now - p.sent >= quiet || (waiting && now - p.sent >= 1000)) send(k, now);
    }
}

// ---------------------------------------------------------------- both games must stay equal
void Session::compare(int q) {
    Peer &p = peer_[q];
    while (p.agreed < p.sums_to && p.agreed < lines_.solid()) {
        const Step s = p.agreed + 1;
        if (p.sums[s & (RING - 1)] != lines_.sum(s)) return difference(q, s);
        p.agreed = s;
    }
}

void Session::difference(int q, Step at) {
    differences_++;
    log("the game of %s is different after step %d (%08x here, %08x there)", peer_[q].name.c_str(), at, lines_.sum(at),
        peer_[q].sums[at & (RING - 1)]);
    repair(at, (uint8_t) (epoch_ + 1));
}

// Both go back to the last step that was equal on all PCs and run the same inputs again. Nothing but numbers of steps
// travels, so nobody can write into the memory of another PC this way.
void Session::repair(Step at, uint8_t epoch) {
    if (at < 0) return;
    repaired_times_ = at == repaired_at_ ? repaired_times_ + 1 : 1;
    repaired_at_ = at;
    epoch_ = epoch;
    epoch_step_ = at;
    if (repaired_times_ > 3) return end("The games on the PCs became different and could not be brought together again.");
    describe_ = at;
    for (auto &p : peer_) {
        p.sums_to = std::min(p.sums_to, at - 1);
        p.sums_ack = std::min(p.sums_ack, at - 1);
        p.agreed = std::min(p.agreed, at - 1);
    }
    if (repaired_times_ >= 3) rebuild_ = true;  // going back did not help twice: from the start
    lines_.redo(at);
    if (lines_.outside && lines_.solid() >= at) lines_.final_outside(at - 1, lines_.sum(at - 1));
    repairs_++;
}

// ---------------------------------------------------------------- game thread
// Starts the game when the host's settings are here. The lock is open while the game loads.
bool Session::prepare_game(std::unique_lock<std::mutex> &hold) {
    if (!prepare_now_) return false;
    hold.unlock();
    const bool ok = !prepare || prepare(prepare_user, setup_);
    const uint32_t sum = ok ? game_.checksum() : 0;
    hold.lock();
    prepare_now_ = false;
    if (!ok) end("The game could not be started with the host's settings.");
    my_first_sum_ = sum;
    prepared_ = ok;
    return true;
}

// Nobody will go back behind this step
Step Session::keep() const {
    Step k = lines_.solid();
    for (int q = 0; q < config_.players; q++)
        if (q != config_.local && !peer_[q].gone) k = std::min(k, peer_[q].agreed);
    return k + 1;
}

void Session::take(Outside *out) {
    std::unique_lock<std::mutex> hold(lock_);
    *out = Outside();
    prepare_game(hold);
    out->playing = running_ && (state_ == State::Playing || state_ == State::Countdown);
    if (!out->playing) return;
    out->back = back_;
    out->players = config_.players;
    for (int p = 0; p < config_.players; p++) out->gone[p] = lines_.gone(p);
    out->clock = clock_;
    out->rate = rate_;
    out->at = clock_at_;
    out->period = setup_.period;
    out->events.swap(lines_.events);
    out->keep = keep();
    out->redo = lines_.take_redo();
    out->rebuild = rebuild_;
    rebuild_ = false;
}
bool Session::wants_work() {
    std::lock_guard<std::mutex> hold(lock_);
    return prepare_now_ || rebuild_ || !lines_.events.empty() || lines_.redo_wanted();
}
bool Session::real_input(int player, Step s, Input *out) {
    std::lock_guard<std::mutex> hold(lock_);
    if (player >= config_.players || s < 0) return false;
    if (lines_.left(player) && s >= lines_.gone(player)) { *out = Input(); return s <= lines_.solid(); }
    if (s > lines_.known(player)) return false;
    *out = lines_.log(player)[(size_t) s];
    return true;
}
Step Session::known(int player) {
    std::lock_guard<std::mutex> hold(lock_);
    return lines_.left(player) ? lines_.solid() : lines_.known(player);
}
void Session::ran(Step newest) {
    std::lock_guard<std::mutex> hold(lock_);
    lines_.ran_outside(newest);
}
void Session::final(Step s, uint32_t sum) {
    std::lock_guard<std::mutex> hold(lock_);
    lines_.final_outside(s, sum);
}
void Session::different(Step at, const char *text, int size) {
    std::lock_guard<std::mutex> hold(lock_);
    if (at < 0 || size <= 0) return;
    my_text_.assign(text, (size_t) std::min(size, 60000));
    my_text_at_ = at;
    std::vector<uint8_t> b(4 + my_text_.size());
    Writer w(b.data(), (int) b.size());
    w.u32((uint32_t) at);
    w.raw(my_text_.data(), (int) my_text_.size());
    std::vector<std::vector<uint8_t>> parts;
    split(parts, PART_REPORT, b.data(), b.size());
    for (auto &m : parts) tell_all(MSG_PART, m.data(), (int) m.size());
}

bool Session::work(WorkDone *done, int ahead) {
    static_assert(sizeof(Plan::sum) / 4 >= MAX_BACK + 2, "room for a complete way back");
    *done = WorkDone();
    std::unique_lock<std::mutex> hold(lock_);
    if (prepare_game(hold) || state_ != State::Playing) return false;
    if (rebuild_) {
        rebuild_ = false;
        log("starting the game again from the beginning");
        hold.unlock();
        const bool ok = game_.rebuild();
        hold.lock();
        if (!ok) { end("The games on the PCs became different and could not be repaired."); return false; }
        lines_.restart();
        for (auto &p : peer_) p.sums_ack = std::min(p.sums_ack, repaired_at_ - 1);
    }
    if (describe_ >= 0) {
        // A report about the first different step, made from the wrong game before it is repaired
        const Step at = describe_;
        describe_ = -1;
        static char text[8192];
        hold.unlock();
        const int n = game_.load(at + 1) ? game_.describe(text, sizeof text) : 0;
        different(at, text, std::min(n, (int) sizeof text));
        hold.lock();
        lines_.redo(at);
    }
    // Not further than the clock says, except for previews. After a rebuild there is much to do: in portions.
    const Step target = std::min((Step) floor(clock_) + ahead, limit());
    static thread_local Plan plan;
    const Step was = lines_.ran(), old = keep();
    if (!config_.early_back && target <= was) return false;
    if (!lines_.plan(target, &plan)) return false;
    hold.unlock();
    game_.forget_before(old);
    Timeline::run(game_, &plan);
    hold.lock();
    if (plan.failed) {
        log("cannot go back to step %d any more", plan.from);
        rebuild_ = true;
        return true;
    }
    lines_.done(plan);
    done->from = plan.from;
    done->to = plan.to;
    done->new_step = plan.to > was;
    done->corrected = plan.back;
    return true;
}

Micros Session::next_step(Micros now) {
    std::lock_guard<std::mutex> hold(lock_);
    if (state_ != State::Playing && state_ != State::Countdown) return now + 5000;
    const double left = floor(clock_) + 1 - clock_;
    return clock_at_ + (Micros) (left * setup_.period / (rate_ > 0 ? rate_ : 1));
}

void Session::leave(const char *reason, Micros now) {
    std::lock_guard<std::mutex> hold(lock_);
    if (state_ == State::Ended) return;
    tell_all(MSG_BYE, (const uint8_t *) reason, (int) std::min(strlen(reason), (size_t) 200));
    for (int i = 0; i < 3; i++) {
        for (auto &p : peer_)
            for (auto &m : p.out) m.sent = 0;
        send_all(now);
    }
    end("You left the game.");
}

bool Session::goodbye(Micros now) {
    std::lock_guard<std::mutex> hold(lock_);
    net_.tick(now);
    uint8_t data[MAX_PACKET + 64];
    int q;
    Micros at;
    while (const int n = net_.receive(&q, data, sizeof data, &at)) take(q, data, n, at);
    bool all = true;
    for (int k = 0; k < config_.players; k++) {
        Peer &p = peer_[k];
        if (k == config_.local || p.gone || p.out.empty() || now - p.heard > 1000000) continue;
        all = false;
        if (now - p.sent > 30000) {
            for (auto &m : p.out) m.sent = 0;
            send(k, now);
        }
    }
    return all;
}

Status Session::status() {
    std::lock_guard<std::mutex> hold(lock_);
    Status s;
    s.state = state_;
    s.message = message_;
    s.delay = delay_;
    s.back = back_;
    s.step = lines_.ran();
    s.solid = lines_.solid();
    s.clock = clock_;
    s.differences = differences_;
    s.repairs = repairs_;
    s.stalls = stalls_;
    s.lines = lines_.stats;
    for (int q = 0; q < config_.players; q++) {
        const Peer &p = peer_[q];
        PeerStatus &o = s.peer[q];
        if (q == config_.local) { o.name = config_.name; o.up = true; continue; }
        o.up = net_.up(q);
        o.gone = p.gone;
        o.name = p.name;
        o.ping_ms = p.rtt / 1000;
        o.loss = p.loss;
        o.ahead = p.gaps_ok && running_ ? ahead_of(q, now_) : 0;
        o.transit = transit(q);
        o.silent_ms = p.heard ? (now_ - p.heard) / 1000.0 : 0;
    }
    if (state_ == State::Playing && waiting_for_ >= 0 && now_ - waiting_since_ > 250000) {
        s.waiting_for = waiting_for_;
        s.message = waiting_for_ == config_.local ? "This PC is too busy. Waiting." : "Waiting for " + peer_[waiting_for_].name;
    } else if (s.message.empty()) {
        if (state_ == State::Meeting) s.message = "Connecting";
        else if (state_ == State::Checking) s.message = "Checking the connection";
        else if (state_ == State::Preparing) s.message = "Starting the game on all PCs";
    }
    return s;
}

}  // namespace net
