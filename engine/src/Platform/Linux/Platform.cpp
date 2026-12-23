/*
    Linux platform implementation.
*/

#include "Core/Platform.h"

#include <thread>
#include <chrono>

void Engine::Platform::Init() {
}

bool Engine::Platform::ShouldQuit() {
    return false;
}

void Engine::Platform::WaitForFrame() {
    std::this_thread::sleep_for(std::chrono::milliseconds(16));
}

void Engine::Platform::Shutdown() {
}
