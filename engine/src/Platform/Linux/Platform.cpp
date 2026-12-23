/*

Platform.h implementation for Linux.

*/

#include "Core/Platform.h"
#include <thread>
#include <chrono>

void Engine::Platform::Init(){
}

void Engine::Platform::WaitForFrame(){
    std::this_thread::sleep_for(
        std::chrono::milliseconds(16)
    );
}

void Engine::Platform::Shutdown(){
}