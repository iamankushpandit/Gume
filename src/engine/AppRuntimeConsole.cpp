// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include "engine/AppCapabilities.h"
#include "engine/ConsoleReply.h"
#include "engine/ConsoleText.h"
#include "engine/PinTries.h"
#include "hal/PhoneLink.h"
#include "hal/PowerMonitor.h"

using namespace ConsoleText;

/* THE SERIAL CONSOLE: ONE READER, ONE TABLE, ONE REPLY GRAMMAR.
 *
 * A bench of boards used to be configured by hand -- profiles, theme,
 * brightness, Nearby, Wi-Fi -- through a resistive touchscreen after every
 * flash. tools/configure_boards.py now does it from one config file, over the
 * line protocol `identify?` introduced. This is also the first piece of the
 * layered design being planned (docs/FRAMEWORK_PLAN.md on the platform-
 * separation branch): a shell that calls the same services the UI does, so
 * nothing is reachable only through the glass. So it is built to grow:
 *
 *   ONE READER   tickSerialQuery(): a fixed buffer, at most
 *                CONSOLE_BYTES_PER_FRAME bytes a loop, split into argv with
 *                "double quotes" grouping a value that has spaces in it.
 *   ONE TABLE    consoleTable(): name, usage, help, capability, argument
 *                counts, handler. `help` is derived from it. A new command is
 *                a row, never another string match. Settings have their own
 *                table behind `get`/`set` (AppRuntimeConsoleSettings.cpp).
 *   ONE GRAMMAR  every command answers with exactly one line:
 *                  ok key="value" ...
 *                  err <code> <message>
 *                so every tool parses every command the same way.
 *
 * The entities, and what each supports:
 *
 *   device    identify                          read
 *   settings  get [key] / set <key> <value>     read, update (every key)
 *   wifi      wifi "name" "pw" / wifi clear     create/update, delete;
 *                                               read is get's wifi flag
 *   profiles  profiles / profile-add / profile-rename / profile-remove
 *   games     games [slot] / game <slot|all> <id> on|off   (per player)
 *   levels    level <id>[:<track>] [<level>]    read, update (active player)
 *   cards     wasm [<name>|stop|log|clear]      bare list open, the rest
 *             / wasm-put                        gated (GUME_CARD_GAMES;
 *                                               AppRuntimeWasm.cpp)
 *   session   unlock <PIN> / lock / help [command]
 *
 * Aliases kept because tools on dev already send them: `identify?`,
 * `settings` and `settings?` (the last two mean `get`).
 *
 * Four rules, each the reason for code below:
 *
 *   - READS OF THE DEVICE ARE OPEN; WRITES, AND READS OF PLAYER DATA, NEED
 *     THE ADMIN PIN. The gate is one function, needsUnlock(), keyed on the
 *     row's capability, so a new row cannot forget it. `profiles` lists
 *     names, and `level` reads how far a player has got, so both carry
 *     APP_CAP_PROFILES and are gated like a write. A row whose bare form
 *     only reads says so itself (ConsoleCommand::bareIsRead): `wasm` lists
 *     the apps folder openly, and running, stopping, clearing or putting a
 *     game from a card needs the PIN (APP_CAP_CARD_GAMES).
 *     CLAUDE.md: any route to admin powers needs the PIN. Three wrong
 *     guesses make every try wait 30 seconds (PinTries.h), and the count is
 *     the one phones' PINs go into too, so switching between the cable and a
 *     phone gains a guesser nothing.
 *   - THE SAME DOORS AS THE SCREENS. Each change is the Board setter the
 *     Settings/Wi-Fi/Profiles screens call, with the same refusals, and then
 *     whatever screen is showing the old value repaints.
 *   - NOTHING PERSONAL COMES BACK UNASKED. `get` is settings only; a password
 *     is never echoed; the line buffer is wiped after every command. Serial
 *     logs get pasted into public issues.
 *   - NOT ACTIVITY. Nothing here is told to idle_ (IdleClock.h), so setting up a
 *     bench does not keep screens awake or disturb what another agent is
 *     testing, and a sleeping board stays asleep (Board::setBrightness()).
 *     The one exception opens a screen: `wasm <name>` wakes the console first,
 *     as a touch does, and stops at the lock screen (wakeForCommand()).
 *
 * Serial only. A console over Wi-Fi or BLE would be a new outbound flow under
 * the closed privacy list, not an extension of this one.
 *
 * Deliberately absent: factory reset, reading or clearing scores, changing
 * the admin PIN or which profile is admin, peer labels. Each is a decision
 * for the maintainer, not a convenience.
 *
 * Cost: one Serial.available() a loop when idle. A command is rare and may
 * take a few milliseconds (an NVS write, a reply draining); it never runs per
 * frame. */
