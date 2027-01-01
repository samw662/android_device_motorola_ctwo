/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "vibrator-ctwo"

#include "Vibrator.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>
#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <string>

namespace aidl::android::hardware::vibrator {
namespace {

using ::android::base::unique_fd;

constexpr char kInputDir[] = "/dev/input/";
constexpr char kDeviceName[] = "qcom-hv-haptics";
constexpr char kFrequencyNode[] = "/sys/class/qcom-haptics/lra_frequency_hz";

constexpr int32_t kMaxMagnitude = 0x7fff;
constexpr int32_t kComposeDelayMaxMs = 1000;
constexpr int32_t kComposeSizeMax = 256;
constexpr int32_t kDoubleClickGapMs = 100;
constexpr uint32_t kSampleRateHz = 8000;
constexpr float kDefaultResonanceHz = 175.0f;  // qcom,lra-period-us = 5714
constexpr float kMinResonanceHz = 155.0f;      // moto,lra-period-us-max
constexpr float kMaxResonanceHz = 185.0f;      // moto,lra-period-us-min

// Patterns in the stock device tree. Effects drive the motor at up to 5 V and primitives at 3.6 V.
// The driver scales these limits by the magnitude, so the stock voltages are never exceeded.
constexpr int16_t kStrongPattern = 0;
constexpr int16_t kPrimitiveFlag = static_cast<int16_t>(0x8000);
constexpr int16_t kSoftPattern = static_cast<int16_t>(kPrimitiveFlag | 1);

// Three pulses plus brake, and two pulses, rounded up.
constexpr int32_t kStrongPatternMs = 35;
constexpr int32_t kSoftPatternMs = 14;

// The stock device tree limits a continuous vibration to 1.4 V, which starts slowly and feels weak.
// Start the long ones with the strong pattern.
constexpr int32_t kStrongStartMinMs = 100;

// Must match struct custom_fifo_data in qcom-hv-haptics.c.
struct FifoData {
    uint32_t effectId;
    uint32_t length;
    uint32_t playRateHz;
    const int8_t* data;
};

Step pattern(int16_t id, float scale) {
    Step step;
    step.kind = Step::Kind::PATTERN;
    step.patternId = id;
    step.scale = scale;
    return step;
}

Step waveform(int32_t durationMs, float begin, float middle, float end) {
    Step step;
    step.kind = Step::Kind::WAVEFORM;
    step.durationMs = durationMs;
    step.envelope[0] = begin;
    step.envelope[1] = middle;
    step.envelope[2] = end;
    return step;
}

std::optional<Step> effectStep(Effect effect) {
    switch (effect) {
        case Effect::TEXTURE_TICK:
            return pattern(kSoftPattern, 0.45f);
        case Effect::TICK:
            return pattern(kSoftPattern, 0.70f);
        case Effect::POP:
            return pattern(kSoftPattern, 1.00f);
        case Effect::CLICK:
        case Effect::DOUBLE_CLICK:
            return pattern(kStrongPattern, 0.75f);
        case Effect::THUD:
            return pattern(kStrongPattern, 0.90f);
        case Effect::HEAVY_CLICK:
            return pattern(kStrongPattern, 1.00f);
        default:
            return std::nullopt;
    }
}

const std::map<CompositePrimitive, Step>& primitiveSteps() {
    static const std::map<CompositePrimitive, Step> steps = {
            {CompositePrimitive::NOOP, Step{}},
            {CompositePrimitive::CLICK, pattern(kStrongPattern, 0.75f)},
            {CompositePrimitive::THUD, pattern(kStrongPattern, 1.00f)},
            {CompositePrimitive::SPIN, waveform(200, 0.1f, 1.0f, 0.1f)},
            {CompositePrimitive::QUICK_RISE, waveform(150, 0.0f, 0.4f, 1.0f)},
            {CompositePrimitive::SLOW_RISE, waveform(500, 0.0f, 0.4f, 1.0f)},
            {CompositePrimitive::QUICK_FALL, waveform(100, 1.0f, 0.4f, 0.0f)},
            {CompositePrimitive::LIGHT_TICK, pattern(kSoftPattern, 0.70f)},
            {CompositePrimitive::LOW_TICK, pattern(kSoftPattern, 0.40f)},
    };
    return steps;
}

std::vector<int8_t> synthesize(const Step& step, float frequencyHz) {
    const size_t count = step.durationMs * kSampleRateHz / 1000;
    std::vector<int8_t> samples(count);
    for (size_t i = 0; i < count; i++) {
        const float position = 2.0f * i / count;
        const int half = position < 1.0f ? 0 : 1;
        const float amplitude = std::lerp(step.envelope[half], step.envelope[half + 1],
                                          position - half);
        const float phase = 2.0f * static_cast<float>(M_PI) * frequencyHz * i / kSampleRateHz;
        samples[i] = static_cast<int8_t>(std::lround(127.0f * amplitude * std::sin(phase)));
    }
    return samples;
}

unique_fd openDevice() {
    std::unique_ptr<DIR, decltype(&closedir)> dir(opendir(kInputDir), closedir);
    if (!dir) {
        PLOG(ERROR) << "Cannot open " << kInputDir;
        return {};
    }
    while (dirent* entry = readdir(dir.get())) {
        if (!::android::base::StartsWith(entry->d_name, "event")) continue;
        unique_fd fd(TEMP_FAILURE_RETRY(
                open((std::string(kInputDir) + entry->d_name).c_str(), O_RDWR | O_CLOEXEC)));
        char name[128] = {};
        if (!fd.ok() || ioctl(fd.get(), EVIOCGNAME(sizeof(name) - 1), name) < 0) continue;
        if (std::string_view(name) == kDeviceName) return fd;
    }
    LOG(ERROR) << kDeviceName << " not found";
    return {};
}

float readResonance() {
    std::string value;
    int frequency;
    // The node prints "175 Hz", or fails when the motor was never calibrated.
    if (::android::base::ReadFileToString(kFrequencyNode, &value) &&
        sscanf(value.c_str(), "%d", &frequency) == 1 && frequency >= kMinResonanceHz && frequency <= kMaxResonanceHz) {
        return frequency;
    }
    LOG(WARNING) << "Using the default motor resonance";
    return kDefaultResonanceHz;
}

ndk::ScopedAStatus unsupported() {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus illegalArgument() {
    return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
}

ndk::ScopedAStatus result(bool success) {
    return success ? ndk::ScopedAStatus::ok()
                   : ndk::ScopedAStatus::fromExceptionCode(EX_SERVICE_SPECIFIC);
}

}  // namespace

Vibrator::Vibrator() : mFd(openDevice()), mResonanceHz(readResonance()) {
    if (mFd.ok()) {
        mWorker = std::thread(&Vibrator::worker, this);
        mWorker.detach();  // The service lives as long as the process.
    }
}

bool Vibrator::stopLocked() {
    if (mEffectSlot < 0) return true;
    const int slot = mEffectSlot;
    mEffectSlot = -1;
    if (TEMP_FAILURE_RETRY(ioctl(mFd.get(), EVIOCRMFF, slot)) < 0) {
        PLOG(ERROR) << "Cannot stop the motor";
        return false;
    }
    return true;
}

bool Vibrator::playLocked(Step& step) {
    if (!stopLocked()) return false;
    const auto magnitude =
            static_cast<int16_t>(std::clamp(step.scale, 0.0f, 1.0f) * kMaxMagnitude);
    if (step.kind == Step::Kind::SILENCE || magnitude == 0) return true;

    ff_effect effect = {};
    effect.id = -1;
    int16_t patternData[3] = {step.patternId, 0, 0};
    std::vector<int8_t> samples;
    FifoData fifo = {};
    if (step.kind == Step::Kind::CONSTANT) {
        effect.type = FF_CONSTANT;
        effect.u.constant.level = magnitude;
        // The framework splits longer vibrations, but the driver field has 16 bits.
        effect.replay.length = static_cast<uint16_t>(std::min(step.durationMs, 0xffff));
    } else {
        effect.type = FF_PERIODIC;
        effect.u.periodic.waveform = FF_CUSTOM;
        effect.u.periodic.magnitude = magnitude;
        if (step.kind == Step::Kind::PATTERN) {
            effect.u.periodic.custom_data = patternData;
            effect.u.periodic.custom_len = sizeof(patternData);
        } else {
            samples = synthesize(step, mResonanceHz);
            fifo.length = samples.size();
            fifo.playRateHz = kSampleRateHz;
            fifo.data = samples.data();
            effect.u.periodic.custom_data = reinterpret_cast<int16_t*>(&fifo);
            effect.u.periodic.custom_len = sizeof(fifo);
        }
    }
    if (TEMP_FAILURE_RETRY(ioctl(mFd.get(), EVIOCSFF, &effect)) < 0) {
        PLOG(ERROR) << "Cannot load the vibration";
        return false;
    }
    mEffectSlot = effect.id;
    if (step.kind == Step::Kind::PATTERN) {
        // The driver rounds down. Wait for the brake to finish.
        step.durationMs = patternData[1] * 1000 + patternData[2] + 1;
    }
    input_event play = {};
    play.type = EV_FF;
    play.code = mEffectSlot;
    play.value = 1;
    if (TEMP_FAILURE_RETRY(write(mFd.get(), &play, sizeof(play))) != sizeof(play)) {
        PLOG(ERROR) << "Cannot start the vibration";
        stopLocked();
        return false;
    }
    return true;
}

bool Vibrator::start(std::vector<Step> steps, const std::shared_ptr<IVibratorCallback>& callback,
                     int32_t* totalMs) {
    std::lock_guard lock(mLock);
    mCurrentId++;
    // A replaced job that the worker has not taken yet still owes its callback.
    std::shared_ptr<IVibratorCallback> replaced = mPending ? mJob.callback : nullptr;
    mPending = false;
    bool success = true;
    if (!steps.empty() && steps.front().delayMs == 0) {
        success = playLocked(steps.front());
    } else {
        success = stopLocked();
    }
    if (success) {
        if (totalMs != nullptr) {
            *totalMs = 0;
            for (const Step& step : steps) {
                // Repeated pulses use the pattern that was just measured.
                *totalMs += step.delayMs +
                            (step.durationMs > 0 ? step.durationMs : steps.front().durationMs);
            }
        }
        mJob = {std::move(steps), callback, mCurrentId};
        mPending = true;
        mWake.notify_all();
    }
    if (replaced) replaced->onComplete();  // The AIDL method is oneway.
    return success;
}

void Vibrator::worker() {
    std::unique_lock lock(mLock);
    while (true) {
        mWake.wait(lock, [this] { return mPending; });
        Job job = std::move(mJob);
        mPending = false;
        const auto cancelled = [&] { return job.id != mCurrentId; };
        const auto sleep = [&](int32_t ms) {
            return !mWake.wait_for(lock, std::chrono::milliseconds(ms), cancelled);
        };
        bool completed = true;
        for (size_t i = 0; i < job.steps.size() && completed; i++) {
            Step& step = job.steps[i];
            if (i > 0 || step.delayMs > 0) {
                if (step.delayMs > 0) {
                    completed = stopLocked() && sleep(step.delayMs);
                }
                // setAmplitude() may have been called during the strong start.
                if (step.kind == Step::Kind::CONSTANT) step.scale = mAmplitude;
                completed = completed && playLocked(step);
            }
            completed = completed && sleep(step.durationMs);
        }
        if (!cancelled()) stopLocked();
        lock.unlock();
        if (job.callback) job.callback->onComplete();
        job = {};
        lock.lock();
    }
}

ndk::ScopedAStatus Vibrator::getCapabilities(int32_t* _aidl_return) {
    *_aidl_return = IVibrator::CAP_ON_CALLBACK | IVibrator::CAP_PERFORM_CALLBACK |
                    IVibrator::CAP_AMPLITUDE_CONTROL | IVibrator::CAP_EXTERNAL_CONTROL |
                    IVibrator::CAP_COMPOSE_EFFECTS | IVibrator::CAP_GET_RESONANT_FREQUENCY;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::off() {
    std::lock_guard lock(mLock);
    mCurrentId++;
    std::shared_ptr<IVibratorCallback> replaced = mPending ? mJob.callback : nullptr;
    mPending = false;
    mWake.notify_all();
    const bool success = stopLocked();
    if (replaced) replaced->onComplete();
    return result(success);
}

ndk::ScopedAStatus Vibrator::on(int32_t timeoutMs,
                                const std::shared_ptr<IVibratorCallback>& callback) {
    if (timeoutMs <= 0) return illegalArgument();
    Step step;
    step.kind = Step::Kind::CONSTANT;
    step.durationMs = timeoutMs;
    {
        std::lock_guard lock(mLock);
        step.scale = mAmplitude;
    }
    std::vector<Step> steps;
    if (timeoutMs >= kStrongStartMinMs) {
        steps.push_back(pattern(kStrongPattern, step.scale));
        step.durationMs -= kStrongPatternMs;
    }
    steps.push_back(step);
    return result(start(std::move(steps), callback, nullptr));
}

ndk::ScopedAStatus Vibrator::perform(Effect effect, EffectStrength strength,
                                     const std::shared_ptr<IVibratorCallback>& callback,
                                     int32_t* _aidl_return) {
    std::optional<Step> step = effectStep(effect);
    if (!step) return unsupported();
    switch (strength) {
        case EffectStrength::LIGHT:
            step->scale *= 0.50f;
            break;
        case EffectStrength::MEDIUM:
            step->scale *= 0.75f;
            break;
        case EffectStrength::STRONG:
            break;
        default:
            return unsupported();
    }
    std::vector<Step> steps = {*step};
    if (effect == Effect::DOUBLE_CLICK) {
        step->delayMs = kDoubleClickGapMs;
        steps.push_back(*step);
    }
    return result(start(std::move(steps), callback, _aidl_return));
}

ndk::ScopedAStatus Vibrator::getSupportedEffects(std::vector<Effect>* _aidl_return) {
    *_aidl_return = {Effect::CLICK, Effect::DOUBLE_CLICK, Effect::TICK,        Effect::THUD,
                     Effect::POP,   Effect::HEAVY_CLICK,  Effect::TEXTURE_TICK};
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::setAmplitude(float amplitude) {
    if (!(amplitude > 0.0f && amplitude <= 1.0f)) return illegalArgument();
    std::lock_guard lock(mLock);
    if (mExternalControl) return unsupported();
    mAmplitude = amplitude;
    if (mEffectSlot < 0) return ndk::ScopedAStatus::ok();
    input_event gain = {};
    gain.type = EV_FF;
    gain.code = FF_GAIN;
    gain.value = std::max(1, static_cast<int32_t>(amplitude * kMaxMagnitude));
    return result(TEMP_FAILURE_RETRY(write(mFd.get(), &gain, sizeof(gain))) == sizeof(gain));
}

ndk::ScopedAStatus Vibrator::setExternalControl(bool enabled) {
    std::lock_guard lock(mLock);
    mExternalControl = enabled;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getCompositionDelayMax(int32_t* maxDelayMs) {
    *maxDelayMs = kComposeDelayMaxMs;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getCompositionSizeMax(int32_t* maxSize) {
    *maxSize = kComposeSizeMax;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getSupportedPrimitives(std::vector<CompositePrimitive>* supported) {
    supported->clear();
    for (const auto& [primitive, step] : primitiveSteps()) supported->push_back(primitive);
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getPrimitiveDuration(CompositePrimitive primitive,
                                                  int32_t* durationMs) {
    const auto it = primitiveSteps().find(primitive);
    if (it == primitiveSteps().end()) return unsupported();
    if (it->second.kind == Step::Kind::PATTERN) {
        *durationMs = it->second.patternId == kStrongPattern ? kStrongPatternMs : kSoftPatternMs;
    } else {
        *durationMs = it->second.durationMs;
    }
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::compose(const std::vector<CompositeEffect>& composite,
                                     const std::shared_ptr<IVibratorCallback>& callback) {
    if (composite.empty() || composite.size() > kComposeSizeMax) return illegalArgument();
    std::vector<Step> steps;
    for (const CompositeEffect& effect : composite) {
        if (effect.delayMs < 0 || effect.delayMs > kComposeDelayMaxMs ||
            !(effect.scale >= 0.0f && effect.scale <= 1.0f)) {
            return illegalArgument();
        }
        const auto it = primitiveSteps().find(effect.primitive);
        if (it == primitiveSteps().end()) return unsupported();
        Step step = it->second;
        step.delayMs = effect.delayMs;
        step.scale *= effect.scale;
        steps.push_back(step);
    }
    return result(start(std::move(steps), callback, nullptr));
}

ndk::ScopedAStatus Vibrator::getResonantFrequency(float* resonantFreqHz) {
    *resonantFreqHz = mResonanceHz;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getSupportedAlwaysOnEffects(std::vector<Effect>*) {
    return unsupported();
}
ndk::ScopedAStatus Vibrator::alwaysOnEnable(int32_t, Effect, EffectStrength) {
    return unsupported();
}
ndk::ScopedAStatus Vibrator::alwaysOnDisable(int32_t) {
    return unsupported();
}
ndk::ScopedAStatus Vibrator::getQFactor(float*) {
    return unsupported();
}
ndk::ScopedAStatus Vibrator::getFrequencyResolution(float*) {
    return unsupported();
}
ndk::ScopedAStatus Vibrator::getFrequencyMinimum(float*) {
    return unsupported();
}
ndk::ScopedAStatus Vibrator::getBandwidthAmplitudeMap(std::vector<float>*) {
    return unsupported();
}
ndk::ScopedAStatus Vibrator::getPwlePrimitiveDurationMax(int32_t*) {
    return unsupported();
}
ndk::ScopedAStatus Vibrator::getPwleCompositionSizeMax(int32_t*) {
    return unsupported();
}
ndk::ScopedAStatus Vibrator::getSupportedBraking(std::vector<Braking>*) {
    return unsupported();
}
ndk::ScopedAStatus Vibrator::composePwle(const std::vector<PrimitivePwle>&,
                                         const std::shared_ptr<IVibratorCallback>&) {
    return unsupported();
}

}  // namespace aidl::android::hardware::vibrator
