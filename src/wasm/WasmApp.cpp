// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The WebAssembly spike's screen, its host API and its measurements. See
 * WasmApp.h, and wasm/braino.h for the API as an app sees it. */

#if GUME_CARD_GAMES

#include "wasm/WasmApp.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include "hal/Board.h"
#include "hal/Watchdog.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "wasm3.h"
#include "m3_env.h"   // M3Runtime::memoryLimit, m3_Malloc

#include "engine/NearbyPlay.h"
#include "ui/Renderer.h"
#include "ui/Lang.h"
#include "ui/Ui.h"
#include <mbedtls/sha256.h>

#include "wasm/CardBench.h"
#include "wasm/CardCalls.h"
#include "wasm/CardFiles.h"
#include "wasm/CardGame.h"
#include "wasm/PieceGame.h"
#include "wasm/WasmBudget.h"
#include "wasm/WasmDepth.h"
#include "wasm/WasmFiles.h"
#include "wasm/WasmGuard.h"
#include "wasm/WasmStack.h"
#include "wasm/WasmRun.h"
#include "wasm/WasmShelf.h"

namespace WasmRun {

Run run;
const char* appName = "stress";

/* ---- the log --------------------------------------------------------- */

namespace {

/* Every line goes to the serial port; on a bench it is kept for the file
 * too, stamped, as far as WasmLog::Book allows. `last`: the run's last
 * line, which may use the room kept back for it. */
void sayLine(bool last, const char* fmt, va_list ap) {
    /* The tag and the line in one buffer, written once: in two writes the
     * power task's line could land between them. */
    static constexpr char TAG[] = "[wasm] ";
    constexpr size_t TAG_LEN = sizeof(TAG) - 1;
    char tagged[TAG_LEN + 200];
    memcpy(tagged, TAG, TAG_LEN);
    char* const line = tagged + TAG_LEN;
    constexpr int LINE_SIZE = 200;
    int n = vsnprintf(line, LINE_SIZE - 1, fmt, ap);
    if (n < 0) return;
    if (n > LINE_SIZE - 2) n = LINE_SIZE - 2;
    line[n++] = '\n';
    line[n] = 0;
    Serial.write(reinterpret_cast<const uint8_t*>(tagged), TAG_LEN + static_cast<size_t>(n));
    if (!run.log.keeps()) return;
    char stamped[212];
    const int stamp = snprintf(stamped, 12, "%8lu ", static_cast<unsigned long>(millis()));
    memcpy(stamped + stamp, line, static_cast<size_t>(n));
    run.log.add(stamped, static_cast<size_t>(stamp + n), last);
}

void lastLine(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void lastLine(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    sayLine(true, fmt, ap);
    va_end(ap);
}

}  // namespace

void logLine(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    sayLine(false, fmt, ap);
    va_end(ap);
}

void closeMark() {
    if (!run.haveMark) return;
    const Mark& m = run.mark;
    if (m.frames == 0) return;
    const uint32_t ms = millis() - m.startMs;
    const float avgFps = m.intervals ? 1e6f * m.intervals / static_cast<float>(m.sumIntervalUs) : 0.0f;
    const float minFps = m.maxIntervalUs ? 1e6f / m.maxIntervalUs : 0.0f;
    const float avgFrame = m.sumFrameUs / 1000.0f / m.frames;
    const float native = m.sumFrameUs ? 100.0f * m.sumNativeUs / m.sumFrameUs : 0.0f;
    logLine("mark %-11s %5lums frames=%lu fps_avg=%.1f fps_min=%.1f frame_ms_avg=%.2f "
            "frame_ms_max=%.2f native=%.0f%% calls/frame=%lu free=%u largest=%u stack_deepest=%u",
            m.name, static_cast<unsigned long>(ms), static_cast<unsigned long>(m.frames), avgFps,
            minFps, avgFrame, m.maxFrameUs / 1000.0f, native,
            static_cast<unsigned long>(m.calls / m.frames), static_cast<unsigned>(ESP.getFreeHeap()),
            static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)),
            static_cast<unsigned>(run.nativeStack ? run.nativeStack - WasmStack::untouched() : 0));
}

}  // namespace WasmRun

using namespace WasmRun;

namespace {

/* The .wasm is read whole and stays in RAM while the app runs: wasm3
 * compiles functions from the bytes and keeps pointing into them. It was a
 * static buffer first, and the console's DRAM segment had no 32 KB to give
 * (the link failed by 34 KB), so it comes from the runtime's own allocator
 * (m3_Malloc) sized to the file, owned by the run and given back by unload()
 * -- the one allocation this screen makes, beside the runtime's. Never larger
 * than WasmBudget::FILE_MAX. */

/* What an app's linear memory may actually occupy. wasm's page is 64 KB and
 * an app declares one; wasm3's memoryLimit allocates only part of it, and
 * every access past that traps as out of bounds. The part is what the app
 * says it uses -- its __heap_base, rounded up to 1 KB (declaredHeapBase())
 * -- and never more than WasmBudget::MEMORY_MAX. The first run on a board asked a flat 48 KB
 * and failed: with the console up, an ESP32 without PSRAM had 46.8 KB of
 * heap free and a largest block of 38.9 KB. */
using WasmBudget::MEMORY_MAX;
/* wasm3's value stack, on the heap. 1 KB is 128 slots, plenty for an
 * app whose calls are a few deep; 4 KB, then 2, were tried first and the heap
 * could not spare it beside the compiled code. */
constexpr uint32_t STACK_BYTES = 1024;
/* On a bench, the log's buffer to <name>.log when WasmLog::Book says it is
 * due: between frames (`playing`) only now and then, at the end of loading
 * and at close whatever is waiting. A product never writes one. */
bool writeLog(bool playing) {
    const uint32_t now = millis();
    if (!run.log.due(now, playing)) return false;
    WasmFiles::appendLog(appName, run.log.data(), run.log.size());
    run.log.written(now);   // written or not: a failed write is not tried again every frame
    return true;
}

void logHeap(const char* when) {
    logLine("heap %s: free=%u min=%u largest=%u stack_left=%u", when,
            static_cast<unsigned>(ESP.getFreeHeap()), static_cast<unsigned>(ESP.getMinFreeHeap()),
            static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)),
            static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
}

