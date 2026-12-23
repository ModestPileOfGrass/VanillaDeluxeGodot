// The few things the link needs from the operating system. link_win.cpp is Windows; Linux gets its own file with
// memfd, futex and posix_spawn, nothing else has to change.
#pragma once
#include <stddef.h>
#include <stdint.h>

int64_t link_now(void);         // time stamps, the same clock in both processes
int64_t link_clock_rate(void);  // counts per second

// A piece of memory both processes see. It has no name, only the started process gets it.
struct LinkMap {
    void *handle = nullptr;
    void *data = nullptr;
    size_t size = 0;
};
bool link_map_create(LinkMap *m, size_t size);
bool link_map_open(LinkMap *m, uint32_t handle, size_t size, bool writable);
void link_map_close(LinkMap *m);

// A counter in shared memory plus an event. The waiting side looks at the counter for `spin_us` microseconds, then
// sleeps. The other side only calls the system when somebody sleeps.
bool link_event_create(void **event);
void link_event_open(void **event, uint32_t handle);
void link_event_close(void **event);
void link_signal(volatile uint32_t *counter, uint32_t value, volatile uint32_t *sleeps, void *event);
enum LinkWait { LINK_WAIT_OK, LINK_WAIT_ENDED, LINK_WAIT_TIMEOUT };
// Waits until *counter == value. other: process that must stay alive.
LinkWait link_wait(volatile uint32_t *counter, uint32_t value, volatile uint32_t *sleeps, void *event, void *other,
                   uint32_t spin_us, uint32_t timeout_ms);

// The core process. It shows no window, cannot outlive this one and gets only the handles it needs.
struct LinkProcess {
    void *handle = nullptr;
    void *job = nullptr;
    void *log = nullptr;
    uint32_t id = 0;
};
// program, log_file: UTF-16 paths. The command line gets the handles in this order, then number, then a handle to this
// process, all hexadecimal.
bool link_process_start(LinkProcess *p, const wchar_t *program, const wchar_t *log_file, void *const *handles, int count,
                        uint32_t number, char *error, size_t error_size);
bool link_process_running(LinkProcess *p, uint32_t *exit_code);
uint32_t link_process_work(LinkProcess *p);  // processor time it has had so far, in ms
void link_process_end(LinkProcess *p, uint32_t wait_ms);  // waits, then ends it by force

// Core side
void *link_open_parent(uint32_t handle);
void link_quiet_process(void);  // no crash windows, steady scheduling
void link_reserve(uint32_t from, uint32_t to);  // nothing else may be placed there
