/*

Open Melty Game

*/

// Engine Api
#include "Classes/Image.h"
#include "Character.h"
#include "Engine.h"
#include "Services/Audio.h"
#include "Core/Renderer.h"

// funni
namespace M = Engine::Math;

namespace Game {

    Character Char;
    Engine::Audio::SoundId test = 0;

    void Init() {
       Char = Character();
       test = Engine::Audio::LoadStream("assets/testaudio.mp3");
       Engine::Audio::Play(test);
    }

    void Update(float dt) {
        Char.Update(dt);
        (void)dt;
    }

    void Render() {
        Char.Render();
    }

    void Shutdown() {
    }

}