constexpr char OUT_OF_MEMORY[] = "out of memory";

void fail(const char* step, const char* what) {
    snprintf(run.error, sizeof(run.error), "%s: %s", step, what ? what : "?");
    if (run.rt) {
        M3ErrorInfo info;
        m3_GetErrorInfo(run.rt, &info);
        if (info.message && info.message[0]) {
            const size_t n = strlen(run.error);
            snprintf(run.error + n, sizeof(run.error) - n, " (%s)", info.message);
        }
    }
    run.ok = false;
    /* Out of memory wherever it ran out: too big for what is free here. */
    if (what == OUT_OF_MEMORY || what == m3Err_mallocFailed || what == m3Err_mallocFailedCodePage) {
        run.ended = Ended::TooBig;
    }
    logLine("error %s", run.error);
}

/* What an allocation can be given, extra memory on the board included.
 * ESP.getFreeHeap() says more, some of it no use to a game (WasmBudget.h,
 * NOT_USABLE). */
uint32_t usableHeap() { return heap_caps_get_free_size(MALLOC_CAP_8BIT); }

/* A game that takes the last of the memory brings down the console, not only
 * itself, so one that cannot fit in what was free as it was opened ends here:
 * asked again each time more of it is known, before the memory for that is
 * taken. By the least it can take, so a game that would fit is never refused;
 * what it does take is seen by enoughLeft(). */
bool mayFit(const WasmBudget::Parts& parts, uint32_t memory, uint32_t free) {
    if (!WasmBudget::cannotFit(parts, memory, free)) return true;
    logLine("budget: needs %u B at the least, of %u free",
            static_cast<unsigned>(WasmBudget::atLeast(parts, memory)), static_cast<unsigned>(free));
    fail("budget", OUT_OF_MEMORY);
    return false;
}
static_assert(sizeof(M3Function) >= WasmBudget::LEAST_FUNCTION, "WasmBudget::LEAST_FUNCTION is the least");

/* Whether the radio and the console still have what they need. */
bool enoughLeft(uint32_t keep) {
    const uint32_t left = usableHeap();
    if (left >= keep) return true;
    logLine("budget: leaves %u B, and %u must stay free", static_cast<unsigned>(left), static_cast<unsigned>(keep));
    return false;
}

/* Every data file is the one the game's own file names, which is the one the
 * administrator gave: said here, once, and no file but these can be read
 * (run.files). Before wasm3 has any memory, because a board mounts the card
 * for it. */
bool filesChecked(const char* game, const uint8_t* wasm, uint32_t bytes) {
    const uint8_t* hashes = nullptr;
    uint8_t count = 0;
    if (!CardFiles::read(wasm, bytes, hashes, count)) {
        fail("check", "the list of the game's files is damaged");
        return false;
    }
    uint32_t left = CardFiles::TOTAL_MAX;
    const uint32_t t0 = millis();
    for (uint8_t n = 1; n <= count; ++n) {
        uint8_t is[CardGrant::HASH_BYTES];
        uint32_t size = 0;
        /* The room as it was before: a card that would not open for want of
         * it has given back what it took. */
        const bool room = WasmBudget::cardFits(usableHeap(), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
                                               WasmBudget::KEEP_LOADING);
        bool read = false;
        {
            /* A megabyte from a slow card is seconds, and the game is loaded
             * and started after it with nothing in between that restarts the
             * watchdog's twelve. */
            Watchdog::Pause slow;
            read = WasmFiles::dataHash(game, n, left, is, size);
        }
        if (!read) {
            fail("check", room ? "a file of the game's could not be read" : OUT_OF_MEMORY);
            return false;
        }
        if (memcmp(is, hashes + (n - 1) * CardFiles::HASH, sizeof(is)) != 0) {
            fail("check", "a file of the game's is not the one it came with");
            return false;
        }
        left -= size;
    }
    if (count) {
        logLine("%u data file(s), %lu B, checked in %lu ms", count,
                static_cast<unsigned long>(CardFiles::TOTAL_MAX - left), static_cast<unsigned long>(millis() - t0));
    }
    run.files = count;
    run.saidNoFiles = false;
    return true;
}

/* __heap_base, read from the parsed module before it is loaded (and its
 * memory allocated): an exported i32 global whose initialiser is
 * `i32.const N`. The stress app's build exports it; 0 when absent. */
/* Free heap after one stage of loading, so a load that runs out says
 * which stage took what. */
void stageHeap(const char* stage) {
    logLine("heap after %s: free=%u usable=%u largest=%u code_pages=%u", stage, static_cast<unsigned>(ESP.getFreeHeap()),
            static_cast<unsigned>(usableHeap()), static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)),
            static_cast<unsigned>(run.rt ? run.rt->numCodePages : 0));
}

