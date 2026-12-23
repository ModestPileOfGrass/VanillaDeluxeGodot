// See snd_out.h.
#include "snd_out.h"
#include <math.h>
#include <string.h>

static const double PI = 3.14159265358979323846;
static const double SAFE_MS = 1.5;          // always left, on top of the measured unevenness
static const double MAX_UNEVEN_MS = 30.0;  // steps that come later than this are seen as a stall anyway
static const double LONG_STALL_MS = 30.0;
static const double PULL_PER_MS = 0.0005;   // speed change for 1 ms too much
static const double MAX_PULL = 0.004, MAX_TRIM = 0.004;
static const double FADE_MS = 3.0;

static double window(double x) {  // Blackman-Harris, -1..1
    const double t = (x + 1) * PI;
    return 0.35875 - 0.48829 * cos(t) + 0.14128 * cos(2 * t) - 0.01168 * cos(3 * t);
}

void SndOutQueue::reset(double device_rate) {
    rate_ = device_rate;
    ratio_ = SND_OUT_RATE / device_rate;
    if (tableFor_ != device_rate) {
        tableFor_ = device_rate;
        const double cut = ratio_ > 1 ? 0.94 / ratio_ : 0.94;
        for (int p = 0; p <= PHASES; p++) {
            double sum = 0, v[TAPS];
            for (int i = 0; i < TAPS; i++) {
                const double x = i - (TAPS / 2 - 1) - (double) p / PHASES, a = PI * x * cut;
                v[i] = (fabs(x) < 1e-9 ? 1 : sin(a) / a) * (fabs(x) < TAPS / 2 ? window(x / (TAPS / 2)) : 0);
                sum += v[i];
            }
            for (int i = 0; i < TAPS; i++) table_[p][i] = (float) (v[i] / sum / 32768.0);
        }
    }
    read_ = seen_ = written_;
    part_ = 0;
    playing_ = ranDry_ = false;
    fade_ = 0;
    dryFor_ = since_ = 0;
    startIn_ = -1;
    low_ = 1e9;
    last_[0] = last_[1] = 0;
}

void SndOutQueue::push(const int16_t (*frames)[2], int count) {
    uint32_t w = written_;
    for (int i = 0; i < count; i++, w++) memcpy(ring_[w % SIZE], frames[i], 4);
    __atomic_store_n(&written_, w, __ATOMIC_RELEASE);
}

void SndOutQueue::frame_at(double from, float *left, float *right) const {
    const uint32_t whole = (uint32_t) from;
    const double phase = (from - whole) * PHASES;
    const int p = (int) phase;
    const float b = (float) (phase - p), a = 1 - b;
    float l = 0, r = 0;
    for (int i = 0; i < TAPS; i++) {
        const int16_t *s = ring_[(read_ + whole + i) % SIZE];
        const float k = table_[p][i] * a + table_[p + 1][i] * b;
        l += s[0] * k;
        r += s[1] * k;
    }
    *left = l;
    *right = r;
}

void SndOutQueue::remember(double uneven) {
    if (uneven > MAX_UNEVEN_MS) uneven = MAX_UNEVEN_MS;
    if (uneven > worst_[span_]) worst_[span_] = uneven;
    uneven_ = 0;
    for (double w : worst_)
        if (w > uneven_) uneven_ = w;
}

// A step's sound has arrived since the last pull. low_ is what was left just before.
void SndOutQueue::step_arrived() {
    if (low_ > 1e8) return;
    const double low = low_;
    low_ = 1e9;
    // Two steps at once lift the level for good. That is no unevenness, so the average follows at once.
    if (low - left_ > 12) left_ = low;
    left_ += (low - left_) * 0.04;  // about 0.4 s
    if (++steps_ >= SPAN) {
        steps_ = 0;
        span_ = (span_ + 1) % SPANS;
        worst_[span_] = 0;
    }
    remember(left_ - low);
    const double over = left_ - (uneven_ + SAFE_MS);
    trim_ += over * 0.000001;
    trim_ = trim_ > MAX_TRIM ? MAX_TRIM : trim_ < -MAX_TRIM ? -MAX_TRIM : trim_;
    double pull = over * PULL_PER_MS;
    pull = pull > MAX_PULL ? MAX_PULL : pull < -MAX_PULL ? -MAX_PULL : pull;
    speed_ = 1 + trim_ + pull;
}

