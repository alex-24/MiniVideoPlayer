//
// Created by Alexis Cassion on 12/12/2025.
//

#include "FfmpegDecoder.h"

#include <iostream>
#include <utility>

#include "minivp/OutputFrame.h"

namespace minivp {

    FfmpegDecoder::FfmpegDecoder() {
        avformat_network_init();
    }

    FfmpegDecoder::~FfmpegDecoder() {
        cleanup();
    }

    bool FfmpegDecoder::open(const std::string &filePath) {
        cleanup();
        filePath_ = filePath;

        if (avformat_open_input(&avFormatContext_, filePath_.c_str(), nullptr, nullptr) < 0) {
            std::cerr << "Could not open file " << filePath_ << std::endl;
            return false;
        }

        if (avformat_find_stream_info(avFormatContext_, nullptr) < 0) {
            std::cerr << "Could not find stream information" << std::endl;
            return false;
        }

        int bestVideoStreamIndex = av_find_best_stream(
            avFormatContext_,
            AVMEDIA_TYPE_VIDEO,
            -1,
            -1,
            nullptr,
            0);

        if (bestVideoStreamIndex < 0) {
            std::cerr << "Could not find video stream" << std::endl;
            return false;
        }

        videoStreamIndex_ = bestStreamIndex;
        avStream_ = avFormatContext_->streams[videoStreamIndex_];

        const AVCodec* avCodec = avcodec_find_decoder(avStream_->codecpar->codec_id);

        if (avCodec == nullptr) {
            std::cerr << "Could not find codec" << std::endl;
            return false;
        }

        avCodecContext_ = avcodec_alloc_context3(avCodec);
        if (avCodecContext_ == nullptr) {
            std::cerr << "Could not allocate AVCodecContext" << std::endl;
            return false;
        }

        if (avcodec_parameters_to_context(avCodecContext_, avStream_->codecpar)) {
            std::cerr << "Could not copy codec parameters" << std::endl;
            return false;
        }

        if (avcodec_open2(avCodecContext_, avCodec, nullptr) < 0) {
            std::cerr << "Could not open codec" << std::endl;
            return false;
        }

        avFrame_ = av_frame_alloc();
        if (avFrame_ == nullptr) {
            std::cerr << "Could not allocate AVFrame" << std::endl;
            return false;
        }

        avPacket_ = av_packet_alloc();
        if (avPacket_ == nullptr) {
            std::cerr << "Could not allocate AVPacket" << std::endl;
            return false;
        }

        if (avFormatContext_->duration != AV_NOPTS_VALUE) {
            totalDurationMs_ = avFormatContext_->duration * 1000 / AV_TIME_BASE;
        } else if (avStream_->duration != AV_NOPTS_VALUE) {
            const double seconds = avStream_->duration * av_q2d(avStream_->time_base);
            totalDurationMs_ = static_cast<int>(seconds * 1000.0);
        } else {
            totalDurationMs_ = 0;
        }

        currentPositionMs_ = 0;

        swsContext_ = sws_getContext(
            avCodecContext_->width,
            avCodecContext_->height,
            avCodecContext_->pix_fmt,
            avCodecContext_->width,
            avCodecContext_->height,
            AV_PIX_FMT_RGB24,
            SWS_BILINEAR,
            nullptr,
            nullptr,
            nullptr);

        if (swsContext_ == nullptr) {
            std::cerr << "Could not create swsContext" << std::endl;
            return false;
        }

        return true;
    }

    void FfmpegDecoder::setOnFrameDecodedCallback(FrameCallback onFrameDecodedCallback) {
        onFrameDecodedCallback_ = std::move(onFrameDecodedCallback);
    }

    void FfmpegDecoder::play() {
        if (isRunning_) {
            isPaused_ = false;
            return;
        }

        isRunning_ = true;
        isPaused_ = false;

        decodingThread_ = std::thread([this] () -> void { decodingLoop(); });
    }

    void FfmpegDecoder::pause() {
        isPaused_ = true;
    }

    void FfmpegDecoder::stop() {
        if (!isRunning_) {
            return;
        }

        isRunning_ = false;
        isPaused_ = false;

        if (decodingThread_.joinable()) {
            decodingThread_.join();
        }

        if (avFormatContext_ && videoStreamIndex_ >= 0) {
            av_seek_frame(avFormatContext_, videoStreamIndex_, 0, AVSEEK_FLAG_BACKWARD);
            avcodec_flush_buffers(avCodecContext_);
        }

        currentPositionMs_ = 0;
    }