uint32_t declaredHeapBase(IM3Module mod) {
    for (u32 i = 0; i < mod->numGlobals; ++i) {
        const M3Global& g = mod->globals[i];
        if (!g.name || strcmp(g.name, "__heap_base") != 0 || !g.initExpr || g.initExprSize < 2) continue;
        const uint8_t* p = g.initExpr;
        if (*p++ != 0x41) return 0;   // i32.const
        uint32_t v = 0;
        for (int shift = 0; shift < 35; shift += 7) {
            const uint8_t b = *p++;
            v |= static_cast<uint32_t>(b & 0x7F) << shift;
            if (!(b & 0x80)) return v;
        }
        return 0;
    }
    return 0;
}

/* m3_CallV on the interpreter's own stack: WasmStack::run() takes a
 * function of no arguments, so the call goes through these. */
IM3Function callFn_ = nullptr;
int32_t callArg_ = 0;
M3Result callResult_ = m3Err_none;
void callNoArg() { callResult_ = m3_CallV(callFn_); }
void callOneArg() { callResult_ = m3_CallV(callFn_, callArg_); }

/* THE APP'S WATCHDOG. One call into an app may take WasmGuard::LIMIT_MS
 * (three seconds) and no longer, and so may each of the two moments wasm3
 * runs the app's code while loading it: the init expressions of its
 * globals, data and elements (m3_LoadModule) and its start function (the
 * first m3_FindFunction). All of them go through runGuarded(), on the
 * interpreter's own stack.
 *
 * wasm3 has no way to stop a function from outside, so the app is stopped
 * from inside, at the places it cannot avoid: wasm3 asks m3_Yield() before
 * every call the app makes and -- Braino's change to wasm3,
 * tools/wasm3_patch.py -- at every branch back to the top of a loop and for
 * every kilobyte a memory.copy or memory.fill moves, and every host call
 * goes through guarded(); guard_ answers both. Code that does none of these
 * runs to its end, so no app can hold the
 * interpreter past the limit, at load or at play. What is left is a host
 * function that is itself slow, which is why each one bounds what an app
 * may ask of it (WasmClip.h for the drawing).
 *
 * A stopped app is over: runGuarded() marks it (Run::ended), and the
 * runtime goes home and says the game stopped answering, as it does for a
 * card taken out (AppRuntimeWasm.cpp). The console stays up. */
constexpr char TOOK_TOO_LONG[] = "the game stopped answering";
WasmGuard::Guard guard_;

/* AND ITS DEPTH. A game that runs out of the interpreter's stack is stopped
 * short of the end of it by wasm3 itself, which looks before every
 * instruction (WasmDepth.h, tools/wasm3_patch.py), and by wasm3's own value
 * stack for calls inside calls. Both answer m3Err_trapStackOverflow, and
 * both end the game the same way as one that took too long. What the
 * interpreter cannot see is how much a host function wants, so one that is
 * called with little left runs on the console's stack. */
constexpr char WENT_TOO_DEEP[] = "the game went too deep";

/* A wasm game's memory, as the console's calls are given it. */
class WasmGuest : public CardCalls::Guest {
public:
    WasmGuest(uint8_t* mem, uint32_t size) : mem_(mem), size_(size) {}
    uint8_t* memory(uint32_t at, uint32_t n) override { return at <= size_ && n <= size_ - at ? mem_ + at : nullptr; }
    bool read(uint32_t at, void* dst, uint32_t n) override {
        const uint8_t* const from = memory(at, n);
        if (from) memcpy(dst, from, n);
        return from != nullptr;
    }

private:
    uint8_t* mem_;
    uint32_t size_;
};

struct HostCall {
    const CardCalls::Link* link;
    uint64_t* sp;
    void* mem;
    uint32_t size;
    const void* result;
} hostCall_;

/* wasm3 keeps every number in eight bytes, the one that is answered first. */
const void* callTheConsole(const HostCall& c) {
    WasmGuest guest(static_cast<uint8_t*>(c.mem), c.size);
    const bool answers = c.link->sig[0] == 'i';
    int32_t numbers[CardCalls::MOST_NUMBERS] = {};
    const uint64_t* from = c.sp + (answers ? 1 : 0);
    for (const char* p = c.link->sig + 2; *p == 'i'; ++p) numbers[p - c.link->sig - 2] = static_cast<int32_t>(*from++);
    const int32_t said = c.link->fn(guest, numbers);
    if (guest.stopped()) return guest.stopped();
    if (answers) memcpy(c.sp, &said, sizeof(said));
    return m3Err_none;
}

m3ApiRawFunction(guarded) {
    if (guard_.hostCall(millis())) m3ApiTrap(m3Err_trapAbort);
    hostCall_ = {static_cast<const CardCalls::Link*>(_ctx->userdata), _sp, _mem, m3_GetMemorySize(runtime), nullptr};
    if (WasmStack::left() >= WasmDepth::HOST_ROOM) return callTheConsole(hostCall_);
    WasmStack::onConsole([] { hostCall_.result = callTheConsole(hostCall_); });
    return hostCall_.result;
}

/* Run `job` on the interpreter's stack under both limits. It leaves what it
 * got in callResult_; past the time the answer is TOOK_TOO_LONG, whatever
 * wasm3 made of the trap on its way out, and past the depth WENT_TOO_DEEP. */
