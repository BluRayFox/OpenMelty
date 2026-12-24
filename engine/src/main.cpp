#include "Engine.h"
#include "game.h"

int main() {
    Engine::Init();

    if (!Engine::Running) {
        return 1;
    }

    Game::Init();

    while (Engine::Running) {
        Engine::Platform::UpdateInput();

        if (Engine::Platform::ShouldQuit()) {
            break;
        }

        Game::Update();
        Game::Render();

        Engine::Update();
    }

    Game::Shutdown();
    Engine::Shutdown();

    return 0;
}
