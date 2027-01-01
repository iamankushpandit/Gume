// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SystemInfoApp.h"
#include "AppVersion.h"
#include "FirmwareVersion.h"
#include "BuildStamp.h"
#include "engine/AppRegistry.h"
#include "engine/NearbyPlay.h"
#include "engine/PracticeLog.h"
#include "hal/BleBeacon.h"
#include "hal/Board.h"
#include "hal/Clock.h"
#include "hal/DataFiles.h"
#include "hal/DataRoom.h"
#include "hal/HearNearby.h"
#include "hal/PowerMonitor.h"
#include "hal/SystemFacts.h"
#include "hal/Watchdog.h"
#include "ui/Lang.h"

#include <WiFi.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <lwip/opt.h>
#include <string.h>
#include <time.h>

#if MIB2_STATS
#include <lwip/netif.h>
#include <tcpip_adapter.h>
#elif LWIP_STATS && LINK_STATS
#include <lwip/stats.h>

#endif

using Lang::tr;

namespace {
constexpr int16_t TAB_STRIP_H = 24;

int16_t tabStripY() {
    return static_cast<int16_t>(TOP_BAR_HEIGHT + 2);
}

static_assert(SystemFacts::LABEL_MAX <= RowList::LABEL_MAX &&
              SystemFacts::VALUE_MAX <= RowList::VALUE_MAX,
              "a platform's row is wider than the list it is shown in");

String formatBytes(uint32_t bytes) {
    if (bytes >= 1024UL * 1024UL) return String(bytes / (1024.0f * 1024.0f), 1) + " MB";
    if (bytes >= 1024UL) return String(bytes / 1024.0f, 1) + " KB";
    return String(bytes) + " B";
}

String formatRate(uint32_t amount, bool bytes) {
    return bytes ? (formatBytes(amount) + "/s") : (String(amount) + " pkt/s");
}

uint8_t percentOf(uint32_t value, uint32_t total) {
    if (total == 0) return 0;
    const uint32_t pct = (value * 100UL + total / 2UL) / total;
    return static_cast<uint8_t>(min<uint32_t>(100, pct));
}

uint32_t deltaCounter(uint32_t current, uint32_t previous) {
    return current >= previous ? current - previous
                               : (0xFFFFFFFFUL - previous) + current + 1UL;
}

String uptimeText(uint32_t seconds) {
    const uint32_t hours = seconds / 3600UL;
    const uint32_t mins = (seconds % 3600UL) / 60UL;
    const uint32_t secs = seconds % 60UL;
    char buf[18];
    snprintf(buf, sizeof(buf), "%lu:%02lu:%02lu",
             static_cast<unsigned long>(hours),
             static_cast<unsigned long>(mins),
             static_cast<unsigned long>(secs));
    return String(buf);
}

String syncAgeText(uint32_t msAgo) {
    char text[48];
    snprintf(text, sizeof(text), tr("%s ago"), uptimeText(msAgo / 1000UL).c_str());
    return String(text);
}

String formatTimestamp(time_t epoch) {
    if (epoch <= 0) return tr("Never");
    struct tm tmv{};
    localtime_r(&epoch, &tmv);
    char buf[24] = {0};
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmv);
    return String(buf);
}

String wifiPhyText() {
    if (WiFi.status() != WL_CONNECTED) return "-";
    wifi_ap_record_t ap{};
    if (esp_wifi_sta_get_ap_info(&ap) != ESP_OK) return "-";
    if (ap.phy_11n) return "802.11n";
    if (ap.phy_11g) return "802.11g";
    if (ap.phy_11b) return "802.11b";
    if (ap.phy_lr) return "LR";
    return "-";
}
}

const char* const SystemInfoApp::TAB_LABELS[TAB_COUNT] = {
    Lang::key("Board"), Lang::key("Memory"), Lang::key("Network"), Lang::key("BLE"), Lang::key("Batt"), Lang::key("App"), Lang::key("Traffic")
};
/* For a strip too narrow to hold the others whole: portrait, 240px. Seven
 * labels need about 280px at a board's font 1, and a label TFT_eSPI cuts
 * loses its end without a mark ("Netw"). These need 238 there. */
const char* const SystemInfoApp::TAB_SHORT_LABELS[TAB_COUNT] = {
    Lang::key("Board"), Lang::key("Mem"), Lang::key("Net"), Lang::key("BLE"), Lang::key("Batt"), Lang::key("App"), Lang::key("Traffic")
};

namespace {
/* What a label needs at font 1, measured -- the Linux build's font 1 is
 * wider than a board's, and a width typed in as six pixels a character cut
 * "Mem" to "Me" there -- plus the ten a tab keeps for its outline and margin
 * (Ui::drawTab: w - 2, then room = w - 8). */
int16_t tabNeed(Ui::Renderer& tft, const char* label) {
    return static_cast<int16_t>(tft.textWidth(tr(label), Ui::Type::Caption) + 10);
}
}

const char* const* SystemInfoApp::tabLabels(Ui::Renderer& tft, int16_t screenW) const {
    int16_t need = 0;
    for (uint8_t i = 0; i < TAB_COUNT; ++i) need = static_cast<int16_t>(need + tabNeed(tft, TAB_LABELS[i]));
    return need <= screenW ? TAB_LABELS : TAB_SHORT_LABELS;
}