namespace {

constexpr size_t LINE_CAP = 128;             // `wifi "<32>" "<63>"` fits
constexpr int CONSOLE_BYTES_PER_FRAME = 64;
constexpr size_t CONSOLE_REPLY_CAP = 1024;    // `power`, the longest reply, in one write (ConsoleReply.h)
constexpr size_t MAX_ARGS = 5;
constexpr uint32_t UNLOCK_MS = 120000;
constexpr size_t SSID_MAX = 32;              // 802.11
// Not PASS_MAX: POSIX reserves that name for getpass(), and Android's
// <limits.h> defines it as a macro, which would rewrite this constant.
constexpr size_t PASSPHRASE_MAX = 63;        // WPA2 passphrase

// Changes the device, or reads player data. Device status reads are open.
constexpr uint32_t GATED_CAPS = APP_CAP_DEVICE_SETTINGS | APP_CAP_NETWORK |
                                APP_CAP_PROFILES | APP_CAP_SCORES |
                                APP_CAP_FACTORY_RESET | APP_CAP_CARD_GAMES;

char lineBuf[LINE_CAP];
size_t lineLen = 0;
bool lineOverlong = false;

bool unlocked = false;
uint32_t unlockedUntilMs = 0;

bool needsUnlock(uint32_t capability) { return (capability & GATED_CAPS) != 0; }

bool needsUnlock(uint32_t capability, bool bareIsRead, int nargs) {
    if (nargs == 0 && bareIsRead) return false;
    return needsUnlock(capability);
}

struct Alias { const char* spelled; const char* means; };
constexpr Alias ALIASES[] = {
    {"identify?", "identify"},
    {"settings", "get"},
    {"settings?", "get"},
};

}  // namespace

/* THE TABLE. Order is the order `help` lists them in. argsMin/argsMax count
 * the arguments after the command name, and are checked before a handler
 * runs, so no handler re-validates its argument count. */
const BrainoApp::ConsoleCommand* BrainoApp::consoleTable(size_t& count) {
    static const ConsoleCommand TABLE[] = {
        {"identify", "identify", "which board and firmware this is",
         APP_CAP_DEVICE_STATUS, 0, 0, &BrainoApp::cmdIdentify},
        {"power", "power", "where the battery went: draw now, and cost per state",
         APP_CAP_DEVICE_STATUS, 0, 0, &BrainoApp::cmdPower},
        {"get", "get [key]", "device settings; with a key, its value and choices",
         APP_CAP_DEVICE_STATUS, 0, 1, &BrainoApp::cmdGet},
        {"set", "set <key> <value>", "change a device setting (keys: get)",
         APP_CAP_DEVICE_SETTINGS, 2, 2, &BrainoApp::cmdSet},
        {"wifi", "wifi \"<name>\" \"<password>\" | wifi clear", "the Wi-Fi network",
         APP_CAP_NETWORK, 1, 2, &BrainoApp::cmdWifi},
        {"profiles", "profiles", "list players by slot",
         APP_CAP_PROFILES, 0, 0, &BrainoApp::cmdProfiles},
        {"profile-add", "profile-add \"<name>\"", "add a player",
         APP_CAP_PROFILES, 1, 1, &BrainoApp::cmdProfileAdd},
        {"profile-rename", "profile-rename <slot> \"<name>\"", "rename a player",
         APP_CAP_PROFILES, 2, 2, &BrainoApp::cmdProfileRename},
        {"profile-remove", "profile-remove <slot>", "delete a player and their data",
         APP_CAP_PROFILES, 1, 1, &BrainoApp::cmdProfileRemove},
        {"games", "games [slot]", "every game id; with a slot, the ones that player has off",
         APP_CAP_PROFILES, 0, 1, &BrainoApp::cmdGames},
        {"game", "game <slot|all> <game-id> on|off [unsigned]",
         "show or hide a game for a player; unsigned gives one from a card that Braino has not signed",
         APP_CAP_PROFILES, 3, 4, &BrainoApp::cmdGame},
        {"look", "look <slot> [theme|saver <name>|console]",
         "a player's own theme and saver; console for the console's",
         APP_CAP_PROFILES, 1, 3, &BrainoApp::cmdLook},
        {"level", "level <game-id>[:<track>] [<level>]",
         "the active player's level in a game; with a level, set it",
         APP_CAP_PROFILES, 1, 2, &BrainoApp::cmdLevel},
        {"notice", "notice \"<words>\"", "show the words as a notice, to look at the strip",
         APP_CAP_DEVICE_SETTINGS, 1, 1, &BrainoApp::cmdNotice},
        {"lights", "lights [<step>|off]", "blink every light the firmware drives, one at a time",
         APP_CAP_DEVICE_SETTINGS, 0, 1, &BrainoApp::cmdLights},
#if GUME_CARD_GAMES
        {"wasm", "wasm [<name> | stop | log <name> | clear <name>]",
         "games from a card: list (open), run, stop, read the measurements",
         APP_CAP_CARD_GAMES, 0, 2, &BrainoApp::cmdWasm, true},
        {"wasm-put", "wasm-put <name> <offset> <hex>",
         "write part of <name>.wasm into the apps folder, from the cable",
         APP_CAP_CARD_GAMES, 3, 3, &BrainoApp::cmdWasmPut},
#endif
        {"unlock", "unlock <admin PIN>", "allow changes for two minutes",
         APP_CAP_NONE, 1, 1, &BrainoApp::cmdUnlock},
        {"lock", "lock", "stop allowing changes",
         APP_CAP_NONE, 0, 0, &BrainoApp::cmdLock},
        {"help", "help [command]", "list commands, or describe one",
         APP_CAP_NONE, 0, 1, &BrainoApp::cmdHelp},
    };
    count = sizeof(TABLE) / sizeof(TABLE[0]);
    return TABLE;
}

