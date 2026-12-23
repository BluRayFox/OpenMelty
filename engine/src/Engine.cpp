#include "Core/Logger.h"
#include "Core/Renderer.h"
#include "Core/Platform.h"

namespace Log = Engine::Logger;
namespace Render = Engine::Renderer;

namespace Engine {
    bool Running = false;
    const unsigned short Version = 1;

    void Init() {
        Platform::Init();

        if (!Render::Init()) {
            Platform::Shutdown();
            return;
        }

        Log::Info("Engine Started.");
        Running = true;
    }

    void Update() {
        if (!Running) {
            return;
        }

        Render::BeginFrame();
        Render::Render();
        Render::FinishFrame();

        // Wait for the platform's frame boundary before swapping buffers.
        Platform::WaitForFrame();

        Render::PresentFrame();
    }

    void Shutdown() {
        Running = false;

        Render::Shutdown();
        Platform::Shutdown();
    }
}
