//
// Created by Alexis Cassion on 12/12/2025.
//

#include "../include/minivp/VideoProcessor.h"

#include "internal/PlaybackClock.h"
#include "internal/FfmpegDecoder.h"
#include "internal/FrameQueue.h"

namespace minivp {
    struct VideoProcessor::Impl {

    private:
        FfmpegDecoder decoder_;
        FrameQueue queue_;
        PlaybackClock playbackClock_;
        FrameCallback onFrameDecoded_;

    public:

        Impl(): queue_(FrameQueue()), playbackClock_(PlaybackClock()) {}

        FrameCallback onFrameDecoded = [this] (OutputFrame frame) -> void { queue_.onFrameDecoded(frame); };

        bool open(const std::string& path) {
            return decoder_.open(path);
        }

        void setFrameCallback(FrameCallback callback) {
            decoder_.setFrameCallback(onFrameDecoded);
            queue_.setFrameCallback(callback);
        }

        void play() {
            playbackClock_.play();
        }

        void pause() {
            playbackClock_.pause();
        }

        void stop() {
            playbackClock_.stop();
        }

        void seekTo(std::int64_t pos_ms) {
            playbackClock_.setPosition(pos_ms);
            decoder_.seekTo(pos_ms);
            queue_.onSeek(pos_ms);
        }

        [[nodiscard]] std::int64_t getTotalDurationMs() const {
            return decoder_.getTotalDurationMs();
        }

        [[nodiscard]] std::int64_t getPositionMs() const {
            return playbackClock_.getPositionMs();
        }
    };

    VideoProcessor::VideoProcessor(): _impl(std::make_unique<Impl>()) {}
    VideoProcessor::~VideoProcessor() = default;

    bool VideoProcessor::open(const std::string &path) {
        _impl->stop();
        return _impl->open(path);
    }

    void VideoProcessor::setFrameCallback(FrameCallback callback) {
        _impl->setFrameCallback(callback);
    }

    void VideoProcessor::play() {
        _impl->play();
    }

    void VideoProcessor::pause() {
        _impl->pause();
    }

    void VideoProcessor::stop() {
        _impl->stop();
    }

    void VideoProcessor::seekTo(std::int64_t pos_ms) {
        _impl->seekTo(pos_ms);
    }

    [[nodiscard]] std::int64_t VideoProcessor::getTotalDurationMs() const {
        return _impl->getTotalDurationMs();
    }

    [[nodiscard]] std::int64_t VideoProcessor::getPositionMs() const {
        return _impl->getPositionMs();
    }

}