const char* SystemInfoApp::title() const {
    return "System Info";
}

void SystemInfoApp::begin(GameHost& host) {
    (void)host.requireCapability(APP_CAP_DIAGNOSTICS, "open diagnostics");
    tab_ = 0;
    lastRefreshMs_ = 0;
    lastTrafficSampleMs_ = 0;
    lastTrafficRx_ = 0;
    lastTrafficTx_ = 0;
    rxRate_ = 0;
    txRate_ = 0;
    trafficAvailable_ = false;
    trafficBytes_ = false;
    rows_.clear();
    rowsStale_ = true;
    scrolling_ = false;
    scrollAnchorY_ = 0;
    scrollStartOffset_ = 0;
    bleAdvanced_ = false;
    trafficPage_ = 0;
    /* Here and not as the rows are built: it reads the whole file system. */
    recordsTotal_ = DataFiles::totalBytes();
    recordsUsed_ = recordsTotal_ != 0 ? DataFiles::usedBytes() : 0;
    for (uint8_t i = 0; i < TAB_COUNT; ++i) {
        scrollOffset_[i] = 0;
    }
    refreshTelemetry(true);
    markFullDirty();
}

/* Nothing to release. rows_ is a flat, statically sized member holding char
 * buffers, so leaving this screen frees no heap because it never took any --
 * which is the point of RowList. clear() just resets the count. */
void SystemInfoApp::end(GameHost& host) {
    (void)host;
    rows_.clear();
    rowsStale_ = true;
    scrolling_ = false;
}

Rect SystemInfoApp::tabRect(Ui::Renderer& tft, uint8_t idx, int16_t screenW, int16_t stripY) const {
    /* The strip's width is shared out by what each label needs, so that
     * every one is drawn whole. Six equal tabs across 320px were 53px each,
     * which cut "Network" to "Networ" and left "BLE" with room to spare. The
     * labels are the ones tabLabels() picks for this width. */
    const char* const* labels = tabLabels(tft, screenW);
    int16_t sum = 0;
    int16_t before = 0;
    for (uint8_t i = 0; i < TAB_COUNT; ++i) {
        if (i < idx) before = static_cast<int16_t>(before + tabNeed(tft, labels[i]));
        sum = static_cast<int16_t>(sum + tabNeed(tft, labels[i]));
    }
    const int16_t after = static_cast<int16_t>(
        before + tabNeed(tft, labels[idx < TAB_COUNT ? idx : 0]));
    const int16_t x = static_cast<int16_t>(static_cast<int32_t>(screenW) * before / sum);
    const int16_t nextX = (idx + 1 >= TAB_COUNT) ? screenW
        : static_cast<int16_t>(static_cast<int32_t>(screenW) * after / sum);
    return Rect{x, stripY, static_cast<int16_t>(nextX - x), TAB_STRIP_H};
}

Rect SystemInfoApp::contentRect(int16_t screenW, int16_t screenH) const {
    /* One row below the strip's baseline. It began ON that row, and the list
     * fills its rect when it draws, so the rule under the tabs was painted
     * out by the first frame of content and the tabs were left standing on
     * nothing. */
    const int16_t top = static_cast<int16_t>(tabStripY() + TAB_STRIP_H + 1);
    return Rect{0, top, screenW, static_cast<int16_t>(screenH - top)};
}

bool SystemInfoApp::refreshTelemetry(bool force) {
    const uint32_t now = millis();
    if (!force && lastRefreshMs_ != 0 && now - lastRefreshMs_ < REFRESH_MS) {
        return false;
    }

    const TrafficSnapshot snap = readTrafficCounters();
    if (snap.available && trafficAvailable_ && snap.bytes == trafficBytes_ &&
        lastTrafficSampleMs_ != 0 && now != lastTrafficSampleMs_) {
        const uint32_t dt = now - lastTrafficSampleMs_;
        rxRate_ = (deltaCounter(snap.rx, lastTrafficRx_) * 1000UL) / dt;
        txRate_ = (deltaCounter(snap.tx, lastTrafficTx_) * 1000UL) / dt;
    } else {
        rxRate_ = 0;
        txRate_ = 0;
    }

    trafficAvailable_ = snap.available;
    trafficBytes_ = snap.bytes;
    lastTrafficRx_ = snap.rx;
    lastTrafficTx_ = snap.tx;
    lastTrafficSampleMs_ = now;
    lastRefreshMs_ = now;
    return true;
}

SystemInfoApp::TrafficSnapshot SystemInfoApp::readTrafficCounters() const {
    TrafficSnapshot snap;
#if MIB2_STATS
    void* rawNetif = nullptr;
    if (tcpip_adapter_get_netif(TCPIP_ADAPTER_IF_STA, &rawNetif) == ESP_OK && rawNetif != nullptr) {
        const struct netif* sta = static_cast<const struct netif*>(rawNetif);
        snap.available = true;
        snap.bytes = true;
        snap.rx = sta->mib2_counters.ifinoctets;
        snap.tx = sta->mib2_counters.ifoutoctets;
    }
#elif LWIP_STATS && LINK_STATS
    snap.available = true;
    snap.bytes = false;
    snap.rx = lwip_stats.link.recv;
    snap.tx = lwip_stats.link.xmit;
#endif
    return snap;
}