M3Result runGuarded(void (*job)()) {
    callResult_ = m3Err_none;
    guard_.begin(millis());
    WasmStack::run(job);
    guard_.end();
    if (guard_.stopped()) {
        run.ended = Ended::TooLong;
        return TOOK_TOO_LONG;
    }
    if (callResult_ == m3Err_trapStackOverflow) {
        run.ended = Ended::TooDeep;
        return WENT_TOO_DEEP;
    }
    return callResult_;
}

}  // namespace

void WasmRun::cardWork(void (*fn)()) {
    const uint32_t t0 = micros();
    guard_.waitBegins(millis());
    WasmStack::onCard(fn);
    guard_.waitEnds(millis());
    PieceGame::waited(micros() - t0);
}

void* WasmRun::takeMemory(size_t bytes) { return m3_Malloc(bytes); }
void WasmRun::giveMemory(void* p) { m3_FreeImpl(p); }

namespace {

M3Result callOnStack(IM3Function fn) {
    callFn_ = fn;
    return runGuarded(&callNoArg);
}

M3Result callOnStack(IM3Function fn, int32_t arg) {
    callFn_ = fn;
    callArg_ = arg;
    return runGuarded(&callOneArg);
}

/* Loading, where wasm3 runs the app's own code: init expressions, and the
 * start function on the first lookup of an export. */
void loadModuleJob() { callResult_ = m3_LoadModule(run.rt, run.mod); }
/* Compiling runs none of the app's code, but it goes one call deeper for
 * every block inside a block, so it belongs on the stack that is watched.
 * m3_CompileModule() a function at a time, to stop before the last of the
 * memory is gone and not after. */
void compileJob() {
    callResult_ = m3Err_none;
    for (u32 i = 0; i < run.mod->numFunctions && !callResult_; ++i) {
        IM3Function f = &run.mod->functions[i];
        if (!f->wasm || f->compiled) continue;
        callResult_ = CompileFunction(f);
        if (!callResult_ && !enoughLeft(WasmBudget::KEEP_LOADING)) callResult_ = OUT_OF_MEMORY;
    }
}
IM3Function* findInto_ = nullptr;
const char* findName_ = nullptr;
void findJob() { callResult_ = m3_FindFunction(findInto_, run.rt, findName_); }

M3Result findGuarded(IM3Function* into, const char* name) {
    findInto_ = into;
    findName_ = name;
    return runGuarded(&findJob);
}

/* A module not loaded into the runtime yet, which freeing that leaves. */
void dropModule() {
    m3_FreeModule(run.mod);
    run.mod = nullptr;
}

void unload() {
    run.album = nullptr;
    PieceGame::close();
    if (run.rt) m3_FreeRuntime(run.rt);   // frees the module loaded into it
    else if (run.mod) m3_FreeModule(run.mod);
    if (run.env) m3_FreeEnvironment(run.env);
    run.rt = nullptr;
    run.mod = nullptr;
    run.env = nullptr;
    run.fnFrame = nullptr;
    run.fnRedraw = nullptr;
    if (run.image) giveMemory(run.image);
    run.image = nullptr;
    run.ok = false;
    WasmStack::release();
    run.nativeStack = 0;
}

/* The game's memory goes back, and the log says how much it was. A game that
 * was refused has given its back by the time the screen is left. */
void giveBack() {
    if (!run.nativeStack && !run.image && !run.env && !PieceGame::isOpen()) return;
    if (run.nativeStack) {
        const uint32_t spare = WasmStack::untouched();
        logLine("native stack: deepest use %u of %u B", static_cast<unsigned>(run.nativeStack - spare),
                static_cast<unsigned>(run.nativeStack));
    }
    logHeap("before unload");
    unload();
    logHeap("after unload");
}

/* A game in pieces is ended by its machine, which says why; the two reasons a
 * player is told in the console's own words are the ones wasm3's have. */
void failInPieces(const char* where, const char* why) {
    if (why == PieceGame::TOO_LONG) run.ended = Ended::TooLong;
    if (why == PieceGame::NO_ROOM) run.ended = Ended::TooBig;
    /* A game in pieces notices before the runtime's next look (CARD_ASK_MS). */
    if (why == PieceGame::NOT_THERE && !WasmFiles::stillThere(appName)) run.ended = Ended::CardGone;
    fail(where, why);
}

/* Whether these are the bytes the listing names, if it names any, and the
 * ones the administrator gave (CardGrant::Approvals): discovery checked both
 * as the card was read, but a card can be swapped between that look and a tap
 * on the tile, and pulled halfway through a copy. */
bool fileMayRun(Board& board, const char* name, const char* wantHash, const uint8_t (&digest)[CardGrant::HASH_BYTES]) {
    if (wantHash[0] != 0) {
        if (!CardGrant::sameHex(wantHash, digest)) {
            fail("check", "the game's file is not the one its listing describes");
            return false;
        }
        logLine("sha256 matches the listing");
    }
    if (!WasmShelf::fileGiven(board, name, digest)) {
        fail("check", "the game's file is not the one the administrator gave");
        return false;
    }
    return true;
}

/* The app's area: the whole panel below the top bar, which is drawn on the
 * canvas and so is TOP_BAR_HEIGHT canvas rows tall. */
void placeOn(Ui::Renderer& canvas) {
    run.gfx = canvas.physicalRenderer();
    run.sx = canvas.imageScaleX();
    run.sy = canvas.imageScaleY();
    run.cx0 = canvas.imageOriginX();
    run.cy0 = canvas.imageOriginY();
    run.ox = 0;
    run.oy = static_cast<int16_t>(run.cy0 + TOP_BAR_HEIGHT * run.sy + 0.999f);
    run.aw = run.gfx->width();
    run.ah = static_cast<int16_t>(run.gfx->height() - run.oy);
}

/* The console's one switch for the Wi-Fi station, as WifiRest.h asks it. */
struct BoardStation {
    Board& board;
    bool resting() const { return board.wifiResting(); }
    void rest() { board.restWifiForSleep(); }
    void wake() { board.wakeWifiFromSleep(); }
};

}  // namespace

