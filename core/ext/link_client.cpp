#include "link_client.h"
#include <atomic>
#include <stdio.h>
#include <string.h>
#include "link_os.h"

static LinkMap memory_map, rom_map;
static LinkMemory *mem;
static void *request_event, *answer_event;
static LinkProcess process;
static uint32_t number;       // of the last command
static int64_t sent;
static bool alive, open_command;
static const LinkFrame *pinned;  // see link_pin
static char error_text[1200];

static struct { double step, step_max, exchange, exchange_max; uint32_t count; } timing;

bool link_running(void) { return alive; }
const char *link_error(void) { return error_text; }
LinkMemory *link_memory(void) { return mem; }

static bool fail(const char *text) {
    snprintf(error_text, sizeof error_text, "%s", text);
    alive = false;
    return false;
}

// The core is gone or does not answer. The memory stays: the last picture and the save data can still be read.
static bool lost(LinkWait why) {
    uint32_t code = 0;
    char text[1200];
    if (mem->status == LINK_FAILED && mem->message[0])
        snprintf(text, sizeof text, "The game stopped: %s", mem->message);
    else if (why == LINK_WAIT_TIMEOUT)
        snprintf(text, sizeof text, "The game does not answer any more.");
    else {
        link_process_running(&process, &code);
        snprintf(text, sizeof text, "The game stopped unexpectedly (code %08x).", code);
    }
    link_process_end(&process, why == LINK_WAIT_TIMEOUT ? 0 : 200);
    return fail(text);
}

static void send(const LinkCommand *c) {
    mem->command = *c;
    sent = link_now();
    open_command = true;
    link_signal(&mem->request, ++number, &mem->core_sleeps, request_event);
}

static const uint32_t LATE_MS = 120000;

static bool receive(uint32_t timeout_ms) {
    open_command = false;
    // A step takes 1 to 3 ms. Looking for a while longer than that saves the wake-up time of a sleeping thread.
    LinkWait w = link_wait(&mem->answer, number, &mem->display_sleeps, answer_event, process.handle, 4000, timeout_ms);
    if (w != LINK_WAIT_TIMEOUT) return w == LINK_WAIT_OK || lost(w);
    // Late is not hung: on a busy PC, after sleep mode or with its memory on the disk the core gets no processor time. The game
    // goes on when it does. Only a core that worked all the time without an answer has a fault, or one that stays away for good.
    const uint32_t before = link_process_work(&process);
    for (uint32_t waited = 0; waited < LATE_MS && link_process_work(&process) - before < timeout_ms; waited += 1000) {
        w = link_wait(&mem->answer, number, &mem->display_sleeps, answer_event, process.handle, 0, 1000);
        if (w != LINK_WAIT_TIMEOUT) return w == LINK_WAIT_OK || lost(w);
    }
    return lost(LINK_WAIT_TIMEOUT);
}

void link_stop(void) {
    pinned = nullptr;
    if (process.handle) {
        if (alive && mem) {
            if (open_command) receive(2000);
            LinkCommand c = {};
            c.type = LINK_QUIT;
            if (alive) send(&c);
            open_command = false;
        }
        link_process_end(&process, 1000);
    }
    link_event_close(&request_event);
    link_event_close(&answer_event);
    link_map_close(&memory_map);
    link_map_close(&rom_map);
    mem = nullptr;
    alive = false;
}

bool link_start(const wchar_t *program, const wchar_t *log, const uint8_t *rom, size_t rom_size, const uint8_t *save,
                size_t save_size, uint32_t muted) {
    link_stop();
    error_text[0] = 0;
    if (!rom_size || rom_size > LINK_ROM_MAX) return fail("The ROM file has a wrong size.");
    if (save_size > LINK_SAVE) return fail("The save data has a wrong size.");
    if (!link_map_create(&memory_map, sizeof(LinkMemory)) || !link_map_create(&rom_map, rom_size) ||
        !link_event_create(&request_event) || !link_event_create(&answer_event)) {
        link_stop();
        return fail("Not enough memory to start the game.");
    }
    mem = (LinkMemory *) memory_map.data;  // new memory is all zero
    mem->magic = LINK_MAGIC;
    mem->version = LINK_VERSION;
    mem->size = sizeof(LinkMemory);
    mem->clock_rate = link_clock_rate();
    mem->reading = LINK_SLOTS;
    mem->rom_size = (uint32_t) rom_size;
    memcpy(rom_map.data, rom, rom_size);
    if (save) memcpy(mem->save, save, save_size);
    mem->save_size = save ? (uint32_t) save_size : 0;
    number = 0;
    timing = {};

    void *const handles[] = {memory_map.handle, rom_map.handle, request_event, answer_event};
    char text[400] = "";
    if (!link_process_start(&process, program, log, handles, 4, (uint32_t) rom_size, text, sizeof text)) {
        link_stop();
        return fail(text);
    }
    alive = true;
    LinkCommand c = {};
    c.type = LINK_BOOT;
    c.muted = muted;
    send(&c);
    if (!receive(15000)) return false;
    if (mem->result != 0) {
        const int result = mem->result;
        link_stop();
        snprintf(text, sizeof text, result == 100 ? "The save data was not accepted." : "The game could not start (result %d).", result);
        return fail(text);
    }
    return true;
}

