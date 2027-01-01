/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "fingerprint.ctwo"

#include "Touch.h"

#include <android-base/logging.h>

#include <utility>

using namespace std::chrono_literals;

namespace {

constexpr auto kPoll = 10ms;
// Going from off to doze takes about 170 ms.
constexpr auto kWakeTimeout = 600ms;
// From the moment the panel leaves off until it accepts local HBM.
constexpr auto kPowerOn = 200ms;
// From the request until the sensor area reaches its brightness.
constexpr auto kSettle = 80ms;
// While the panel wakes up, the touchscreen reports a contact of about 20 ms and then nothing until
// the finger is really lifted.
constexpr auto kFalseContact = 60ms;
constexpr auto kLinger = 1s;
// Nobody holds the finger this long. Do not leave the light on if the lift gets lost.
constexpr auto kLongest = 10s;

}  // namespace

Touch::Touch(Panel& panel, Report report)
    : mPanel(panel), mReport(std::move(report)), mThread([this] { run(); }) {}

Touch::~Touch() {
    {
        std::lock_guard lock(mLock);
        mEvents.exit = true;
    }
    mChanged.notify_one();
    mThread.join();
}

void Touch::down() {
    {
        std::lock_guard lock(mLock);
        // Whatever was pending belongs to the previous finger.
        const bool exit = mEvents.exit;
        mEvents = {.down = true, .exit = exit, .touched = Clock::now()};
    }
    mChanged.notify_one();
}

void Touch::up() {
    {
        std::lock_guard lock(mLock);
        mEvents.up = true;
    }
    mChanged.notify_one();
}

void Touch::finished() {
    {
        std::lock_guard lock(mLock);
        mEvents.finished = true;
    }
    mChanged.notify_one();
}

void Touch::rejected() {
    {
        std::lock_guard lock(mLock);
        mEvents.rejected = true;
    }
    mChanged.notify_one();
}

void Touch::run() {
    while (true) {
        Events events;
        {
            std::unique_lock lock(mLock);
            const auto pending = [this] { return mEvents.any(); };
            if (mDeadline == Clock::time_point::max()) {
                mChanged.wait(lock, pending);
            } else {
                mChanged.wait_until(lock, mDeadline, pending);
            }
            events = std::exchange(mEvents, {});
        }
        if (events.exit) {
            finish();
            return;
        }
        handle(events);
        if (Clock::now() >= mDeadline) step();
    }
}

void Touch::handle(const Events& events) {
    if (events.down) {
        finish();
        mTouched = events.touched;
        mLifted = false;
        mFromOff = !mPanel.isOn();
        if (mFromOff) {
            enter(State::WAKING, kPoll);
        } else {
            mPanel.light(true);
            mReport(true);
            enter(State::CAPTURING, kLongest);
        }
    }
    if (mState == State::IDLE) return;
    if (events.finished || (events.rejected && mState == State::LINGERING)) {
        finish();
    } else if (events.up) {
        if (mFromOff && Clock::now() - mTouched < kFalseContact) {
            // Trust the library instead: it knows when it is done with the finger.
            mLifted = true;
        } else {
            finish();
        }
    }
}

void Touch::step() {
    switch (mState) {
        case State::WAKING:
            if (mPanel.isOn()) {
                enter(State::POWERING, kPowerOn);
            } else if (Clock::now() < mTouched + kWakeTimeout) {
                enter(State::WAKING, kPoll);
            } else {
                LOG(WARNING) << "The panel did not wake up";
                finish();
            }
            break;
        case State::POWERING:
            mPanel.light(true);
            enter(State::SETTLING, kSettle);
            break;
        case State::SETTLING:
            mReport(true);
            if (mLifted) {
                enter(State::LINGERING, kLinger);
            } else {
                enter(State::CAPTURING, kLongest);
            }
            break;
        case State::CAPTURING:
        case State::LINGERING:
            finish();
            break;
        case State::IDLE:
            break;
    }
}

void Touch::enter(State state, Clock::duration timeout) {
    mState = state;
    mDeadline = Clock::now() + timeout;
}

void Touch::finish() {
    const State last = std::exchange(mState, State::IDLE);
    mDeadline = Clock::time_point::max();
    if (last == State::CAPTURING || last == State::LINGERING) mReport(false);
    if (last == State::SETTLING || last == State::CAPTURING || last == State::LINGERING) {
        mPanel.light(false);
    }
}
