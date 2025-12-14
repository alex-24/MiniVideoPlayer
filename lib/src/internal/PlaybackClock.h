//
// Created by Alexis Cassion on 12/12/2025.
//

#ifndef PLAYBACK_CLOCK_H
#define PLAYBACK_CLOCK_H
#include <thread>
#include <chrono>

namespace minivp {
    struct PlaybackClock {
    private:
        int64_t positionMsForResume_;
        std::chrono::steady_clock::time_point wallClockAtResume_;
        bool isRunning_;
        int64_t totalTimeMs_;

        void autoUpdatePositionMsForResume();
        void updatePositionMsForResume(int64_t positionMs);
        void updateWallClockAtResume();

    public:
        PlaybackClock();
        ~PlaybackClock();

        void play();

        void pause();

        void stop();

        void seekTo(int64_t positionMs, bool autoPlay = false);

        [[nodiscard]] int64_t getPositionMs() const;

        int64_t getTotalTimeMs() const;

        void setTotalTimeMs(int64_t totalTimeMs);

    };
}

#endif //PLAYBACK_CLOCK_H
