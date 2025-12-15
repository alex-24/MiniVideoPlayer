//
// Created by Alexis Cassion on 12/12/2025.
//

#include "FrameQueue.h"

#include <cassert>

#include "minivp/OutputFrame.h"

namespace minivp {

    FrameQueue::FrameQueue(const size_t capacity):
    bufferSize_(capacity > 0? capacity : 1),
    frameBuffer_(bufferSize_),
    itemCount_(0),
    pushIndex_(0),
    popIndex_(0) {
        assert(bufferSize_ > 0);
    }

    FrameQueue::~FrameQueue() = default;

    void FrameQueue::setOnFramePoppedCallback(const FrameCallback& onFramePoppedCallback) {
        onFramePoppedCallback_ = onFramePoppedCallback;
    }


    bool FrameQueue::isEmpty() {
        mutex_.lock();
        const bool res = itemCount_ == 0;
        mutex_.unlock();
        return res;
    }

    bool FrameQueue::isFull() {
        mutex_.lock();
        const bool res = itemCount_ == bufferSize_;
        mutex_.unlock();
        return res;
    }

    bool FrameQueue::push(const OutputFrame& frame) {
        mutex_.lock();
        if (!isFull()) {
            frameBuffer_[pushIndex_] = frame;
            pushIndex_++;
            pushIndex_ %= bufferSize_;
            itemCount_++;
            mutex_.unlock();
            return true;
        }
        mutex_.unlock();
        return false;
    }

     OutputFrame* FrameQueue::peek() {
        if (isEmpty()) { return nullptr; }

        return &frameBuffer_[popIndex_];
    }

     bool FrameQueue::pop(OutputFrame& output) {
        mutex_.lock();
        if (isEmpty()) { return false; }

        output = std::move(frameBuffer_[popIndex_]);

        popIndex_++;
        popIndex_ %= bufferSize_;
        itemCount_--;

        if (onFramePoppedCallback_) {
            onFramePoppedCallback_(output);
        }

        mutex_.unlock();
        return true;
    }

     void FrameQueue::flushDueFrames(std::vector<OutputFrame>& output, const int64_t dtsMs) {
        mutex_.lock();
        OutputFrame outputFrame;

         while (const OutputFrame* frame = peek()) {
            if (frame->ptsMs > dtsMs) {
                break;
            }

            if (frame->ptsMs <= dtsMs) {
                if (frame->ptsMs > dtsMs - MAX_FRAME_AGE_MS) {
                    output.push_back(*frame);
                }
                pop(outputFrame);
            }
         }
        mutex_.unlock();
    }

    size_t FrameQueue::getItemCount() {
        mutex_.lock();
        const size_t res = itemCount_;
        mutex_.unlock();
        return res;
    }

    size_t FrameQueue::getBufferSize() {
        mutex_.lock();
        const size_t res = bufferSize_;
        mutex_.unlock();
        return res;
    }

    void FrameQueue::onSeekRequested(int64_t posMs) {
        mutex_.lock();
        pushIndex_ = 0;
        popIndex_ = 0;
        itemCount_ = 0;
        mutex_.unlock();
    }
}