// ---------------------------------------------------------------- steps
void link_begin(const LinkInput *input, const LinkWish *wish, int count) {
    if (!alive || open_command) return;
    LinkCommand c = {};
    c.type = LINK_STEP;
    c.want = wish->want;
    c.wide_width = wish->wide_width;
    c.muted = wish->muted;
    c.arg[0] = count;
    c.input = *input;
    send(&c);
}

bool link_finish(void) {
    if (!alive || !open_command) return false;
    if (!receive(5000)) return false;
    const double us = 1e6 / (double) mem->clock_rate, all = (double) (link_now() - sent) * us,
                 work = (double) (mem->time_answered - mem->time_seen) * us, extra = all - work;
    timing.step += work, timing.exchange += extra, timing.count++;
    if (work > timing.step_max) timing.step_max = work;
    if (extra > timing.exchange_max) timing.exchange_max = extra;
    return true;
}

bool link_step(const LinkInput *input, const LinkWish *wish, int count) {
    link_begin(input, wish, count);
    return link_finish();
}

void link_pin(const LinkFrame *frame) { pinned = frame; }
void *link_request_event(void) { return request_event; }
bool link_alive(void) {
    if (!alive) return false;
    uint32_t code;
    return link_process_running(&process, &code) ? true : lost(LINK_WAIT_ENDED);
}

const LinkFrame *link_frame(void) {
    if (!mem) return nullptr;
    if (pinned) return pinned;
    const uint32_t slot = mem->newest % LINK_SLOTS;
    mem->reading = slot;
    return mem->frame[slot].number ? &mem->frame[slot] : nullptr;
}

bool link_command(uint32_t type, const int32_t *arg, int args, const LinkWish *wish) {
    if (!alive || open_command) return false;
    LinkCommand c = {};
    c.type = type;
    c.want = wish->want;
    c.wide_width = wish->wide_width;
    c.muted = wish->muted;
    for (int i = 0; i < args && i < 8; i++) c.arg[i] = arg[i];
    send(&c);
    return receive(5000) && mem->result == 0;
}

bool link_net(const char *line, int *result) {
    if (!alive || open_command || strlen(line) >= sizeof mem->net_line) return false;
    memcpy(mem->net_line, line, strlen(line) + 1);
    LinkCommand c = mem->command;   // keeps what the display wants to see
    c.type = LINK_NET;
    send(&c);
    if (!receive(5000)) return false;
    *result = mem->result;
    return true;
}

const char *link_net_status(void) {
    static char text[sizeof mem->net_status[0]];
    static LinkMemory *of;
    if (of != mem) of = mem, text[0] = 0;
    if (!mem) return "";
    for (int tries = 0; tries < 4; tries++) {
        const uint32_t n = mem->net_number;
        std::atomic_thread_fence(std::memory_order_seq_cst);
        if (!n) return "";
        memcpy(text, mem->net_status[n % 2], sizeof text);
        std::atomic_thread_fence(std::memory_order_seq_cst);
        if (mem->net_number - n < 2) break;
    }
    text[sizeof text - 1] = 0;
    return text;
}

bool link_query(uint32_t what, const int32_t *arg, int args) {
    if (!alive || open_command) return false;
    LinkCommand c = {};
    c.type = LINK_QUERY;
    c.arg[0] = (int32_t) what;
    for (int i = 0; i < args && i < 7; i++) c.arg[i + 1] = arg[i];
    send(&c);
    return receive(2000) && mem->result == 0;
}

int link_take_audio(int16_t (*out)[2], int frames) {
    if (!mem) return 0;
    const uint32_t ready = mem->audio_written - mem->audio_taken;
    const uint32_t n = frames < 0 || (uint32_t) frames > ready ? ready : (uint32_t) frames;
    for (uint32_t i = 0; i < n; i++) memcpy(out[i], mem->audio[(mem->audio_taken + i) % LINK_AUDIO], 4);
    mem->audio_taken = mem->audio_taken + n;
    return (int) n;
}

LinkTiming link_timing(bool restart) {
    LinkTiming t = {};
    if (timing.count) {
        t.step = (float) (timing.step / timing.count);
        t.exchange = (float) (timing.exchange / timing.count);
        t.step_max = (float) timing.step_max;
        t.exchange_max = (float) timing.exchange_max;
        t.count = timing.count;
    }
    if (restart) timing = {};
    return t;
}
