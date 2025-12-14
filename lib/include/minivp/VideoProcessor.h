//
// Created by Alexis Cassion on 11/12/2025.
//

#ifndef VIDEOPROCESSOR_H
#define VIDEOPROCESSOR_H
#include <functional>
#include <string>

#include "OutputFrame.h"

namespace minivp {

    enum class PlaybackState {
        Idle,
        Playing,
        Paused,
        Finished,
    };

    struct VideoProcessor {
    private:
        PlaybackState playbackState_;
        struct Impl;
        std::unique_ptr<Impl> impl_;

    public:
        VideoProcessor();
        ~VideoProcessor();

        // prevent copy operations
        VideoProcessor(const VideoProcessor& original) = delete;
        VideoProcessor& operator=(const VideoProcessor& original) = delete;

        // allow move operations
        VideoProcessor(VideoProcessor&& source) noexcept;
        VideoProcessor& operator=(VideoProcessor&& source) noexcept;


        using FrameCallback = std::function<void(const minivp::OutputFrame&)>;


        /**
         * Open the media source
         *
         * @param path path to the file to process
         * @return true if the file is successfully opened, false otherwise
         */
        [[nodiscard]] bool open(const std::string& path) const;

        /**
         * Register a callback to receive frames once processed
         *
         * @param callback the function to execute once the frame has been processed
         */
        void setFrameCallback(const FrameCallback& callback) const;

        /**
         * Fills @param output with the frames that have been processed and are ready to display since the last flush() call.
         */
        void flushDueFrames(std::vector<OutputFrame>& output) const;

        /**
         * Plays the media file from de current position (default: beginning)
         */
        void play();

        /**
         * Pauses the media playback at the current position and frame + stops the buffering if the buffer is already filled
         */
        void pause();

        /**
         * Stops the media playback and resets the position
         */
        void stop();

        /**
         * Moves the playback position to the desired position
         *
         * @param pos_ms position to seek to in milliseconds
         */
        void seekTo(std::int64_t pos_ms) const;

        /**
         * Gives the total duration of the playback media
         *
         * @return the total duration of the media
         */
        [[nodiscard]] std::int64_t getTotalDurationMs() const;

        /**
         * Gives the current position in the playback media
         *
         * @return the current position of the playback
         */
        [[nodiscard]] std::int64_t getPositionMs() const;

    };
}

#endif //VIDEOPROCESSOR_H