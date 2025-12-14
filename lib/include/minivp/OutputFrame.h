//
// Created by Alexis Cassion on 11/12/2025.
//

#ifndef OUTPUTFRAME_H
#define OUTPUTFRAME_H

#endif //OUTPUTFRAME_H

#include <vector>

namespace minivp {
    struct OutputFrame {
        int width;
        int height;
        std::uint64_t timestamp;
        std::vector<std::uint8_t> rgb;
    };
}