void SystemInfoApp::update(GameHost& host, const TouchPoint& touch) {
    if (refreshTelemetry(false)) {
        rowsStale_ = true;
        markDirty();
    }

    const Rect content = contentRect(host.display().width(), host.display().height());

    if (touch.justReleased) {
        scrolling_ = false;
    }

    if (touch.justPressed) {
        if (Rect{0, 0, 42, TOP_BAR_HEIGHT}.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            host.goHome();
            return;
        }

        const int16_t W = host.display().width();
        for (uint8_t i = 0; i < TAB_COUNT; ++i) {
            if (tabRect(host.display(), i, W, tabStripY()).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                if (tab_ != i) {
                    tab_ = i;
                    scrolling_ = false;
                    rowsStale_ = true;
                    markFullDirty();
                }
                return;
            }
        }

        /* The Traffic tab's two chips turn its pages. Asked by id, since
         * both can be on screen at once. */
        if (tab_ == TAB_TRAFFIC) {
            const int8_t id = rows_.actionAt(touch.x, touch.y);
            if (id == TRAFFIC_OLDER || id == TRAFFIC_NEWER) {
                if (id == TRAFFIC_OLDER) {
                    if (trafficPage_ + 1 < trafficPages(host)) ++trafficPage_;
                } else if (trafficPage_ > 0) {
                    --trafficPage_;
                }
                scrollOffset_[tab_] = 0;
                rowsStale_ = true;
                host.board().beepOk();
                markDirty();
                return;
            }
        }

        /* The chip position comes from the previous frame's draw, which is
         * the frame the user was looking at when they touched it. */
        if (tab_ != TAB_TRAFFIC && rows_.actionRect().w > 0 &&
            rows_.actionRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            if (tab_ == TAB_BATTERY) {
                PowerMonitor::reset();
            } else {
                bleAdvanced_ = !bleAdvanced_;
            }
            rowsStale_ = true;
            host.board().beepOk();
            markDirty();
            return;
        }

        if (content.contains(touch.x, touch.y) && rows_.totalHeight() > content.h) {
            scrolling_ = true;
            scrollAnchorY_ = touch.y;
            scrollStartOffset_ = scrollOffset_[tab_];
        }
    } else if (touch.down && scrolling_) {
        scrollOffset_[tab_] = static_cast<int16_t>(scrollStartOffset_ - (touch.y - scrollAnchorY_));
        rows_.clampScroll(scrollOffset_[tab_], content.h);
        markDirty();
    }
}

void SystemInfoApp::drawTabStrip(Ui::Renderer& tft, int16_t screenW) {
    /* The strip stands on the ground, like every other tab strip. It was
     * filled with the panel colour first, which is the colour of an
     * unselected tab: they lost their shape against it. The selected tab is
     * filled with the list's own colour, which is what is under it. */
    tft.fillRect(0, tabStripY(), screenW, TAB_STRIP_H + 1, Ui::bg());
    const char* const* labels = tabLabels(tft, screenW);
    for (uint8_t i = 0; i < TAB_COUNT; ++i) {
        Ui::drawTab(tft, tabRect(tft, i, screenW, tabStripY()), tr(labels[i]), i == tab_,
                    Ui::surface());
    }
    Ui::drawTabBaseline(tft, static_cast<int16_t>(tabStripY() + TAB_STRIP_H),
                        0, screenW, tabRect(tft, tab_, screenW, tabStripY()));
}

