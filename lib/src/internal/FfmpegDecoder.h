//
// Created by Alexis Cassion on 12/12/2025.
//

#ifndef FFMPEGDECODER_H
#define FFMPEGDECODER_H
#include <cstdint>
#include <functional>
#include <thread>
#include <atomic>
#include <string>

extern "C" {
    #include <libavcodec/avcodec.h>
    #include <libavformat/avformat.h>
    #include <libswscale/swscale.h>
    #include <libavutil/imgutils.h>
}

namespace minivp {
    struct OutputFrame;
    using FrameCallback = std::function<bool(const OutputFrame&)>; // Returns true if frame was accepted

    struct FfmpegDecoder {
    private:
        std::string filePath_;
        FrameCallback onFrameDecodedCallback_;
        AVFormatContext* avFormatContext_ = nullptr;
        AVCodecContext* avCodecContext_ = nullptr;
        AVStream* avStream_ = nullptr;
        int videoStreamIndex_ = -1;

        SwsContext* swsContext_ = nullptr;
        AVFrame* avFrame_ = nullptr;
        AVPacket* avPacket_ = nullptr;

        std::thread decodingThread_;
        std::atomic<bool> isRunning_{false};
        std::atomic<bool> isPaused_{false};

        int64_t totalDurationMs_ = 0;
        std::atomic<int64_t> currentPositionMs_ = 0;
        void cleanup();
        void decodingLoop();

    public:
        FfmpegDecoder();
        ~FfmpegDecoder();
        FfmpegDecoder(const FfmpegDecoder &) = delete;
        FfmpegDecoder &operator=(const FfmpegDecoder &) = delete;
        FfmpegDecoder(FfmpegDecoder &&) noexcept;
        FfmpegDecoder &operator=(FfmpegDecoder &&) noexcept;


        bool open(const std::string &filePath);
        void setOnFrameDecodedCallback(FrameCallback onFrameDecodedCallback);
        void play();
        void pause();
        void stop();
        void seekTo(int64_t positionMs, bool autoPlay = false);
        [[nodiscard]] int64_t getPositionMs() const;
        [[nodiscard]] int64_t getTotalDurationMs() const;
    };
}

#endif //FFMPEGDECODER_H
