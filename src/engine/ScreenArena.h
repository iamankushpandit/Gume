// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <string.h>
#include <atomic>
#include <new>
#include <type_traits>

/* One block of static RAM that holds whichever of a set of screens is open,
 * and nothing while none is.
 *
 * Every screen used to be a static member of GameInstances for the life of
 * the device: sixty of them, about 39 KB of RAM, with one on the panel at a
 * time. The system screens alone -- Settings, Wi-Fi, Scores, About, System
 * Info and Nearby -- were about 14 KB of it, and none of them keeps anything
 * between visits that its begin() does not set afresh. So they share this:
 * the screen being opened is constructed here (open<T>()), and destroyed when
 * it is left (close()), in the runtime's two funnels, enterApp() and
 * leaveActiveGame(). The arena is as big as the largest of them, which is
 * what the six cost together now.
 *
 * It is the one placement new in the firmware, and it is not an allocation:
 * the bytes are this object's, fixed in size and place for the life of the
 * device, so there is no heap and nothing to fragment.
 * tools/check_frame_rules.py allows a placement new in this file and nowhere
 * else.
 *
 * The playable games have an arena of their own, as big as the largest game
 * (Go, about 5 KB, against 24 KB for all of them resident), and use it
 * differently: a game is not destroyed when it is left, so the last game a
 * player left is still there to be carried on (Game::keepsGame(),
 * AppRuntimeKeep.cpp). use<T>() returns it if it is the game asked for, and
 * builds the new one in its place if not -- which is what ends a kept game:
 * only the last one is held in RAM, the owner's decision of 2026-12-21. A
 * game that keeps its own save (the board games) is read back from it by
 * begin() as after a power cut.
 *
 * Pure C++, no Arduino: tested by test/host/screen_arena_test.cpp. */
template <class Base, size_t Size, size_t Align>
class ScreenArena {
public:
    static_assert(std::has_virtual_destructor<Base>::value,
                  "close() destroys through Base, so Base needs a virtual destructor");

    ScreenArena() = default;
    ScreenArena(const ScreenArena&) = delete;
    ScreenArena& operator=(const ScreenArena&) = delete;
    ~ScreenArena() { close(); }

    /* Construct T in the arena and return it. Whatever was there is destroyed
     * first, so a screen opened twice in a row starts fresh both times. */
    template <class T>
    T& open() {
        static_assert(std::is_base_of<Base, T>::value, "the arena holds screens");
        static_assert(sizeof(T) <= Size, "the arena is smaller than this screen");
        static_assert(alignof(T) <= Align, "the arena is less aligned than this screen");
        T* made = ::new (static_cast<void*>(makeRoom())) T();
        held_ = made;
        kind_ = kindOf<T>();
        return *made;
    }

    /* The T already in the arena, as it was left, or a new one in place of
     * whatever was there. */
    template <class T>
    T& use() {
        if (held_ != nullptr && kind_ == kindOf<T>()) {
            return *static_cast<T*>(held_);
        }
        return open<T>();
    }

    /* Destroy what the arena holds, if anything. */
    void close() {
        if (held_ != nullptr) {
            Base* gone = held_;
            held_ = nullptr;
            kind_ = nullptr;
            gone->~Base();
        }
    }

    /* Whether this screen is the one living in the arena now. */
    bool holds(const Base* screen) const { return screen != nullptr && screen == held_; }
    bool empty() const { return held_ == nullptr; }

    static constexpr size_t capacity() { return Size; }

private:
    /* The arena empty and zeroed, for the next screen. One copy for all of
     * them: sixty screens each had this in its seat. */
    __attribute__((noinline)) void* makeRoom() {
        close();
        /* A screen used to be a static object, and a static is zeroed before
         * its constructor runs: a member with no initialiser started at 0.
         * These bytes held the last screen, so they are zeroed here, or such
         * a member would start as whatever that screen left behind. The
         * fence is not decoration: a constructor starts a new object's
         * lifetime, so GCC (-flifetime-dse, on by default) counts the bytes
         * before it as dead and deletes the memset -- measured in
         * test/host/screen_arena_test.cpp. A compiler fence is a point the
         * zeroes must be in memory by, so the memset stays. */
        memset(bytes_, 0, sizeof(bytes_));
        std::atomic_signal_fence(std::memory_order_seq_cst);
        return bytes_;
    }

    /* One address per type, so use<T>() can tell which screen is held without
     * RTTI, which the firmware is built without. */
    template <class T>
    static const void* kindOf() {
        static const char kind = 0;
        return &kind;
    }

    alignas(Align) unsigned char bytes_[Size];
    Base* held_ = nullptr;
    const void* kind_ = nullptr;
};