WasmApp& wasmApp() {
    static WasmApp app;
    return app;
}

bool WasmApp::running() const { return run.ok; }
const char* WasmApp::error() const { return run.error; }

WasmApp::Stopped WasmApp::takeStopped() {
    const Ended was = run.ended;
    run.ended = Ended::No;
    return was == Ended::TooLong   ? Stopped::TooLong
           : was == Ended::TooDeep ? Stopped::TooDeep
           : was == Ended::TooBig  ? Stopped::TooBig
           : was == Ended::CardGone ? Stopped::CardGone
                                   : Stopped::No;
}

void WasmApp::choose(const char* name, uint32_t nativeStack) {
    snprintf(name_, sizeof(name_), "%s", name);
    nativeStack_ = nativeStack;
    /* What NearbyPlay advertises as the open game: set before the launch,
     * from a tile or the serial console alike. */
    NearbyPlay::setSpikeGameIndex(gameIndexOf(name_));
}

/* Every begin() loads the game chosen: there is no list of them here. The
 * runtime decides who may open a card game (WasmShelf::mayRun()) before
 * this screen is begun, and a begin() again -- a screen started over after
 * an idle -- runs the same game from the start or is not reached at all. */
void WasmApp::begin(AppContext& host) {
    /* From here to end() this run is this name's, whatever is chosen next:
     * a game started over (update()) is loaded again by it. */
    snprintf(open_, sizeof(open_), "%s", name_);
    load(host);
}

/* A game that does not start holds nothing from here on: one refused for its
 * size has taken nearly all there was, and the radio is still running. */
void WasmApp::load(AppContext& host) {
    start(host);
    if (!run.ok) giveBack();
}

