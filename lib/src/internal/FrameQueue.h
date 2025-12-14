//
// Created by Alexis Cassion on 12/12/2025.
//

#ifndef FRAMEQUEUE_H
#define FRAMEQUEUE_H
#include <functional>
#include <vector>

namespace minivp {
    struct OutputFrame;

    using FrameCallback = std::function<void(const minivp::OutputFrame&)>;

    constexpr int64_t MAX_FRAME_AGE_MS = 10000;

    struct FrameQueue {
    private:
        FrameCallback onFramePoppedCallback_;
        size_t bufferSize_;
        std::vector<OutputFrame> frameBuffer_;
        size_t itemCount_;
        size_t pushIndex_;
        size_t popIndex_;


    public:
        explicit FrameQueue(size_t capacity);
        ~FrameQueue();

        // todo: decide to expose vars in public api or no

        void setOnFramePoppedCallback(const FrameCallback& onFramePoppedCallback);

        [[nodiscard]] bool isEmpty() const;
        [[nodiscard]] bool isFull() const;

        bool push(const OutputFrame& frame);
        OutputFrame* peek();
        bool pop(OutputFrame& output);
        void flushDueFrames(std::vector<OutputFrame>& output, int64_t dtsMs);

        void onSeekRequested(int64_t posMs);

        [[nodiscard]] size_t getItemCount() const;
        [[nodiscard]] size_t getBufferSize() const;

    };
}
#endif //FRAMEQUEUE_H