void BrainoApp::tickSerialQuery() {
    /* Every reply goes out a line in one write (ConsoleReply.h), so a line
     * another task logs meanwhile cannot land inside it. Static: the console
     * runs on the loop, one command at a time. */
    static WholeLines<Print, CONSOLE_REPLY_CAP> reply(Serial);
    PinTries::shared().waiting(millis());   // lets go of a wait that is over
    for (int budget = CONSOLE_BYTES_PER_FRAME; budget > 0 && Serial.available() > 0;
         --budget) {
        const int c = Serial.read();
        if (c < 0) break;
        if (c == '\r' || c == '\n') {
            if (lineOverlong) {
                reply.println("err toolong line over 127 characters");
            } else if (lineLen > 0) {
                lineBuf[lineLen] = '\0';
                runConsoleLine(lineBuf, reply);
            }
            reply.finish();
            // Wipe every time: this buffer may just have held a password.
            memset(lineBuf, 0, sizeof(lineBuf));
            lineLen = 0;
            lineOverlong = false;
            continue;
        }
        if (lineLen < LINE_CAP - 1) {
            lineBuf[lineLen++] = static_cast<char>(c);
        } else {
            lineOverlong = true;
        }
    }
}

void BrainoApp::runConsoleLine(char* line, Print& out) {
    char* argv[MAX_ARGS] = {};
    const int argc = tokenize(line, argv, MAX_ARGS);
    if (argc < 0) { out.println("err syntax unterminated quote or too many arguments"); return; }
    if (argc == 0) return;

    const char* name = argv[0];
    for (const Alias& a : ALIASES) {
        if (strcmp(name, a.spelled) == 0) { name = a.means; break; }
    }

    size_t count = 0;
    const ConsoleCommand* table = consoleTable(count);
    for (size_t i = 0; i < count; ++i) {
        const ConsoleCommand& cmd = table[i];
        if (strcmp(name, cmd.name) != 0) continue;

        const int nargs = argc - 1;
        if (nargs < cmd.argsMin || nargs > cmd.argsMax) {
            out.printf("err usage %s\n", cmd.usage);
            return;
        }
        if (needsUnlock(cmd.capability, cmd.bareIsRead, nargs)) {
            const uint32_t now = millis();
            if (unlocked && !before(now, unlockedUntilMs)) unlocked = false;
            if (!unlocked) { out.println("err locked unlock with the admin PIN first"); return; }
            unlockedUntilMs = now + UNLOCK_MS;   // each command keeps it open
        }
        (this->*cmd.run)(nargs, argv + 1, out);
        return;
    }
    out.println("err unknown command -- try help");
}

