// The display's side of LINK_RUN: the game runs on its own clock in its own process, this side only picks the picture that
// belongs to the moment it draws. Nothing here waits for the game.
#pragma once
#include "link_client.h"

enum LinkRun { LINK_RUN_OFF, LINK_RUN_ON, LINK_RUN_HOLD };
// show: see AheadConfig.show in core/platform/ahead.h. 2 = run-ahead. Can be called again to change show, pictures or hold.
bool link_run(LinkRun mode, int show, const LinkWish *wish);
bool link_is_running_free(void);

// The buttons as they are now, with the time they were read. Any thread, one at a time per caller: a lock is inside.
// Writes them to the game only when something changed, and wakes it.
void link_input(const uint32_t pad[4], int touch_x, int touch_y, int64_t time);

struct LinkMoment {
    const LinkFrame *frame;   // stays valid until the next call; link_frame() returns the same one
    bool fresh;               // another picture than at the last call
    double share;             // draw prev + (now - prev) * share
    int steer_count;          // and add these to the places of the objects (AheadSteer)
    AheadSteer steer[AHEAD_STEER];
    int64_t press_time;       // not 0: the first frame that shows the press read at this time
};
// Call once per drawn frame, as late as possible. time: the moment to show, normally link_now().
// Returns false when there is no picture yet or the game has ended (link_error()).
bool link_moment(int64_t time, LinkMoment *out);

// Online: where to draw everything in the frame that link_moment() just chose, see core/platform/partner_view.h.
// Returns the number of entries, 0 = not online. ms: time since the last drawn frame.
int link_partner(double ms, const ViewActor **out);
void link_partner_results(ActorResult out[2]);
void link_partner_rules(const PartnerRules *rules);
// The partner's models as they stand after `step` (see LinkPast), copied. False = not kept.
bool link_partner_models(uint32_t step, LinkPast *out);