void WasmApp::start(AppContext& host) {
    unload();
    writeBest();   // a game started over (update()): its memory is free now
    appName = open_;
    /* The name its tile shows (WasmShelf): "ant_storm" -> "Ant storm". */
    snprintf(title_, sizeof(title_), "%s", open_);
    for (char* p = title_; *p; ++p) {
        if (*p == '_' || *p == '-') *p = ' ';
    }
    if (title_[0] >= 'a' && title_[0] <= 'z') title_[0] = static_cast<char>(title_[0] - 'a' + 'A');
    shownError_ = false;
    cleared_ = false;
    startOver_ = false;
    run.ended = Ended::No;
    run.error[0] = 0;
    run.haveMark = false;
    run.totalFrames = 0;
    run.host = &host;
    run.homePending = false;
    placeOn(host.display());

    /* A game in a folder: its listing is read and judged again here, since
     * this is the one door every way of starting an app comes through. */
    uint32_t memoryCap = MEMORY_MAX;
    char wantHash[65] = "";
    WasmFiles::opening(open_);
    /* A bench's log starts afresh with every load, so it holds this run's
     * and never more than WasmLog::FILE_MAX. A product keeps none. */
    if (CardBench::keepsLog()) WasmFiles::removeLog(open_);
    run.log.begin(CardBench::keepsLog(), millis());
    run.cardKept = WasmFiles::hasFolder(open_);
    run.files = 0;
    /* A bare <name>.wasm -- no folder, no listing, nothing checked -- is a
     * bench's alone (CardBench.h). A product does not list one, and this
     * is the door a name typed on the serial console comes through too. */
    if (!CardBench::lists(run.cardKept)) {
        fail("listing", "not a game in a folder with a listing");
        markFullDirty();
        return;
    }
    if (run.cardKept) {
        Board& board = static_cast<GameHost&>(host).board();
        snprintf(run.device, sizeof(run.device), "%s", board.deviceId());
        run.guest = board.isGuest();
        run.player = board.playerCardId(board.activeProfile());
        static char text[CardGame::LISTING_MAX + 1];
        const int32_t len = WasmFiles::listingOf(open_, text, sizeof(text));
        CardGame::Listing listing;
        const CardGame::Verdict v =
            CardGame::parse(text, len > 0 ? static_cast<size_t>(len) : 0, open_, listing);
        if (v != CardGame::Verdict::Ok) {
            fail("listing", CardGame::why(v));
            markFullDirty();
            return;
        }
        snprintf(title_, sizeof(title_), "%s", listing.title);
        snprintf(wantHash, sizeof(wantHash), "%s", listing.sha256);
        const uint32_t asked = static_cast<uint32_t>(listing.memoryKb) * 1024u;
        if (asked < memoryCap) memoryCap = asked;
    }

    const bool pieces = PieceGame::BUILT && WasmFiles::inPieces(open_);
    if (pieces) logLine("---- %s/game.rv, area %dx%d", open_, run.aw, run.ah);
    else logLine("---- %s.wasm, runtime wasm3 %s, area %dx%d", open_, M3_VERSION, run.aw, run.ah);
    logHeap("before load");
    restWifi(host);
    readBest();
    if (pieces) {
        startInPieces(host, wantHash);
        markFullDirty();
        return;
    }
    /* The stack first, while the heap still has its one large block. How
     * much is WasmDepth::stackFor()'s, by what is free now: with the Wi-Fi
     * station stopped (restWifi() above) and the file freed once it is
     * compiled, the 4-inch board has about 39 to 47 KB here. */
    uint32_t nativeStack = 0;
    for (uint32_t want = nativeStack_ ? nativeStack_ : WasmDepth::stackFor(ESP.getFreeHeap());
         want >= WasmDepth::STACK_MIN && !nativeStack; want -= 1024) {
        nativeStack = WasmStack::reserve(want);
    }
    run.nativeStack = nativeStack;
    logLine("native stack: %u B of the heap%s", static_cast<unsigned>(nativeStack),
            nativeStack ? "" : " (none: the caller's own)");
    if (!nativeStack && WasmStack::needed()) {
        fail("stack", OUT_OF_MEMORY);
        markFullDirty();
        return;
    }
    const uint32_t heap0 = ESP.getFreeHeap();
    const uint32_t free0 = usableHeap();
    const uint32_t largest0 = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);

    uint32_t t = micros();
    const int32_t size = WasmFiles::size(open_);
    if (size <= 0 || size > static_cast<int32_t>(WasmBudget::FILE_MAX)) {
        fail("read", "no such app, or larger than 64 KB");
        markFullDirty();
        return;
    }
    WasmBudget::Parts parts;
    parts.file = static_cast<uint32_t>(size);
    if (!mayFit(parts, 0, free0)) {
        markFullDirty();
        return;
    }
    run.image = static_cast<uint8_t*>(takeMemory(static_cast<size_t>(size)));
    const int32_t bytes = run.image ? WasmFiles::read(open_, run.image, static_cast<uint32_t>(size)) : -1;
    const uint32_t readUs = micros() - t;
    logLine("read from %s", WasmFiles::lastReadFrom());
    if (bytes < 0) {
        /* With less than opening a card takes, that is why: the file is
         * already in memory beside it. */
        const bool room = run.image && usableHeap() >= WasmBudget::CARD;
        fail("read", room ? "could not read the file" : OUT_OF_MEMORY);
        markFullDirty();
        return;
    }
    uint8_t digest[CardGrant::HASH_BYTES];
    mbedtls_sha256(run.image, static_cast<size_t>(bytes), digest, 0);
    if (!fileMayRun(static_cast<GameHost&>(host).board(), open_, wantHash, digest)) {
        markFullDirty();
        return;
    }

    if (!filesChecked(open_, run.image, static_cast<uint32_t>(bytes))) {
        markFullDirty();
        return;
    }

    if (WasmBudget::read(run.image, static_cast<uint32_t>(bytes), parts) && !mayFit(parts, 0, free0)) {
        markFullDirty();
        return;
    }

    t = micros();
    run.env = m3_NewEnvironment();
    run.rt = run.env ? m3_NewRuntime(run.env, STACK_BYTES, nullptr) : nullptr;
    if (!run.rt) {
        fail("runtime", OUT_OF_MEMORY);
        markFullDirty();
        return;
    }
    const uint32_t newUs = micros() - t;
    stageHeap("runtime");

    t = micros();
    M3Result r = m3_ParseModule(run.env, &run.mod, run.image, static_cast<uint32_t>(bytes));
    const uint32_t parseUs = micros() - t;
    if (r) { fail("parse", r); markFullDirty(); return; }
    /* Memory that is the console's to give, not the game's own: there is
     * none, and wasm3 would run the game's first instruction without. */
    if (run.mod->memoryImported) {
        dropModule();
        fail("parse", "the game brings no memory of its own");
        markFullDirty();
        return;
    }
    const uint32_t declared = declaredHeapBase(run.mod);
    const uint32_t limit = WasmBudget::memoryFor(declared, memoryCap);
    if (!mayFit(parts, limit, free0)) {
        dropModule();
        markFullDirty();
        return;
    }
    run.rt->memoryLimit = limit;
    stageHeap("parse");

    t = micros();
    r = runGuarded(&loadModuleJob);
    const uint32_t loadUs = micros() - t;
    if (r) { dropModule(); fail("load", r); markFullDirty(); return; }
    logLine("linear memory %u B (app's __heap_base %u, cap %u)",
            static_cast<unsigned>(m3_GetMemorySize(run.rt)), static_cast<unsigned>(declared),
            static_cast<unsigned>(MEMORY_MAX));
    stageHeap("load");
    if (!enoughLeft(WasmBudget::KEEP_LOADING)) { fail("budget", OUT_OF_MEMORY); markFullDirty(); return; }

    t = micros();
    for (size_t i = 0; i < CardCalls::COUNT; ++i) {
        const CardCalls::Link& l = CardCalls::CALLS[i];
        r = m3_LinkRawFunctionEx(run.mod, "braino", l.name, l.sig, &guarded, &l);
        if (r && r != m3Err_functionLookupFailed) { fail("link", r); markFullDirty(); return; }
    }
    const uint32_t linkUs = micros() - t;

    /* Every function compiled now rather than on its first call, so the
     * first frame of a workload does not pay for it. */
    t = micros();
    r = runGuarded(&compileJob);
    const uint32_t compileUs = micros() - t;
    stageHeap("compile");
    if (r) { fail("compile", r); markFullDirty(); return; }
    /* Every function is compiled, and wasm3 copied every name it keeps, so
     * nothing reads the file any more: the bytes go back to the heap. */
    giveMemory(run.image);
    run.image = nullptr;
    stageHeap("freeing the file");
    if (!enoughLeft(WasmBudget::KEEP_FREE)) { fail("budget", OUT_OF_MEMORY); markFullDirty(); return; }

    IM3Function fnInit = nullptr;
    if ((r = findGuarded(&fnInit, "init")) || (r = findGuarded(&run.fnFrame, "frame"))) {
        fail("exports", r);
        markFullDirty();
        return;
    }
    /* redraw() is the game's to export or not; one of another shape is not
     * it. The lookup runs none of the game's code: the start function ran
     * with the first one. */
    if (findGuarded(&run.fnRedraw, "redraw") || m3_GetArgCount(run.fnRedraw) != 0 ||
        m3_GetRetCount(run.fnRedraw) != 0) {
        run.fnRedraw = nullptr;
        m3_ResetErrorInfo(run.rt);   // or a later error would name it
    }
    uint32_t heapBase = 0;
    IM3Global g = m3_FindGlobal(run.mod, "__heap_base");
    M3TaggedValue v;
    if (g && m3_GetGlobal(g, &v) == m3Err_none) heapBase = v.value.i32;

    run.ok = true;
    t = micros();
    r = callOnStack(fnInit);
    settleRequests();
    const uint32_t initUs = micros() - t;
    if (r) { fail("init", r); markFullDirty(); return; }
    run.picture.begin(run.aw, run.ah);

    run.heapAfterLoad = ESP.getFreeHeap();
    logLine("load: file=%ld B read=%.1fms runtime=%.1fms parse=%.1fms load=%.1fms link=%.1fms "
            "compile=%.1fms init=%.1fms total=%.1fms",
            static_cast<long>(bytes), readUs / 1000.0f, newUs / 1000.0f, parseUs / 1000.0f,
            loadUs / 1000.0f, linkUs / 1000.0f, compileUs / 1000.0f, initUs / 1000.0f,
            (readUs + newUs + parseUs + loadUs + linkUs + compileUs + initUs) / 1000.0f);
    logLine("memory: linear=%u B (cap %u, app uses %u to __heap_base) wasm_stack=%u B "
            "runtime_heap=%ld B of %u free, %u worked out, largest_block %u -> %u",
            static_cast<unsigned>(m3_GetMemorySize(run.rt)), static_cast<unsigned>(MEMORY_MAX),
            static_cast<unsigned>(heapBase), static_cast<unsigned>(STACK_BYTES),
            static_cast<long>(heap0) - static_cast<long>(run.heapAfterLoad),
            static_cast<unsigned>(free0), static_cast<unsigned>(WasmBudget::playing(parts, limit)),
            static_cast<unsigned>(largest0),
            static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
    logHeap("after load");
    run.startedMs = millis();
    run.skipInterval = true;
    writeLog(false);
    markFullDirty();
}