void SystemInfoApp::buildBoardRows(GameHost& host) {
    Board& board = host.board();
    const Board::BatteryTelemetry battery = board.readBatteryTelemetry();
    const int8_t pct = board.getBatteryPercent();

    rows_.clear();
    /* What this is and what runs it, in the platform's own words: a chip and
     * an SDK on a board, a device and its operating system elsewhere. */
    SystemFacts::Section facts;
    SystemFacts::device(facts);
    rows_.addSection(facts.title);
    rows_.addRow("Board", BOARD_NAME);
    addFactRows(facts);
    rows_.addRow("Firmware", FIRMWARE_VERSION);
    /* Which build, not just which release: BRAINO_VERSION is identical
     * across every flash of 5.0.0.
     *
     * Branch and commit get a row each rather than sharing one. RowList
     * truncates a value at VALUE_MAX (34), and branch names here run to
     * "claude/issue-7-backlog-reprioritize-0d7502" -- a combined row would
     * cut off the commit, which is the half that actually identifies the
     * build. Separate rows, and the commit is always whole.
     *
     * All three are const char* from BuildStamp, so none of them builds a
     * String -- this screen is the worst place in the tree to churn the
     * heap, being the one people read while chasing a slow frame. */
    rows_.addRow("Branch", BuildStamp::branch());
    rows_.addRow("Commit", BuildStamp::commit());
    rows_.addRow("Built", BuildStamp::builtAt());
    rows_.addRow("Reset", tr(Watchdog::resetReasonText(static_cast<int>(esp_reset_reason()))));
    rows_.addRow("Uptime", uptimeText(millis() / 1000UL));

    rows_.addSection("Power");
    /* No battery hardware (the dual-USB CYD): say so, rather than a zero
     * volts that reads as a flat pack or a sensor fault. */
    if (!Board::batterySensed()) {
        rows_.addRow("Battery", tr(SystemFacts::noBatteryText()));
    } else if (BOARD.hasFuelGauge()) {
        /* A gauge reports charge itself, so there is no ADC to show; and one
         * that does not answer is most likely a power module that is not
         * clipped on, not a faulty sensor. */
        if (pct < 0) {
            rows_.addRow("Battery", tr("No reading"));
            rows_.addRow("Fuel gauge", tr("Not answering"));
        } else {
            char text[24];
            snprintf(text, sizeof(text), "%.2f V (%d%%)",
                     static_cast<double>(battery.batteryVoltage), static_cast<int>(pct));
            rows_.addRow("Battery", text);
            rows_.addRow("Charge level", board.isBatteryCritical() ? tr("Critical - charge now")
                                        : board.isBatteryLow() ? tr("Low - charge soon")
                                        : tr("OK"));
            rows_.addRow("Fuel gauge", "MAX17048");
        }
    } else {
        /* A negative percentage means the ADC read outside a plausible range, not
         * that the pack is missing: this board cannot tell whether one is fitted
         * (see BoardPower.cpp), so it must not claim to. */
        rows_.addRow("Battery", String(battery.batteryVoltage, 2) + " V" +
               (pct >= 0 ? " (" + String(pct) + "%)" : tr(" (sensor fault)")));
        rows_.addRow("Charge level", pct < 0 ? String(tr("Sensor out of range"))
                                    : board.isBatteryCritical() ? String(tr("Critical - charge now"))
                                    : board.isBatteryLow() ? String(tr("Low - charge soon"))
                                    : String(tr("OK")));
        /* The raw reading, where there is a pin to read it from. */
        if (SystemFacts::batteryIsAdc()) {
            rows_.addRow("BAT ADC", String(battery.rawAdc) + tr(" raw"));
            rows_.addRow("ADC pin", String(battery.adcVoltage, 2) + " V");
        }
    }

    addModuleRows();

    SystemFacts::Section storage;
    SystemFacts::storage(storage);
    if (storage.count > 0) {
        rows_.addSection(storage.title);
        addFactRows(storage);
    }
}

void SystemInfoApp::addFactRows(const SystemFacts::Section& section) {
    for (uint8_t i = 0; i < section.count; ++i) {
        rows_.addRow(section.rows[i].label, section.rows[i].value);
    }
}

