#include <SDL.h>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

#include "minivp/VideoProcessor.h"
#include "minivp/OutputFrame.h"

#define MINI_VP_EXIT_FAILURE_OPEN_VIDEO_FILE 2
#define SDL_EXIT_FAILURE_CREATE_TEXTURE 3
#define SDL_EXIT_FAILURE_UPDATE_TEXTURE 4

#define DEFAULT_WINDOW_WIDTH 200
#define DEFAULT_WINDOW_HEIGHT 200

void quit(const std::string& message, int code);
void handleEvents(bool* isRunning, SDL_Event* event);
void displayTexture(int& textureWidth, int& textureHeight, SDL_Texture** texture, SDL_Renderer* renderer, SDL_Window* window, const minivp::OutputFrame& outputFrame);
void updateTexture(int& textureWidth, int& textureHeight, SDL_Texture** texture, SDL_Renderer* renderer, const minivp::OutputFrame& outputFrame);

int main() {

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_EVENTS) < 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
        exit(EXIT_FAILURE);
    }

    auto* videoProcessor = new minivp::VideoProcessor();

    if (!videoProcessor->open("../../../lib/test_resources/nightwish_elan_piano_tutorial.mp4")) {
        std::cerr << "Failed to open video file" << std::endl;
        exit(MINI_VP_EXIT_FAILURE_OPEN_VIDEO_FILE);
    }

    SDL_Texture* texture = nullptr;
    int textureWidth = DEFAULT_WINDOW_WIDTH;
    int textureHeight = DEFAULT_WINDOW_HEIGHT;
    bool isRunning = true;

    videoProcessor->play();
    bool isPlaying = true;



    SDL_Window* window = SDL_CreateWindow(
        "MiniVideoPlayer",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        textureWidth,
        textureHeight,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!window || !renderer) {
        quit("Failed to create renderer", MINI_VP_EXIT_FAILURE_OPEN_VIDEO_FILE);//todo
    }

    videoProcessor->setFrameCallback(
        [&textureWidth, &textureHeight, &texture, renderer, window](const minivp::OutputFrame &frame) -> bool {
        std::cout << "Frame: " << frame.width << "x" << frame.height << "  " << frame.ptsMs << std::endl;
        displayTexture(textureWidth, textureHeight, &texture, renderer, window, frame);
        return true;
    });


    SDL_Event event;
    std::vector<minivp::OutputFrame> dueFrames;

    uint32_t lastUpdateTime = 0;

    while (isRunning) {
        handleEvents(&isRunning, &event);

        dueFrames.clear();
        videoProcessor->flushDueFrames(dueFrames);
        const uint32_t now = SDL_GetTicks();
        
        // Update window title periodically
        if (now - lastUpdateTime > 500) {
            lastUpdateTime = now;
            const auto pos = videoProcessor->getPositionMs();
            const auto duration = videoProcessor->getTotalDurationMs();
            std::string title = "MiniVideoPlayer | " + std::to_string(pos) + " / " + std::to_string(duration) + " ms [" + (isPlaying ? "Playing" : "Stopped") + "]";
            SDL_SetWindowTitle(window, title.c_str());
        }

        std::cout << "dueFrames.empty()" << std::to_string(dueFrames.size()) << std::endl;

        //todo improve stopping condition
        if (videoProcessor->getPositionMs() >= videoProcessor->getTotalDurationMs() && dueFrames.empty()) {
            isRunning = false;
        }
    }

    videoProcessor->stop();
    quit("App closed", EXIT_SUCCESS);
}


void quit(const std::string& message, const int code) {
    SDL_Quit();

    if (message.length()>1) {
        std::cout << message << std::endl;
    }

    exit(code);
}

void handleEvents(bool* isRunning, SDL_Event* event) {
    while (SDL_PollEvent(event)) {
        if (event->type == SDL_QUIT) {
            *isRunning = false;
        }
    }
}

void displayTexture(
    int& textureWidth,
    int& textureHeight,
    SDL_Texture **texture,
    SDL_Renderer* renderer,
    SDL_Window* window,
    const minivp::OutputFrame& frame) {

    updateTexture(textureWidth, textureHeight, texture, renderer, frame);

    SDL_RenderClear(renderer);

    if (texture) {
        int windowWidth = 0;
        int windowHeight = 0;
        SDL_GetWindowSize(window, &windowWidth, &windowHeight);
        SDL_Rect dst {0, 0, windowWidth, windowHeight};
        SDL_RenderCopy(renderer, *texture, nullptr, &dst);
    }

    SDL_RenderPresent(renderer);
}

void updateTexture(
    int& textureWidth,
    int& textureHeight,
    SDL_Texture** texture,
    SDL_Renderer* renderer,
    const minivp::OutputFrame& outputFrame) {


    if (outputFrame.width != textureWidth || outputFrame.height != textureHeight) {
        if (*texture != nullptr) {
            SDL_DestroyTexture(*texture);
        }

        textureWidth = outputFrame.width;
        textureHeight = outputFrame.height;

        *texture = SDL_CreateTexture(
            renderer,
            SDL_PIXELFORMAT_RGB24,
            SDL_TEXTUREACCESS_STREAMING,
            textureWidth,
            textureHeight);

        if (*texture == nullptr) {
            quit("Failed to create texture", SDL_EXIT_FAILURE_CREATE_TEXTURE);
        }
    }


    const int expectedSize = textureWidth * textureHeight * 3;
    if ( outputFrame.rgb.size() == expectedSize) {
        if (const int pitch = textureWidth * 3; SDL_UpdateTexture(*texture, nullptr, outputFrame.rgb.data(), pitch) != 0) {
            quit("Failed to update texture", SDL_EXIT_FAILURE_UPDATE_TEXTURE);
        }
    } else {
        std::cout << "Size mismatch: " << expectedSize << " vs " << outputFrame.rgb.size() << std::endl;
    }

}