void WasmApp::startInPieces(AppContext& host, const char* wantHash) {
    const uint32_t heap0 = ESP.getFreeHeap(), t0 = micros();
    uint8_t digest[CardGrant::HASH_BYTES];
    if (const char* why = PieceGame::open(open_, digest)) return failInPieces("read", why);
    logLine("read from %s", WasmFiles::lastReadFrom());
    if (!fileMayRun(static_cast<GameHost&>(host).board(), open_, wantHash, digest)) return;
    if (const char* why = PieceGame::start()) return failInPieces("start", why);
    run.album = PieceGame::album();
    run.ok = true;
    const char* why = PieceGame::init();
    settleRequests();
    if (why) return failInPieces("init", why);
    run.picture.begin(run.aw, run.ah);
    run.heapAfterLoad = ESP.getFreeHeap();
    logLine("load: file=%ld B total=%.1fms", static_cast<long>(WasmFiles::size(open_)), (micros() - t0) / 1000.0f);
    logLine("memory: %ld B of the heap", static_cast<long>(heap0) - static_cast<long>(run.heapAfterLoad));
    logHeap("after load");
    run.startedMs = millis();
    run.skipInterval = true;
    writeLog(false);
}

void WasmApp::update(AppContext& host, const TouchPoint& touch) {
    run.host = &host;
    if (run.homePending) {
        run.homePending = false;
        host.goHome();
        return;
    }
    /* With its card out there is nothing to load it from, and the runtime is
     * about to end it for that (tickWasmShelf()). */
    if (startOver_ && run.ok) {
        startOver_ = false;
        if (WasmFiles::stillThere(open_)) {
            logLine("'%s' did not draw its picture again: started from the beginning", open_);
            load(host);
            return;
        }
    }
    run.touch = touch;
    /* On a bench the log may be written here, between frames -- once in
     * WasmLog::WRITE_GAP_MS at most, never every frame -- and the frame
     * after it is not counted: a write is not the app's cost. */
    if (writeLog(true)) run.skipInterval = true;
    markDirty();
}

/* Entering the game, and every time the console gives the panel back: after
 * the saver, sleep or the lock screen, and when the panel is turned or the
 * theme or language changes under it. (A notice, the clock and the badges
 * repaint the top bar alone and never come here.) The area is cleared, so a
 * game already being played has lost its picture, and so has the reason one
 * could not start. renderDynamic() sees that it is drawn again. */
