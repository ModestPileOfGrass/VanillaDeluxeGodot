// "Test my connection": how likely is a direct connection to a friend? Judged from what a few STUN servers and the own
// router say. Plain words, no addresses.
#pragma once
#include <string>
#include "hub.h"
#include "upnp.h"

namespace net {

struct Check {
    bool done = false;
    const char *verdict = "";      // "good", "likely", "hard", "blocked", "" = still testing
    std::string text;
};
// since: when the test began. Finished after at most 9 seconds.
Check check_connection(const Hub &hub, const Upnp &router, Micros since, Micros now);

}  // namespace net