void SystemInfoApp::buildMemoryRows(GameHost& host) {
    Board& board = host.board();
    const Watchdog::Stats stats = Watchdog::stats();
    const Board::StorageTelemetry storage = board.storageTelemetry();
    const uint32_t heapTotal = ESP.getHeapSize();
    const uint32_t heapFree = ESP.getFreeHeap();
    const uint32_t heapUsed = heapTotal > heapFree ? heapTotal - heapFree : 0;
    const uint8_t heapPct = percentOf(heapUsed, heapTotal);
    const uint32_t frameMs = max<uint32_t>(1, stats.lastFrameMs);
    const uint8_t loopPct = percentOf(stats.lastWorkMs, frameMs);

    rows_.clear();
    SystemFacts::Section memory;
    SystemFacts::memory(memory);
    /* The heap figures are a board's: a fixed heap that can fragment. Where
     * the operating system owns memory there is none to report, and the
     * platform's own rows stand in their place. */
    if (SystemFacts::heapMeasured()) {
    rows_.addSection("Heap");
    rows_.addRow("Used", formatBytes(heapUsed) + " / " + formatBytes(heapTotal));
    rows_.addMeter(heapPct, heapPct > 80 ? Ui::warning() : Ui::success());
    rows_.addRow("Free", formatBytes(heapFree));
    rows_.addRow("Min free", formatBytes(stats.minFreeHeap));
    rows_.addRow("Largest", formatBytes(stats.largestBlock));
    /* The number free heap alone will not tell you: plenty available, no
     * single piece big enough for the next allocation. */
    const uint8_t frag = Watchdog::heapFragmentation();
    char fragText[8];
    snprintf(fragText, sizeof(fragText), "%u%%", static_cast<unsigned>(frag));
    rows_.addRow("Fragmented", fragText,
                 frag >= 60 ? Ui::error() : (frag >= 35 ? Ui::warning() : Ui::success()));
    rows_.addMeter(frag, frag >= 60 ? Ui::error() : (frag >= 35 ? Ui::warning() : Ui::success()));
    }
    if (memory.title[0] != '\0') rows_.addSection(memory.title);
    addFactRows(memory);

    rows_.addSection(SystemFacts::savedDataTitle());
    if (storage.available) {
        const uint8_t nvsPct = percentOf(storage.usedEntries, storage.totalEntries);
        const uint16_t nvsColor = nvsPct >= Board::STORAGE_CRITICAL_PERCENT
            ? Ui::error()
            : (nvsPct >= Board::STORAGE_WARN_PERCENT ? Ui::warning() : Ui::success());
        char value[RowList::VALUE_MAX];
        snprintf(value, sizeof(value), tr("%lu / %lu entries"),
                 static_cast<unsigned long>(storage.usedEntries),
                 static_cast<unsigned long>(storage.totalEntries));
        rows_.addRow("Used", value, nvsColor);
        rows_.addMeter(nvsPct, nvsColor);
        snprintf(value, sizeof(value), tr("%lu entries"),
                 static_cast<unsigned long>(storage.freeEntries));
        rows_.addRow("Free", value);
        snprintf(value, sizeof(value), "%lu", static_cast<unsigned long>(storage.namespaceCount));
        rows_.addRow("Namespaces", value);
        snprintf(value, sizeof(value), tr("%u%% warn, %u%% critical"),
                 static_cast<unsigned>(Board::STORAGE_WARN_PERCENT),
                 static_cast<unsigned>(Board::STORAGE_CRITICAL_PERCENT));
        rows_.addRow("Quota", value);
    } else {
        rows_.addRow("Partition", tr("Stats unavailable"), Ui::warning());
    }
    char namespaceValue[RowList::VALUE_MAX];
    if (storage.appNamespaceAvailable) {
        snprintf(namespaceValue, sizeof(namespaceValue), tr("%lu data entries"),
                 static_cast<unsigned long>(storage.appEntries));
    } else {
        snprintf(namespaceValue, sizeof(namespaceValue), "%s", tr("No namespace"));
    }
    rows_.addRow("App data", namespaceValue);
    if (storage.watchdogNamespaceAvailable) {
        snprintf(namespaceValue, sizeof(namespaceValue), tr("%lu data entries"),
                 static_cast<unsigned long>(storage.watchdogEntries));
    } else {
        snprintf(namespaceValue, sizeof(namespaceValue), "%s", tr("No namespace"));
    }
    rows_.addRow("Watchdog", namespaceValue);

    /* The practice and progress records, where they have a partition. */
    if (recordsTotal_ != 0) {
        const bool full = DataRoom::full(recordsUsed_, recordsTotal_, sizeof(Practice::Log));
        const uint16_t color = full ? Ui::error() : Ui::success();
        rows_.addSection("Players' records");
        snprintf(namespaceValue, sizeof(namespaceValue), "%lu / %lu KB",
                 static_cast<unsigned long>(recordsUsed_ / 1024), static_cast<unsigned long>(recordsTotal_ / 1024));
        rows_.addRow("Used", namespaceValue, color);
        rows_.addMeter(percentOf(recordsUsed_, recordsTotal_), color);
        if (full) rows_.addRow("Free", tr("Full: oldest go first"), color);
    }

    rows_.addSection("CPU");
    /* One buffer, reused down the block. These are the rows a reader watches
     * while chasing a slow frame, so they are also the rows most likely to be
     * rebuilt repeatedly -- the last place that should be churning the heap. */
    char cpuText[40];
    snprintf(cpuText, sizeof(cpuText), "%u%% (%lu/%lu ms)",
             static_cast<unsigned>(loopPct),
             static_cast<unsigned long>(stats.lastWorkMs),
             static_cast<unsigned long>(stats.lastFrameMs));
    rows_.addRow("Loop load", cpuText);
    rows_.addMeter(loopPct, loopPct > 70 ? Ui::warning() : Ui::success());
    snprintf(cpuText, sizeof(cpuText), "%lu ms", static_cast<unsigned long>(stats.maxWorkMs));
    rows_.addRow("Worst work", cpuText);
    snprintf(cpuText, sizeof(cpuText), "%lu ms", static_cast<unsigned long>(stats.maxFrameMs));
    rows_.addRow("Worst frame", cpuText);
    snprintf(cpuText, sizeof(cpuText), "%lu", static_cast<unsigned long>(stats.loops));
    rows_.addRow("Loops", cpuText);
    snprintf(cpuText, sizeof(cpuText), "%lu", static_cast<unsigned long>(stats.bootCount));
    rows_.addRow("Boot count", cpuText);
}

