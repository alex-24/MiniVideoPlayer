//
// Created by Alexis Cassion on 12/12/2025.
//

#ifndef FFMPEGDECODER_H
#define FFMPEGDECODER_H

extern "C" {
    #include <libavcodec/avcodec.h>
    #include <libavformat/avformat.h>
    #include <libswscale/swscale.h>
    #include <libavutil/imgutils.h>
}

namespace minivp {
    struct FfmpegDecoder {

    };
}

#endif //FFMPEGDECODER_H
