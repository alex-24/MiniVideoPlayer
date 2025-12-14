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


    bool FrameQueue::isEmpty() const {
        return itemCount_ == 0;
    }

    bool FrameQueue::isFull() const {
        return itemCount_ == bufferSize_;
    }

    bool FrameQueue::push(const OutputFrame& frame) {
        if (!isFull()) {
            frameBuffer_[pushIndex_] = frame;
            pushIndex_++;
            pushIndex_ %= bufferSize_;
            itemCount_++;
            return true;
        }
        return false;
    }

     OutputFrame* FrameQueue::peek() {
        if (isEmpty()) { return nullptr; }

        return &frameBuffer_[popIndex_];
    }

     bool FrameQueue::pop(OutputFrame& output) {
        if (isEmpty()) { return false; }

        output = std::move(frameBuffer_[popIndex_]);

        popIndex_++;
        popIndex_ %= bufferSize_;
        itemCount_--;

        if (onFramePoppedCallback_) {
            onFramePoppedCallback_(output);
        }

        return true;
    }

     void FrameQueue::flushDueFrames(std::vector<OutputFrame>& output, const int64_t dtsMs) {
        OutputFrame outputFrame;

         while (const OutputFrame* frame = peek()) {
            if (frame->ptsMs > dtsMs) {
                break;
            }

            if (frame->ptsMs < dtsMs) {
                if (frame->ptsMs > dtsMs - MAX_FRAME_AGE_MS) {
                    output.push_back(*frame);
                }
                pop(outputFrame);
            }
         }
    }

    size_t FrameQueue::getItemCount() const {
        return itemCount_;
    }

    size_t FrameQueue::getBufferSize() const {
        return bufferSize_;
    }

    void FrameQueue::onSeekRequested(int64_t posMs) {
        pushIndex_ = 0;
        popIndex_ = 0;
        itemCount_ = 0;

    }

}
