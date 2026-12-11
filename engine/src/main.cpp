
#include "Engine.h"
#include "game.h"

int main(){
    Engine::Init();
    Game::Init();

    while (Engine::Running) {
        Engine::Update();
        Game::Update();
    }

    Game::Shutdown();
    Engine::Shutdown();

    return 0;
}