void SystemInfoApp::buildNetworkRows(GameHost& host) {
    Board& board = host.board();
    const bool up = WiFi.status() == WL_CONNECTED;
    const time_t lastSyncEpoch = board.lastTimeSyncEpoch();
    const uint32_t lastSyncMs = board.lastTimeSyncMs();

    rows_.clear();
    rows_.addSection("Status");
    rows_.addRow("Wi-Fi", up ? tr("Connected") : tr("Disconnected"),
           up ? Ui::success() : Ui::warning());
    rows_.addRow("Purpose", tr("NTP + TZ lookup if auto"));
    rows_.addRow("NTP server", board.ntpServer());
    rows_.addRow("Fallbacks", "time.google.com, time.cloudflare.com");
    rows_.addRow("TZ lookup", board.tzZoneChosen() ? tr("Disabled (manual zone)") : "ip-api.com");
    rows_.addRow("Time sync", Clock::checked() ? tr("Synced") : tr("Free-running"),
           Clock::checked() ? Ui::success() : Ui::warning());
    char syncText[16];
    snprintf(syncText, sizeof(syncText), "%u h", static_cast<unsigned>(board.ntpResyncHours()));
    rows_.addRow("Resync", syncText);
    rows_.addRow("Last sync", formatTimestamp(lastSyncEpoch));
    rows_.addRow("Since sync", lastSyncMs != 0 ? syncAgeText(millis() - lastSyncMs) : tr("Never"));

    rows_.addSection("Link");
    rows_.addRow("Hostname", String(WiFi.getHostname() ? WiFi.getHostname() : "-"));
    rows_.addRow("MAC", WiFi.macAddress());
    rows_.addRow("Saved SSID", board.wifiSsid().length() ? board.wifiSsid() : tr("None"));
    if (up) {
        wifi_ap_record_t ap{};
        const bool haveAp = esp_wifi_sta_get_ap_info(&ap) == ESP_OK;
        rows_.addRow("SSID", WiFi.SSID());
        char radioText[24];
        snprintf(radioText, sizeof(radioText), "%d dBm", static_cast<int>(WiFi.RSSI()));
        rows_.addRow("RSSI", radioText);
        snprintf(radioText, sizeof(radioText), "%d", static_cast<int>(WiFi.channel()));
        rows_.addRow("Channel", radioText);
        rows_.addRow("PHY", wifiPhyText());
        rows_.addRow("BSSID", haveAp ? WiFi.BSSIDstr() : "-");
        rows_.addRow("IP", WiFi.localIP().toString());
        rows_.addRow("Gateway", WiFi.gatewayIP().toString());
        rows_.addRow("Subnet", WiFi.subnetMask().toString());
        rows_.addRow("DNS", WiFi.dnsIP().toString());
    }

    rows_.addSection("Traffic");
    rows_.addRow("RX", trafficAvailable_ ? formatRate(rxRate_, trafficBytes_) : tr("Counters off"));
    rows_.addRow("TX", trafficAvailable_ ? formatRate(txRate_, trafficBytes_) : tr("Counters off"));
    char counters[32];
    snprintf(counters, sizeof(counters), "%s %s", tr(SystemFacts::trafficSource()),
             !trafficAvailable_ ? tr("stats disabled") : trafficBytes_ ? tr("bytes") : tr("packets"));
    rows_.addRow("Counters", counters);

    rows_.addSection("Recent calls");
    if (board.networkActivityCount() == 0) {
        rows_.addRow("Log", tr("No calls recorded yet"));
    } else {
        for (uint8_t i = 0; i < board.networkActivityCount() && i < 8; ++i) {
            const Board::NetworkActivity item = board.networkActivity(i);
            const uint32_t ageMs = item.atMs > 0 ? millis() - item.atMs : 0;
            rows_.addRow(String("T-") + uptimeText(ageMs / 1000UL), item.detail);
        }
    }
}

/* What the device is putting on the air, read back from the one structure the
 * radio was configured from (hal/BleBeacon.h). Nothing here is a hand-written
 * description of the payload -- every value, including the raw hex, comes from
 * BleBeacon::configured()/broadcasting(), so the screen cannot drift away from
 * what the controller is actually transmitting.
 *
 * The distinction the screen has to keep honest: `live` is non-null only while
 * the controller is advertising. When it is null nothing is on air, and the
 * configured identity is labelled as configuration, never as broadcast. */
