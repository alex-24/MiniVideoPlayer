//
// Created by Alexis Cassion on 12/12/2025.
//

#include <vector>
#include <thread>
#include <chrono>

#include "../include/minivp/VideoProcessor.h"

#include "internal/PlaybackClock.h"
#include "internal/FfmpegDecoder.h"
#include "internal/FrameQueue.h"

namespace minivp {

    struct VideoProcessor::Impl {

    private:
        FfmpegDecoder videoDecoder_;
        FrameQueue frameQueue_;
        PlaybackClock playbackClock_;
        FrameCallback onFrameDecoded_ = [this] (const OutputFrame& frame) -> bool { return frameQueue_.push(frame); };

    public:
        Impl():
        frameQueue_(FrameQueue(600)),
        playbackClock_(PlaybackClock())
        {
            videoDecoder_.setOnFrameDecodedCallback(onFrameDecoded_);
        }


        bool open(const std::string& path) {
            stop();
            const bool res = videoDecoder_.open(path);
            if (res) {
                playbackClock_.setTotalTimeMs(videoDecoder_.getTotalDurationMs());
            } else {
                playbackClock_.setTotalTimeMs(0);
            }
            return res;
        }

        void setFrameCallback(const FrameCallback& callback) {
            frameQueue_.setOnFramePoppedCallback(callback);
        }

        void flushDueFrames(std::vector<OutputFrame>& output, const int64_t dtsMs) {
            frameQueue_.flushDueFrames(output, dtsMs);
        }

        void play() {
            videoDecoder_.play();
            
            // Wait for initial buffering (at least 30 frames or 1 second worth)
            const size_t minBufferFrames = 30;
            const int maxWaitMs = 5000; // Don't wait more than 5 seconds
            int waitedMs = 0;
            while (frameQueue_.getItemCount() < minBufferFrames && waitedMs < maxWaitMs) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                waitedMs += 10;
            }
            
            // Start playback clock after buffering
            playbackClock_.play();
        }

        void pause() {
            playbackClock_.pause();
            videoDecoder_.pause();
        }

        void stop() {
            playbackClock_.stop();
            videoDecoder_.stop();
        }

        void seekTo(std::int64_t posMs) {
            playbackClock_.pause();
            frameQueue_.onSeekRequested(posMs);
            videoDecoder_.seekTo(posMs);
            playbackClock_.seekTo(posMs, true);
        }

        [[nodiscard]] std::int64_t getTotalDurationMs() const {
            return playbackClock_.getTotalTimeMs();
        }

        [[nodiscard]] std::int64_t getPositionMs() const {
            return playbackClock_.getPositionMs();
        }
    };

    VideoProcessor::VideoProcessor():
    playbackState_(PlaybackState::Idle),
    impl_(std::make_unique<Impl>())
    {}

    VideoProcessor::~VideoProcessor() = default;

    bool VideoProcessor::open(const std::string &path) {
        playbackState_ = PlaybackState::Idle;
        impl_->stop();
        return impl_->open(path);
    }

    void VideoProcessor::setFrameCallback(const FrameCallback& callback) const {
        impl_->setFrameCallback(callback);
    }

    void VideoProcessor::flushDueFrames(std::vector<OutputFrame>& output) const {
        if (playbackState_ != PlaybackState::Playing) { return; }

        impl_->flushDueFrames(output, impl_->getPositionMs());
    }

    void VideoProcessor::play() {
        impl_->play();
        playbackState_ = PlaybackState::Playing;
    }

    void VideoProcessor::pause() {
        impl_->pause();
        playbackState_ = PlaybackState::Paused;
    }

    void VideoProcessor::stop() {
        impl_->stop();
        playbackState_ = PlaybackState::Idle;
    }

    void VideoProcessor::seekTo(std::int64_t pos_ms) const {
        impl_->seekTo(pos_ms);
    }

    [[nodiscard]] std::int64_t VideoProcessor::getTotalDurationMs() const {
        return impl_->getTotalDurationMs();
    }

    [[nodiscard]] std::int64_t VideoProcessor::getPositionMs() const {
        return impl_->getPositionMs();
    }

}
