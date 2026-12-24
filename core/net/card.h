// The texts that two friends send each other: the invitation of the host and the answer of the friend. As short as possible,
// only letters and digits, so that a double click takes the whole word and no chat program changes it.
#pragma once
#include <string>
#include <vector>
#include "hub.h"

namespace net {

enum { GAME_PORT = 47653, CARD_KEY = 10 };   // the port of the game, always the same when it is free: a router can be told to forward it

struct Card {
    bool answer = false;
    int place = 1;                    // which player the invitation is for, or who answers
    uint8_t key[CARD_KEY] = {};       // invitation: the secret of the room. Never sent over the network
    uint8_t tag = 0;                  // answer: to which room it belongs
    bool open = false;                // the router lets everybody in (UPnP, PCP, or no router at all)
    RouterInfo router;
    uint16_t port = GAME_PORT;        // of the game on that PC
    std::vector<Address> outside;     // IPv4, at most two are written
    std::vector<Address> home;        // IPv4, at most two
    std::vector<Address> six;         // IPv6, at most one
    std::vector<Address> all() const; // everything worth a knock
};

std::string write_card(const Card &c);
enum class CardError { None, NotOurs, Incomplete, OtherVersion };
// Finds the text anywhere in what somebody pasted, for example behind a name and a colon.
CardError read_card(const std::string &text, Card *out);

}  // namespace net