void BrainoApp::cmdIdentify(int, char**, Print& out) { replyIdentify(out); }

void BrainoApp::cmdPower(int, char**, Print& out) { PowerMonitor::printReply(out); }

/* Derived from the table, never hand-written: a command cannot exist without
 * appearing here, or appear here without existing. */
void BrainoApp::cmdHelp(int argc, char** argv, Print& out) {
    size_t count = 0;
    const ConsoleCommand* table = consoleTable(count);
    if (argc == 1) {
        for (size_t i = 0; i < count; ++i) {
            if (strcmp(argv[0], table[i].name) == 0) {
                /* bare_gated: whether the command with no arguments needs
                 * the PIN too; it differs from gated only for a bareIsRead
                 * row. */
                out.printf("ok usage=\"%s\" help=\"%s\" gated=\"%d\" bare_gated=\"%d\"\n",
                           table[i].usage, table[i].help,
                           (int)needsUnlock(table[i].capability),
                           (int)needsUnlock(table[i].capability, table[i].bareIsRead, 0));
                return;
            }
        }
        out.println("err unknown command -- try help");
        return;
    }
    out.print("ok commands=\"");
    for (size_t i = 0; i < count; ++i) {
        out.print(table[i].name);
        if (i + 1 < count) out.print(' ');
    }
    out.println('"');
}

void BrainoApp::cmdUnlock(int, char** argv, Print& out) {
    const uint32_t now = millis();
    PinTries& tries = PinTries::shared();
    if (tries.waiting(now)) {
        out.printf("err lockout try again in %lus\n", (unsigned long)tries.secondsLeft(now));
        return;
    }
    /* No admin profile means nobody holds admin, so a PIN left in NVS must
     * not grant it here either. */
    if (board_.adminProfileIndex() == Board::GUEST_INDEX) {
        out.println("err noadmin this device has no admin profile");
        return;
    }
    uint16_t pin = 0;
    if (fourDigits(argv[0], pin) && board_.verifyAdminPin(pin)) {
        unlocked = true;
        unlockedUntilMs = now + UNLOCK_MS;
        tries.right();
        out.printf("ok unlocked=\"%lu\"\n", (unsigned long)(UNLOCK_MS / 1000));
        return;
    }
    unlocked = false;
    tries.wrong(now);
    out.println("err pin wrong PIN");
}

#if GUME_CARD_GAMES
/* For a row that answers anybody and says more to the administrator. */
bool BrainoApp::cableUnlocked() { return unlocked && before(millis(), unlockedUntilMs); }
#endif

void BrainoApp::cmdLock(int, char**, Print& out) {
    unlocked = false;
    out.println("ok locked=\"1\"");
}

void BrainoApp::cmdWifi(int argc, char** argv, Print& out) {
    if (PhoneLink::groupGameUp()) {
        out.println("err refused a group game is being played: end it first");
        return;
    }
    if (argc == 1) {
        if (strcmp(argv[0], "clear") != 0) {
            out.println("err usage wifi \"<name>\" \"<password>\" | wifi clear");
            return;
        }
        (void)PhoneLink::leaving("");   // phones on it are told first
        board_.clearWifiCredentials();
        repaintAfterConsoleChange();
        out.println("ok wifi=\"0\"");
        return;
    }
    const size_t ls = strlen(argv[0]);
    const size_t lp = strlen(argv[1]);
    if (ls == 0 || ls > SSID_MAX || lp > PASSPHRASE_MAX) {
        out.println("err range name 1..32 characters, password 0..63");
        return;
    }
    /* Phones on the network this leaves are told first, and it is joined now:
     * left for the next time the clock wants one, it would go from under them
     * some time later with nobody told. */
    (void)PhoneLink::leaving(argv[0]);
    board_.setWifiCredentials(argv[0], argv[1]);
    board_.joinChosenNetwork();
    repaintAfterConsoleChange();
    out.println("ok wifi=\"1\"");   // never the name, never the password
}

/* The panel is showing the value that just changed. A console command is
 * rare, so a full repaint is simply the right answer here. Only a live screen
 * repaints; the saver, sleep and the lock screen hand back through
 * resumeUnderlyingScreen(), which already repaints. */
void BrainoApp::repaintAfterConsoleChange() {
    if (view_ == View::Game && activeGame_) {
        activeGame_->requestRender();
    }
}