void SystemInfoApp::buildBleRows(GameHost& host) {
    Board& board = host.board();
    const BleBeacon::Advertisement& cfg = BleBeacon::configured();
    const BleBeacon::Advertisement* live = BleBeacon::broadcasting();
    const bool onAir = (live != nullptr);
    const BleBeacon::Advertisement& src = onAir ? *live : cfg;

    rows_.clear();

    rows_.addSection("Beacon");
    if (onAir) {
        rows_.addRow("Status", tr("Advertising"), Ui::success());
        rows_.addRow("Mode", tr(BleBeacon::modeText()));
    } else {
        rows_.addRow("BLE Beacon", board.bleBeaconEnabled() ? tr("On (radio down)") : tr("Off"),
               board.bleBeaconEnabled() ? Ui::warning() : Ui::muted());
        rows_.addRow("Broadcasting", tr("Nothing"), Ui::success());
        rows_.addRow("Turn on in", tr("Settings > Nearby"), Ui::muted());
    }

    /* Section title doubles as the configured/broadcast label, so no row below
     * it can be misread as being on air when it is not. */
    rows_.addSection(onAir ? "On Air" : "Config");
    rows_.addRow("Name", src.deviceName);
    rows_.addRow("Family ID", src.familyId);
    rows_.addRow("Device ID", src.deviceId);

    rows_.addSection(onAir ? "Mfr Data" : "Mfr (cfg)");
    rows_.addRow("Company", "0x" + String(src.companyId, HEX) + tr(" unassigned"));
    rows_.addRow("Family", String(src.familyId) + " (" + BleBeacon::FAMILY_TAG + ")");
    rows_.addRow("Version", String(BleBeacon::PAYLOAD_VERSION));
    rows_.addRow("Device ID", src.deviceId);
    /* Nearby play adds two fields to the manufacturer block. They are listed
     * from the same struct as everything else, and they are absent from the
     * list when they are absent from the air -- which is the only way the row
     * and the radio cannot disagree. */
    rows_.addRow("Nearby play", src.sharesActivity ? tr("Sharing") : tr("Not sharing"),
                 src.sharesActivity ? Ui::warning() : Ui::success());
    if (src.sharesActivity) {
        const char* openTitle = src.gameIndex < playableAppCount()
            ? playableAppAt(src.gameIndex).title() : nullptr;
        rows_.addRow("Game index", openTitle != nullptr
                         ? (String(src.gameIndex) + " " + tr(openTitle))
                         : String(src.gameIndex));
        rows_.addRow("Best score", String(src.bestScore));
    }
    rows_.addRow("Raw", BleBeacon::toHex(src.manufacturerData, src.manufacturerLen));

    if (src.serviceUuid16 != 0) {
        rows_.addRow("Service UUID", "0x" + String(src.serviceUuid16, HEX));
        if (src.serviceDataLen > 0) {
            rows_.addRow("Service Data", BleBeacon::toHex(src.serviceData, src.serviceDataLen));
        }
    }

    /* The privacy list is not a promise typed into the UI -- it is read off
     * the same struct the controller was handed. buildPayload() emits a name
     * AD and a manufacturer AD and nothing else, so everything below is
     * structurally unreachable from the radio path; the two rows that Nearby
     * play does put on air read from src.sharesActivity rather than from a
     * claim, because a privacy row that has drifted is worse than none. */
    rows_.addSection("Privacy");
    const uint16_t safe = Ui::success();
    rows_.addRow("Player info", tr("Not Broadcast"), safe);
    rows_.addRow("Player name", tr("Not Broadcast"), safe);
    rows_.addRow("Profile name", tr("Not Broadcast"), safe);
    rows_.addRow("Location", tr("Not Broadcast"), safe);
    rows_.addRow("Wi-Fi password", tr("Not Broadcast"), safe);
    rows_.addRow("Wi-Fi SSID", tr("Not Broadcast"), safe);
    rows_.addRow("IP address", tr("Not Broadcast"), safe);
    rows_.addRow("Game progress", tr("Not Broadcast"), safe);
    rows_.addRow("Open game", src.sharesActivity ? tr("Broadcast") : tr("Not Broadcast"),
                 src.sharesActivity ? Ui::warning() : safe);
    rows_.addRow("Best score", src.sharesActivity ? tr("Broadcast") : tr("Not Broadcast"),
                 src.sharesActivity ? Ui::warning() : safe);
    rows_.addRow("Usage history", tr("Not Broadcast"), safe);

    rows_.addAction(bleAdvanced_ ? tr("Hide advanced") : tr("Show advanced"));

    if (!bleAdvanced_) {
        return;
    }

    rows_.addSection("Advanced");
    rows_.addRow("Interval", String(src.advIntervalMs) + " ms");
    rows_.addRow("TX power", src.txPowerConfigured ? (String(src.txPowerDbm) + " dBm")
                                             : String(tr("Controller default")));
    rows_.addRow("Adv type", src.connectable ? tr("Connectable undirected")
                                       : tr("Non-connectable"));
    const String addr = BleBeacon::address();
    rows_.addRow("BLE address", addr.length() ? addr : tr("Stack down"));
    char payload[RowList::VALUE_MAX];
    snprintf(payload, sizeof(payload), tr("%u of %u bytes"), static_cast<unsigned>(src.payloadLen),
             static_cast<unsigned>(BleBeacon::PAYLOAD_MAX));
    rows_.addRow("Payload", payload);

    /* The full AD-structure dump, chunked so each line fits the value column
     * rather than being truncated to an ellipsis. Byte offsets are labelled so
     * a reader can line them up against a scanner capture. */
    constexpr uint8_t PER_ROW = 7;
    for (uint8_t off = 0; off < src.payloadLen; off = static_cast<uint8_t>(off + PER_ROW)) {
        const uint8_t n = static_cast<uint8_t>(min<int>(PER_ROW, src.payloadLen - off));
        rows_.addRow(String(off) + "-" + String(off + n - 1),
               BleBeacon::toHex(src.payload + off, n));
    }
}

