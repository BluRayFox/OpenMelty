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
       test = Engine::Audio::Load("assets/testaudio.mp3");
       Engine::Audio::Play(test);
    }

    void Update(float dt) {
        Char.Update(dt);
        (void)dt;
    }

    void Render() {
        Char.Render();

        // Temporary audio diagnostics: three bars, top-left.
        // Top = audio backend initialized; middle = file loaded; bottom = sound ID valid.
        const bool audioReady = Engine::Audio::IsInitialized();
        Engine::Renderer::DrawRectangle(8, 8, 36, 12,
            audioReady ? Engine::Renderer::Color::Green : Engine::Renderer::Color::Red);
        Engine::Renderer::DrawRectangle(8, 24, 36, 12,
            test != 0 ? Engine::Renderer::Color::Green : Engine::Renderer::Color::Red);
        Engine::Renderer::DrawRectangle(8, 40, 36, 12,
            test != 0 ? Engine::Renderer::Color::Blue : Engine::Renderer::Color::Red);
    }

    void Shutdown() {
    }

}
