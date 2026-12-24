/*

Open Melty Game

*/

// Engine Api
#include "Classes/Image.h"
#include "Character.h"
#include "Engine.h"

// funni
namespace M = Engine::Math;

namespace Game {

    Character Char;

    void Init() {
       Char = Character();
    }

    void Update(float dt) {
        // Engine::Logger::Info("Game Update");
        
        Char.Update(dt);


        (void)dt;
    }

    void Render() {
        Char.Render();
    }

    void Shutdown() {

    }

}
