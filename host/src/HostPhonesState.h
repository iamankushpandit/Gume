// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What the phone link's files share: HostPhones.cpp (the phones, the
 * public calls), HostPhonesMessages.cpp (what each message does),
 * HostPhonesGuard.cpp (what a phone's press may do as it lands),
 * HostPhonesPress.cpp (the presses: typed keys, answers and the touch pad),
 * HostPhonesMove.cpp (the console changing its network under the phones),
 * HostPhonesType.cpp (which key a typed character is), HostPhonesBuzz.cpp
 * (buzzer rounds over a quiz on screen) and HostPhonesOverlay.cpp (what is
 * drawn over the picture).
 * Nothing outside them includes this. */

#include "HostHotspot.h"
#include "HostPhoneServer.h"
#include "HostPhones.h"
#include "HostQr.h"
#include "PhoneJoinCard.h"
#include "PhonePairing.h"
#include "engine/PartyRoom.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

class TFT_eSPI;

namespace HostPhones {
namespace detail {

constexpr uint32_t ANSWER_MS = 10000;        // the buzz winner's time to answer
constexpr uint32_t BETWEEN_ROUNDS_MS = 2000; // after an answer, before the next buzzer
constexpr uint32_t GRID_EVERY_MS = 150;      // how often the screen is read for answers

enum class Phase : uint8_t { Wait, Buzz, Answering, Answered };
inline const char* phaseName(Phase p) {
    switch (p) {
        case Phase::Buzz: return "buzz";
        case Phase::Answering: return "answering";
        case Phase::Answered: return "answered";
        default: return "wait";
    }
}

struct Phone {
    int conn = -1;
    int seat = -1;
    uint32_t token = 0;
    uint16_t held = 0;   // remote keys this phone is holding, a bit each
    uint32_t heardMs = 0; // when it connected, or last said something
    bool paired = false; // typed the code on the television (PhonePairing.h): its remote is taken
};

struct Box { int16_t x0, y0, x1, y1; };

extern KeyFn keyFn;
extern bool on;
extern std::mutex netLock;          // the network, filled in by the starting thread
extern HostHotspot::Network net;
extern std::atomic<bool> netReady;  // that thread is done: with a network, or with none
extern HostQr::Code qr;
extern HostQr::Code qrPage;         // the page, beside a hotspot code that does not lead to it
extern std::string url;             // empty until it is done, and where no phone could open it

extern std::vector<Phone> phones;
extern Party::Room room;
extern bool party;
extern Phase phase;
extern int answerer;                // rank in the buzz order now answering
extern uint32_t phaseUntilMs;
extern PhoneJoinCard::Card joinCard; // the join card, asked for or raised by the console
extern uint32_t lastNow;
extern int16_t topOfScreen;         // the highest control below the header, logical
extern int16_t headerLeftEnd;       // right edge of the top bar's controls, logical; 0 with no top bar
extern int16_t headerY0, headerY1;  // that last header control's top and bottom
extern int16_t screenW;             // the panel's logical width
extern int shownSecond;             // the answer clock's second on the badge
extern Box grid[4];                 // the quiz's four answers, once quizNow() said there is one
extern bool gridShown;              // quizNow(), as tick() last asked
extern uint32_t wantGen;            // what is drawn over the picture changed when this moves
extern Box cardStops[2];            // the join card's Party games and Close, logical
extern int cardStopCount;
extern bool cardParty;              // the first of them is Party games

/* HostPhonesMessages.cpp */
extern PhonePairing pairing;        // the code on the television, and the keys it earned
extern PhoneLink::Use used;         // what phones and the console's own controls did since takeUse() last asked
void handle(const HostPhoneServer::Event& e, uint32_t now);   // one message, or a phone gone
void sendYou(const Phone& p);       // its seat, and whether it is the remote
void releaseKeys(Phone& p);         // let go of every key it holds
void setParty(bool want);           // group mode on or off

void changed();
std::string jsonText(const char* s);
void sendState();
/* HostPhonesMove.cpp: the console changes its network under the phones. */
std::string askJson(const Phone& p);   // the question, for a phone that may answer it
void sayAnswer(bool yes);
bool questionUp();                     // it asks just now: no card goes over that
bool mayOpenGames(uint32_t now);       // not while it asks, nor while phones are told
std::string joinFirst();               // the network a phone has to join before the code is any use to it
void tickMove(uint32_t now);
bool coveredAt(uint32_t now);       // a group game or the join card has the screen

/* HostPhonesGuard.cpp: what a phone's press may do as it lands. */
extern TFT_eSPI* screen;            // the panel, as tick() was last given it
extern bool buttonHeld;             // a contact that is the phones' until it lifts (claims())
void watchScreen(TFT_eSPI* panel);  // before a frame's messages
bool panelDark();                   // the console is asleep: nothing on its screen can be seen
void endPresses();                  // drop what phones have sent and not yet pressed
bool pinWaiting();                  // three wrong PINs, and the wait is running
bool mayType();                     // the next typed key may be pressed
bool quizNow();                     // a game is up with a quiz's four answers: fills in grid
bool answerMayLand(uint32_t now);   // quizNow(), and nothing is over it

/* HostPhonesBuzz.cpp */
bool readGrid(TFT_eSPI* panel, Box out[4]);
void stepParty(uint32_t now);
std::string partyLine();

/* HostPhonesPress.cpp: what phones type, answer and touch, held for whole
 * frames of the firmware's. */
void pressAt(int16_t x, int16_t y);            // a typed key
void pressAnswer(int which);                   // a group's answer, 0 to 3
void touch(bool down, int x1000, int y1000);   // 0..1000 across and down the screen
void dropPresses();                            // let go of all of it, waiting or down

/* HostPhonesType.cpp: typing on the screen's keyboard. */
void typeText(const std::string& text);   // '\b' deletes, '\n' presses JOIN or OK
void typeNext();                           // the next key of it, found on the screen as it is now
void clearTyping();                        // drop what has been typed and not yet pressed
const char* remoteMode();                  // "pad", "text", "digits" or "touch"
std::string lookJson();                    // the console's theme and language, for the page
void panelSize(int& w, int& h);           // logical, for the touch pad's shape
void tickTyping(uint32_t now);             // now and then: what the phones should offer

}   // namespace detail
}   // namespace HostPhones