void WasmApp::renderStatic(AppContext& host) {
    shownError_ = false;
    if (run.ok && run.totalFrames > 0) cleared_ = true;
    Ui::clear(host.display());
    host.drawTopBar(title());
    run.gfx->fillRect(run.ox, run.oy, run.aw, run.ah, 0x0000);
    run.skipInterval = true;
}

void WasmApp::renderDynamic(AppContext& host) {
    Ui::Renderer& d = host.display();
    if (!run.ok) {
        /* A game stopped where it stood is not an error to read: the
         * runtime takes the console home and says so (Run::ended). */
        if (!shownError_ && run.ended == Ended::No) {
            shownError_ = true;
            d.setTextDatum(TL_DATUM);
            d.setTextColor(Ui::text(), Ui::bg(), true);
            d.drawString(Lang::tr("This game could not start:"), 8, run.oy + 8, 2);
            d.drawString(run.error[0] ? run.error : Lang::tr("Not found"), 8, run.oy + 30, 1);
        }
        return;
    }
    const uint32_t start = micros();
    if (!run.skipInterval) {
        const uint32_t interval = start - run.lastStartUs;
        run.mark.sumIntervalUs += interval;
        if (interval > run.mark.maxIntervalUs) run.mark.maxIntervalUs = interval;
        ++run.mark.intervals;
    }
    run.skipInterval = false;
    run.lastStartUs = start;
    run.nativeUs = 0;
    run.calls = 0;

    /* Told if it asked to be, before the frame it then draws; watched if it
     * did not, or could not have (WasmPicture.h). */
    const bool pieces = PieceGame::isOpen();
    M3Result r = m3Err_none;
    if (cleared_) {
        cleared_ = false;
        if (pieces && PieceGame::hasRedraw()) r = PieceGame::redraw();
        else if (run.fnRedraw) r = callOnStack(run.fnRedraw);
        else run.picture.lost(millis());
    }
    if (!r) {
        const int32_t now = static_cast<int32_t>(millis());
        r = pieces ? PieceGame::frame(now) : callOnStack(run.fnFrame, now);
    }
    const uint32_t frameUs = micros() - start;
    settleRequests();
    if (r) {
        if (pieces) failInPieces("frame", r);
        else fail("frame", r);
        return;
    }
    if (run.picture.frameDone(millis())) startOver_ = true;
    Mark& m = run.mark;
    ++m.frames;
    m.sumFrameUs += frameUs;
    if (frameUs > m.maxFrameUs) m.maxFrameUs = frameUs;
    m.sumNativeUs += run.nativeUs;
    m.calls += run.calls;
    ++run.totalFrames;
}

/* SPIKE: no app can reach the network, so while one runs the Wi-Fi station
 * is stopped the way the console stops it after five minutes asleep --
 * esp_wifi_stop(), the driver and Bluetooth kept -- and started again when
 * the app closes. The cast is the spike's: the screen is a system app, so
 * the context it is given is the runtime. A product would make this a
 * service the runtime offers an app, not the board in an app's hands. */
void WasmApp::restWifi(AppContext& host) {
    BoardStation station{static_cast<GameHost&>(host).board()};
    if (station.resting()) return;
    const uint32_t before = ESP.getFreeHeap();
    if (!wifi_.open(station)) {
        logLine("wifi: no station to stop");
        return;
    }
    logLine("wifi: station stopped for the app, heap %u -> %u", static_cast<unsigned>(before),
            static_cast<unsigned>(ESP.getFreeHeap()));
}

void WasmApp::wakeWifi(AppContext& host) {
    BoardStation station{static_cast<GameHost&>(host).board()};
    wifi_.close(station);
}

/* Waking from sleep started the station again, and an app still running
 * wants it stopped. The screen saver left it stopped: nothing to do, and it
 * is still this app's to start (WifiRest.h). */
void WasmApp::resume(AppContext& host, uint32_t awayMs) {
    (void)awayMs;
    if (!run.ok) return;
    BoardStation station{static_cast<GameHost&>(host).board()};
    if (wifi_.back(station)) logLine("wifi: station stopped again for the app");
}

void WasmApp::end(AppContext& host) {
    closeMark();
    if (run.startedMs) {
        logLine("ran %lu frames in %lums", static_cast<unsigned long>(run.totalFrames),
                static_cast<unsigned long>(millis() - run.startedMs));
    }
    giveBack();
    writeBest();      // the first moment a small board has room for it
    wakeWifi(host);   // after both: starting takes memory the game had
    if (run.log.appUnheard()) {
        logLine("app: %lu more lines not heard (%u a second at most)",
                static_cast<unsigned long>(run.log.appUnheard()),
                static_cast<unsigned>(WasmLog::APP_LINES_PER_SECOND));
    }
    if (run.log.notKept()) {
        lastLine("log: %lu lines not kept (%u B at most)", static_cast<unsigned long>(run.log.notKept()),
                 static_cast<unsigned>(WasmLog::FILE_MAX));
    }
    writeLog(false);
    WasmFiles::opening(nullptr);   // Scores reads this game from where it is now
    run.startedMs = 0;
}

/* wasm3's own hook, weak in the library: it is asked before every call an
 * app makes and, with tools/wasm3_patch.py, at every loop's back edge; an
 * answer other than none ends the app there. */
extern "C" M3Result m3_Yield() {
    return guard_.yield([] { return static_cast<uint32_t>(millis()); }) ? m3Err_trapAbort : m3Err_none;
}

#endif  // GUME_CARD_GAMES
