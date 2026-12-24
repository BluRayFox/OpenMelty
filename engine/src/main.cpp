#include "Engine.h"
#include "game.h"

#include <chrono>

int main() {
    Engine::Init();

    if (!Engine::Running) {
        return 1;
    }

    Game::Init();

    using Clock = std::chrono::steady_clock;
    auto previousFrame = Clock::now();

    while (Engine::Running) {
        Engine::Platform::UpdateInput();

        if (Engine::Platform::ShouldQuit()) {
            break;
        }

        const auto currentFrame = Clock::now();
        const float dt = std::chrono::duration<float>(
            currentFrame - previousFrame
        ).count();
        previousFrame = currentFrame;

        Game::Update(dt);
        Game::Render();

        Engine::Update();
    }

    Game::Shutdown();
    Engine::Shutdown();

    return 0;
}
