/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>

#include "Panel.h"

/**
 * Follows the finger on the sensor. The Goodix library captures as soon as it hears that the finger
 * is down, so the sensor has to be lit before that. With the screen off this also means waiting for
 * the panel, which silently drops the request while it powers on.
 *
 * The work happens in a thread of its own: the callers are binder threads that must not wait.
 */
class Touch {
  public:
    using Report = std::function<void(bool down)>;

    Touch(Panel& panel, Report report);
    ~Touch();

    void down();
    void up();
    /** The library is done with this finger. */
    void finished();
    /** The library did not recognize this finger. It can try again until the finger is lifted. */
    void rejected();

  private:
    using Clock = std::chrono::steady_clock;

    enum class State {
        IDLE,
        WAKING,     // the panel is off
        POWERING,   // the panel left off, but does not take requests yet
        SETTLING,   // lit, reaching its brightness
        CAPTURING,  // reported to the library
        LINGERING,  // lifted according to the touchscreen, see up()
    };

    struct Events {
        bool down = false;
        bool up = false;
        bool finished = false;
        bool rejected = false;
        bool exit = false;
        Clock::time_point touched;

        bool any() const { return down || up || finished || rejected || exit; }
    };

    void run();
    void handle(const Events& events);
    void step();
    void enter(State state, Clock::duration timeout);
    void finish();

    Panel& mPanel;
    const Report mReport;

    std::mutex mLock;
    std::condition_variable mChanged;
    Events mEvents;

    // Only used by the thread, which never holds the lock while it calls out: the library can call
    // back at any time.
    State mState = State::IDLE;
    Clock::time_point mDeadline = Clock::time_point::max();
    Clock::time_point mTouched;
    bool mFromOff = false;
    bool mLifted = false;

    std::thread mThread;
};
