#pragma once

/* WHY THE WI-FI STATION IS AWAY. Pure and header-only:
 * test/host/wifi_away_test.cpp.
 *
 * Three things put it away: the panel's sleep, a game from a card, which has
 * the memory, and RadioDuty where the station is on demand. They cover one
 * another -- a console left with a card game open goes to sleep and is woken
 * -- and the station must come back when the last of them is over and not
 * before: brought back by the wake, it would take from the game memory the
 * game is using. So each says it wants it away and each says when it does
 * not, and nobody asks who began. */

#include <stdint.h>

class WifiAway {
public:
    enum Why : uint8_t { Sleep = 1, CardGame = 2, Duty = 4, Any = 7 };

    bool away() const { return why_ != 0; }
    void want(Why why) { why_ = static_cast<uint8_t>(why_ | why); }
    /* True when that was the last reason: it may come back now. */
    bool over(Why why) {
        const bool was = away();
        why_ = static_cast<uint8_t>(why_ & ~why);
        return was && !away();
    }

private:
    uint8_t why_ = 0;
};
