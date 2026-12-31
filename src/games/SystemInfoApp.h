// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Game.h"
#include "hal/SystemFacts.h"
#include "ui/RowList.h"
#include "ui/Ui.h"

class SystemInfoApp : public Game {
public:
    const char* title() const override;
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    /* Two-phase, though this screen was already careful: its row rebuild is
     * throttled to REFRESH_MS and RowList wipes its own rect. Unlike Nearby the
     * data here genuinely ticks -- uptime, time since sync, event ages -- so
     * the repaint is earned. See docs/RENDER_AUDIT.md. */
    void renderStatic(GameHost& host) override;
    void renderDynamic(GameHost& host) override;
    void end(GameHost& host) override;

private:
    struct TrafficSnapshot {
        bool available = false;
        bool bytes = false;
        uint32_t rx = 0;
        uint32_t tx = 0;
    };

    static constexpr uint8_t TAB_COUNT = 7;
    static constexpr uint8_t TAB_BATTERY = 4;
    static constexpr uint8_t TAB_TRAFFIC = 6;
    /* The Traffic tab's two chips (RowList::addAction ids). */
    static constexpr int8_t TRAFFIC_OLDER = 1;
    static constexpr int8_t TRAFFIC_NEWER = 2;
    static constexpr uint32_t REFRESH_MS = 1000;
    static const char* const TAB_LABELS[TAB_COUNT];
    static const char* const TAB_SHORT_LABELS[TAB_COUNT];
    /* The full labels where they fit whole at font 1, the short ones where
     * they do not (portrait). */
    const char* const* tabLabels(Ui::Renderer& tft, int16_t screenW) const;

    Rect tabRect(Ui::Renderer& tft, uint8_t idx, int16_t screenW, int16_t stripY) const;
    Rect contentRect(int16_t screenW, int16_t screenH) const;

    bool refreshTelemetry(bool force);
    TrafficSnapshot readTrafficCounters() const;
    /* Refill rows_ for the active tab. Called only when something the rows
     * depend on actually changed -- not once per frame. */
    void rebuildRows(GameHost& host);

    void drawTabStrip(Ui::Renderer& tft, int16_t screenW);
    void drawContent(GameHost& host);
    void buildBoardRows(GameHost& host);
    void addFactRows(const SystemFacts::Section& section);
    /* The Board tab's Module section, read from the module table
     * (SystemInfoModules.cpp). Nothing on a board without one. */
#if GUME_HAS_ATTAKY_MODULES
    void addModuleRows();
#else
    void addModuleRows() {}
#endif
    void buildMemoryRows(GameHost& host);
    void buildNetworkRows(GameHost& host);
    void buildBleRows(GameHost& host);
    void buildAppStateRows(GameHost& host);
    void buildPowerRows(GameHost& host);   // SystemInfoPower.cpp
    void buildTrafficRows(GameHost& host); // SystemInfoTraffic.cpp
    uint8_t trafficPages(GameHost& host);  // SystemInfoTraffic.cpp

    uint8_t tab_ = 0;
    uint32_t lastRefreshMs_ = 0;
    uint32_t lastTrafficSampleMs_ = 0;
    uint32_t lastTrafficRx_ = 0;
    uint32_t lastTrafficTx_ = 0;
    uint32_t rxRate_ = 0;
    uint32_t txRate_ = 0;
    bool trafficAvailable_ = false;
    bool trafficBytes_ = false;
    RowList rows_;
    bool rowsStale_ = true;
    int16_t scrollOffset_[TAB_COUNT] = {};
    uint8_t trafficPage_ = 0;   // the Traffic tab's page, 0 the newest
    uint32_t recordsUsed_ = 0;  // the data partition's bytes, read as the screen opens
    uint32_t recordsTotal_ = 0; // 0: no partition of its own
    bool bleAdvanced_ = false;   // Advanced BLE diagnostics expanded
    bool scrolling_ = false;
    int16_t scrollAnchorY_ = 0;
    int16_t scrollStartOffset_ = 0;
};
