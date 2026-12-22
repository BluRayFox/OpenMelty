/*

Test game - testing engine features and code examples.
Not a real game.

*/

// Engine Api
#include "Engine.h"

// funni
namespace M = Engine::Math;

namespace Game {

    void Init(){
        Engine::Logger::Info("Game Inited");
    };

    void Update(){
        Engine::Logger::Info("Game Update");
    };

    void Shutdown(){

    };

}