void SndOutQueue::pull(float (*out)[2], int count) {
    const uint32_t written = __atomic_load_n(&written_, __ATOMIC_ACQUIRE);
    const double per_ms = SND_OUT_RATE / 1000, fade = 1000 / (FADE_MS * rate_);
    const bool arrived = written != seen_;
    seen_ = written;
    if (written - read_ > SIZE - 1024) read_ = written - (TAPS + 600);  // nobody pulled for a long time
    const int have = (int) (written - read_) - TAPS;

    since_ = arrived ? 0 : since_ + count * 1000 / rate_;
    if (!playing_) {
        // Begin, or go on after a gap: not at once but after the margin, or the next small delay is a gap again.
        if (arrived && startIn_ < 0) {
            if (ranDry_ && dryFor_ < 200) {
                // A long stall is heard with any margin, so it does not make the margin larger.
                if (dryFor_ < LONG_STALL_MS) remember(uneven_ + (dryFor_ < 2 ? 2 : dryFor_));
                dry_++;
            }
            startIn_ = uneven_ + SAFE_MS;
        }
        if (startIn_ >= 0) startIn_ -= count * 1000 / rate_;
        if (startIn_ < 0 && have > 0 && since_ < 100) {
            const int extra = have - (int) ((uneven_ + SAFE_MS + 1000.0 / 60 - since_) * per_ms);
            if (extra > 0) read_ += extra;  // more came in the meantime
            playing_ = true;
            ranDry_ = false;
            startIn_ = -1;
            dryFor_ = 0;
            left_ = uneven_ + SAFE_MS;
            low_ = 1e9;
        }
    } else if (arrived) {
        step_arrived();
        // Several steps at once after a stall. Changing the speed would take many seconds.
        const double extra = have / per_ms - (uneven_ + SAFE_MS) - 1000.0 / 60 - 25;
        if (extra > 0 && count >= 64) {
            const double jump = floor((extra + 25) * per_ms);
            const int n = count < 256 ? count : 256;
            for (int i = 0; i < n; i++) {  // blend into the later place
                float l0, r0, l1, r1;
                frame_at(part_ + i * ratio_, &l0, &r0);
                frame_at(part_ + i * ratio_ + jump, &l1, &r1);
                const float t = (float) (i + 1) / n;
                gain_ += (volume_ - gain_) * 0.002f;
                out[i][0] = last_[0] = (l0 + (l1 - l0) * t) * gain_;
                out[i][1] = last_[1] = (r0 + (r1 - r0) * t) * gain_;
            }
            const double at = part_ + n * ratio_ + jump;
            read_ += (uint32_t) at;
            part_ = at - floor(at);
            left_ = uneven_ + SAFE_MS;
            low_ = 1e9;
            skipped_++;
            out += n;
            count -= n;
        }
    }

    const double step = ratio_ * speed_;
    for (int i = 0; i < count; i++) {
        if (playing_ && (int) (written - read_) < TAPS + 1) playing_ = false, ranDry_ = true, startIn_ = -1;
        float l = last_[0], r = last_[1];
        if (playing_) {
            frame_at(part_, &l, &r);
            part_ += step;
            const uint32_t whole = (uint32_t) part_;
            read_ += whole;
            part_ -= whole;
            gain_ += (volume_ - gain_) * 0.002f;
            fade_ = fade_ + fade < 1 ? fade_ + fade : 1;
            l *= gain_ * (float) fade_;
            r *= gain_ * (float) fade_;
        } else {
            l *= 1 - (float) fade;  // the last value fades away
            r *= 1 - (float) fade;
            fade_ = 0;
            dryFor_ += 1000 / rate_;
        }
        out[i][0] = last_[0] = l;
        out[i][1] = last_[1] = r;
    }
    if (playing_) {
        const double left = ((int) (written - read_) - TAPS) / per_ms;
        if (left < low_) low_ = left;
    }
}

void SndOutQueue::get_stats(SndOutStats *s) const {
    s->queue_ms = (float) (left_ + TAPS / 2 * 1000.0 / SND_OUT_RATE);
    s->target_ms = (float) (uneven_ + SAFE_MS);
    s->speed = (float) speed_;
    s->dry = dry_;
    s->skipped = skipped_;
}
