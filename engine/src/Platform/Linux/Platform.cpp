/*
    Linux platform implementation.
*/

#include "Core/Platform.h"

#include <SDL2/SDL.h>

#include <chrono>
#include <thread>

namespace {
    bool ExitRequested = false;
}

void Engine::Platform::Init() {
    ExitRequested = false;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        ExitRequested = true;
    }
}

bool Engine::Platform::ShouldQuit() {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT ||
            (event.type == SDL_WINDOWEVENT &&
             event.window.event == SDL_WINDOWEVENT_CLOSE) ||
            (event.type == SDL_KEYDOWN &&
             event.key.keysym.sym == SDLK_ESCAPE)) {
            ExitRequested = true;
        }
    }

    return ExitRequested;
}

void Engine::Platform::WaitForFrame() {
    std::this_thread::sleep_for(std::chrono::milliseconds(16));
}

void Engine::Platform::Shutdown() {
    SDL_Quit();
}
