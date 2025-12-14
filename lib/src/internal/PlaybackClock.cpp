//
// Created by Alexis Cassion on 12/12/2025.
//

#include "PlaybackClock.h"

namespace minivp {

    PlaybackClock::PlaybackClock():
        positionMsForResume_(0),
        wallClockAtResume_(std::chrono::steady_clock::now()),
        isRunning_(false),
        totalTimeMs_(0)
    {}

    PlaybackClock::~PlaybackClock() = default;

    void PlaybackClock::autoUpdatePositionMsForResume() {
        positionMsForResume_ = getPositionMs();
    }

    void PlaybackClock::updatePositionMsForResume(int64_t positionMs) {
        positionMsForResume_ = positionMs;
    }

    void PlaybackClock::updateWallClockAtResume() {
        wallClockAtResume_ = std::chrono::steady_clock::now();
    }

    void PlaybackClock::play() {
        isRunning_ = true;
        updateWallClockAtResume();
    }

    void PlaybackClock::pause() {
        isRunning_ = false;
        autoUpdatePositionMsForResume();
    }

    void PlaybackClock::stop() {
        isRunning_ = false;
        wallClockAtResume_ = std::chrono::steady_clock::now();
        positionMsForResume_ = 0;
        totalTimeMs_ = 0;
    }

    void PlaybackClock::seekTo(const int64_t positionMs, const bool autoPlay) {

        int64_t sanitizedPosMs = positionMs;

        if (positionMs < 0) {
            sanitizedPosMs = 0;
        } else if (positionMs > 0) {

        }

        updatePositionMsForResume(sanitizedPosMs);

        if (autoPlay) {
            play();
        }
    }

    int64_t PlaybackClock::getPositionMs() const {
        int64_t deltaMs = 0;

        if (isRunning_) {
            deltaMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - wallClockAtResume_
            ).count();
        }

        return positionMsForResume_ + deltaMs;
    }

    int64_t PlaybackClock::getTotalTimeMs() const {
        return totalTimeMs_;
    }

    void PlaybackClock::setTotalTimeMs(int64_t totalTimeMs) {
        totalTimeMs_ = totalTimeMs;
    }
}
