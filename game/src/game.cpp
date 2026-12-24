/*

Open Melty Game

*/

// Engine Api
#include "Classes/Image.h"
#include "Engine.h"

// funni
namespace M = Engine::Math;

namespace Game {

    Engine::Image Yoink;

    void Init() {
        if (!Yoink.Load("assets/yoink.jpg")) {
            Engine::Logger::Info("Failed to load yoink.jpg");
            return;
        }

        Engine::Logger::Info("Image loaded successfully");
    }

    void Update(float dt) {
        // Engine::Logger::Info("Game Update");
        (void)dt;
    }

    void Render() {
        Engine::Renderer::DrawImage(
            Yoink,
            128, 128, // Width, Height
            0, 0      // X, Y
        );
    }

    void Shutdown() {

    }

}
