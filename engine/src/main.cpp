#include "Engine.h"
#include "game.h"

int main() {
    Engine::Init();

    if (!Engine::Running) {
        return 1;
    }

    Game::Init();

    while (Engine::Running && !Engine::Platform::ShouldQuit()) {
        Engine::Update();

        if (Engine::Running && !Engine::Platform::ShouldQuit()) {
            Game::Update();
        }
    }

    Game::Shutdown();
    Engine::Shutdown();

    return 0;
}
