//
// Created by Alexis Cassion on 11/12/2025.
//

#ifndef OUTPUTFRAME_H
#define OUTPUTFRAME_H

#include <vector>

namespace minivp {
    enum class PixelFormat {
        RGB24, // 3 bytes per pixel: R, G, B
    };

    struct OutputFrame {
        int width;
        int height;
        PixelFormat pixel_format;
        std::uint64_t ptsMs;
        std::vector<std::uint8_t> rgb;
    };
}

#endif //OUTPUTFRAME_H


