#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <atomic>

#include "minivp/OutputFrame.h"
#include "minivp/VideoProcessor.h"

static void write_ppm(const minivp::OutputFrame& f, const std::string& path) {
    // RGB24 PPM (P6)
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << f.width << " " << f.height << "\n255\n";
    out.write(reinterpret_cast<const char*>(f.rgb.data()),
              static_cast<std::streamsize>(f.rgb.size()));
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: minivp_cli <path/to/video.mp4> [max_seconds]\n";
        return 1;
    }

    const std::string path = argv[1];
    const int maxSeconds = (argc >= 3) ? std::stoi(argv[2]) : 5;

    minivp::VideoProcessor processor;
    if (!processor.open(path)) {
        std::cerr << "open() failed\n";
        return 2;
    }

    std::cout << "Opened: " << path << "\n";
    std::cout << "Total duration (ms): " << processor.getTotalDurationMs() << "\n";

    std::atomic<int> frameCount{0};
    std::atomic<bool> wroteFirst{false};

    processor.setFrameCallback([&](const minivp::OutputFrame& f) {
        const int n = ++frameCount;

        // Print occasionally to avoid spamming
        if (n <= 5 || (n % 30 == 0)) {
            std::cout << "Frame #" << n
                      << " ptsMs=" << f.ptsMs
                      << " " << f.width << "x" << f.height
                      << " rgbBytes=" << f.rgb.size()
                      << "\n";
        }

        if (!wroteFirst.exchange(true)) {
            write_ppm(f, "frame0.ppm");
            std::cout << "Wrote frame0.ppm\n";
        }
    });

    processor.play();

    // Let it run a bit
    std::vector<minivp::OutputFrame> out;
    for (int i = 0; i < maxSeconds * 100; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        processor.flushDueFrames(out);
    }

    processor.stop();
    std::cout << "Stopped. Decoded frames: " << frameCount.load() << "\n";
    return 0;
}