    void FfmpegDecoder::seekTo(int64_t positionMs, bool autoPlay) {
        if (!avFormatContext_ || videoStreamIndex_ < 0) return;

        AVRational timeBase = avStream_->time_base;
        //int64_t targetPositionMs = positionMs / 1000 / timeBase.den;
        const auto targetPositionMs = static_cast<int64_t>((positionMs / 1000.0) / av_q2d(timeBase));

        if (av_seek_frame(avFormatContext_, videoStreamIndex_, targetPositionMs, AVSEEK_FLAG_ANY) < 0) {
            std::cerr << "Could not seek to position " << targetPositionMs << std::endl;
            return;
        }

        avcodec_flush_buffers(avCodecContext_);
        currentPositionMs_ = positionMs;
    }


    int64_t FfmpegDecoder::getPositionMs() const {
        return currentPositionMs_;
    }

    int64_t FfmpegDecoder::getTotalDurationMs() const {
        return totalDurationMs_;
    }

    void FfmpegDecoder::decodingLoop() {
        const int width = avCodecContext_->width;
        const int height = avCodecContext_->height;
        const int rgbStride = width * 3;
        const int rgbBufferSize = rgbStride * height;

        std::vector<uint8_t> rgbBuffer(rgbBufferSize);
        uint8_t* destinationSlice[1] = { rgbBuffer.data() };
        int destinationStride[1] = { rgbStride };

        // todo: separate concerns, keep 1 event loop thread + one frame flushing thread
        while (isRunning_) {
            if (isPaused_) {
                // crude pause; replace with condition_variable later
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }

            int ret = av_read_frame(avFormatContext_, avPacket_);
            if (ret < 0) {
                // EOF or error
                break;
            }

            if (avPacket_->stream_index != videoStreamIndex_) {
                av_packet_unref(avPacket_);
                continue;
            }

            // Send packet to decoder
            ret = avcodec_send_packet(avCodecContext_, avPacket_);
            if (ret < 0) {
                std::cerr << "Error sending packet to decoder\n";
                av_packet_unref(avPacket_);
                continue;
            }

            // Receive all available frames
            while (ret >= 0) {
                ret = avcodec_receive_frame(avCodecContext_, avFrame_);
                if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
                    break;
                } else if (ret < 0) {
                    std::cerr << "Error receiving frame from decoder\n";
                    break;
                }

                // Compute timestamp in ms
                std::int64_t pts = avFrame_->best_effort_timestamp;
                if (pts == AV_NOPTS_VALUE) {
                    pts = avFrame_->pts;
                }

                double seconds = 0.0;
                if (pts != AV_NOPTS_VALUE) {
                    seconds = pts * av_q2d(avStream_->time_base);
                }
                auto tsMs = static_cast<std::int64_t>(seconds * 1000.0);
                currentPositionMs_ = tsMs;

                // Convert to RGB24 using sws_scale
                sws_scale(
                    swsContext_,
                    avFrame_->data,
                    avFrame_->linesize,
                    0,
                    height,
                    destinationSlice,
                    destinationStride
                );

                // Build OutputFrame and call callback
                if (onFrameDecodedCallback_) {
                    OutputFrame out;
                    out.width = width;
                    out.height = height;
                    out.pixel_format = PixelFormat::RGB24;
                    out.ptsMs = tsMs;
                    out.rgb = rgbBuffer; // copy

                    // If frame wasn't accepted (queue full), wait a bit before continuing
                    if (!onFrameDecodedCallback_(out)) {
                        std::cerr << "[debug] Pending frame acceptation\n";
                        std::this_thread::sleep_for(std::chrono::milliseconds(10));
                    }
                }

                av_frame_unref(avFrame_);
            };

            av_packet_unref(avPacket_);
        }
        // flush decoder at end (optional)
        avcodec_send_packet(avCodecContext_, nullptr);
        while (avcodec_receive_frame(avCodecContext_, avFrame_) == 0) {
            // same as above if you want to emit remaining frames
            av_frame_unref(avFrame_);
        }

        isRunning_ = false;
        isPaused_ = false;
        currentPositionMs_ = 0;
    }

    void FfmpegDecoder::cleanup() {
        if (isRunning_) {
            isRunning_ = false;
            isPaused_ = false;
            if (decodingThread_.joinable()) {
                decodingThread_.join();
            }
        }

        if (avPacket_) {
            av_packet_free(&avPacket_);
        }
        if (avFrame_) {
            av_frame_free(&avFrame_);
        }
        if (swsContext_) {
            sws_freeContext(swsContext_);
            swsContext_ = nullptr;
        }
        if (avCodecContext_) {
            avcodec_free_context(&avCodecContext_);
        }
        if (avFormatContext_) {
            avformat_close_input(&avFormatContext_);
        }

        avStream_ = nullptr;
        videoStreamIndex_ = -1;
        totalDurationMs_ = 0;
        currentPositionMs_ = 0;
    }
}