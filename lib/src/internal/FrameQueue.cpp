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
        if (itemCount_ < bufferSize_) {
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
        if (itemCount_ == 0) {
            mutex_.unlock();
            return false;
        }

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

     void FrameQueue::flushDueFrames(std::vector<OutputFrame>& output, const int64_t ptsMs) {
        mutex_.lock();
        OutputFrame outputFrame;

        u_int count = 0;

        // Process all frames that are due (ptsMs <= dtsMs)
        while (itemCount_ > 0) {
            const OutputFrame* frame = &frameBuffer_[popIndex_];
            
            // If this frame is in the future, stop processing
            if (frame->ptsMs > ptsMs) {
                break;
            }

            // Frame is due - add to output if not too old, then pop it
            if (frame->ptsMs > ptsMs - MAX_FRAME_AGE_MS) {
                output.push_back(*frame);
            }
            
            // Pop the frame
            outputFrame = std::move(frameBuffer_[popIndex_]);
            popIndex_++;
            popIndex_ %= bufferSize_;
            itemCount_--;

            if (onFramePoppedCallback_) {
                onFramePoppedCallback_(outputFrame);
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