void SystemInfoApp::buildAppStateRows(GameHost& host) {
    Board& board = host.board();
    const Watchdog::Stats stats = Watchdog::stats();

    rows_.clear();
    rows_.addSection("Device");
    /* The theme on screen, by the name Settings gives it. System Info is the
     * administrator's alone, and the administrator has no look of their own,
     * so this is always the console's theme. */
    rows_.addRow("Theme", Ui::themeWord(Ui::currentTheme()));
    rows_.addRow("Layout", tr(Ui::orientationName(board.layoutMode() == Board::LayoutMode::Vertical,
                                                  board.screenFlipped())));
    char deviceText[16];
    snprintf(deviceText, sizeof(deviceText), "%u%%", static_cast<unsigned>(board.brightness()));
    rows_.addRow("Brightness", deviceText);
    snprintf(deviceText, sizeof(deviceText), "%u s", static_cast<unsigned>(board.screenSaverSeconds()));
    rows_.addRow("Saver", deviceText);
    rows_.addRow("Profile", board.shownProfileName(board.activeProfile()));
    rows_.addRow("Touch cal", board.hasTouchCalibration() ? tr("Calibrated") : tr("Uncalibrated"));
    const CardFormat::Fault card = Board::sdFault();
    rows_.addRow("SD card", board.sdReady() ? tr("Ready") : card == CardFormat::Fault::NotFat ? tr("Not FAT32")
                            : card == CardFormat::Fault::NotRead ? tr("Not readable") : tr("Not found"));
    rows_.addRow("Wi-Fi creds", board.hasWifiCredentials() ? tr("Stored") : tr("Not set"));
    rows_.addRow("NTP enabled", board.ntpEnabled() ? tr("Yes") : tr("No"));

    const Board::DisplaySleepTelemetry sleep = board.displaySleepTelemetry();
    rows_.addSection("Display sleep");
    rows_.addRow("Panel", board.displayAsleep() ? tr("Asleep") : tr("Awake"),
                 board.displayAsleep() ? Ui::warning() : Ui::success());
    char value[24];
    snprintf(value, sizeof(value), "%lu", static_cast<unsigned long>(sleep.sleepCount));
    rows_.addRow("Sleeps", value);
    snprintf(value, sizeof(value), "%lu", static_cast<unsigned long>(sleep.wakeCount));
    rows_.addRow("Wakes", value);
    rows_.addRow("Last sleep", sleep.lastSleepMs ? uptimeText(sleep.lastSleepMs / 1000UL) : tr("Never"));
    rows_.addRow("Last wake", sleep.lastWakeMs ? uptimeText(sleep.lastWakeMs / 1000UL) : tr("Never"));
    rows_.addRow("Last slept", sleep.lastSleepDurationMs
                 ? uptimeText(sleep.lastSleepDurationMs / 1000UL) : "-");
    if (sleep.lastWakeDelayMs) {
        snprintf(value, sizeof(value), "%lu ms", static_cast<unsigned long>(sleep.lastWakeDelayMs));
        rows_.addRow("Wake delay", value);
    } else {
        rows_.addRow("Wake delay", "-");
    }

    rows_.addSection("Watchdog");
    rows_.addRow("State", stats.armed ? tr("Armed") : tr("Not armed"));
    char stallText[16];
    snprintf(stallText, sizeof(stallText), "%lu", static_cast<unsigned long>(stats.stalls));
    rows_.addRow("Stalls", stallText);
    rows_.addRow("Uptime", uptimeText(stats.uptimeSeconds));

    rows_.addSection("Claims");
    rows_.addRow("Internet use", board.tzZoneChosen() ? tr("NTP only") : "NTP + ip-api.com");
    rows_.addRow("BLE beacon", BleBeacon::active() ? tr("Advertising -- see BLE tab")
                                             : tr("Off; nothing broadcast"));
    char heard[40];
    snprintf(heard, sizeof(heard), tr("%u nearby"), static_cast<unsigned>(NearbyPlay::peerCount()));
    rows_.addRow("Nearby play", NearbyPlay::active()         ? heard
                                : !NearbyPlay::enabled()     ? tr("Off")
                                : BleBeacon::unavailable()   ? tr("On, Bluetooth unavailable")
                                : HearNearby::now() != HearNearby::Can::Hear
                                    ? tr(HearNearby::words(HearNearby::Words::Line))
                                                             : tr("On, radio starting"));
    rows_.addRow("Temp", tr("Not shown; ESP32 reading not trusted"));
}

void SystemInfoApp::rebuildRows(GameHost& host) {
    rows_.setValueColumn(0);   // the Traffic tab moves it; every other tab is default
    switch (tab_) {
        case 0: buildBoardRows(host); break;
        case 1: buildMemoryRows(host); break;
        case 2: buildNetworkRows(host); break;
        case 3: buildBleRows(host); break;
        case TAB_BATTERY: buildPowerRows(host); break;
        case 5: buildAppStateRows(host); break;
        case TAB_TRAFFIC: buildTrafficRows(host); break;
    }
    rowsStale_ = false;
}

void SystemInfoApp::drawContent(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const Rect cr = contentRect(static_cast<int16_t>(tft.width()),
                                static_cast<int16_t>(tft.height()));

    /* Rebuilt on a telemetry tick, a tab change or a toggle -- not per frame.
     * The row builders assemble their values with Arduino String, so doing
     * this on every frame of a scroll drag meant a few hundred transient
     * allocations a second churning through a heap that cannot be compacted.
     * Scrolling changes only the offset, and the offset is a draw argument. */
    if (rowsStale_ || rows_.otherLanguage()) {
        rebuildRows(host);
    }
    rows_.clampScroll(scrollOffset_[tab_], cr.h);
    rows_.draw(tft, cr, scrollOffset_[tab_]);
}

void SystemInfoApp::renderStatic(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    Ui::drawTopBar(board, title());
    drawTabStrip(tft, static_cast<int16_t>(tft.width()));
}

/* drawContent() owns the viewport: RowList::draw() sets it and resets it inside
 * one call. Keeping both halves of that in one function is deliberate -- a
 * viewport set in renderStatic() and reset in renderDynamic() would leak its
 * clip onto the next screen the first time an early return got between them. */
void SystemInfoApp::renderDynamic(GameHost& host) {
    drawContent(host);
}
