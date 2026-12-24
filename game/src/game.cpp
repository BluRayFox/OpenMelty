/*

Open Melty Game

*/

// Engine Api
#include "Classes/Image.h"
#include "Character.h"
#include "Engine.h"
#include "Services/Audio.h"

// funni
namespace M = Engine::Math;

namespace Game {

    Character Char;
    Engine::Audio::SoundId test;

    void Init() {
       Char = Character();
       test = Engine::Audio::Load("assets/testaudio.mp3");
       Engine::Audio::Play(test);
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
