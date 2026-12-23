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

        // Wait before presenting so the PSP swaps buffers at VBlank.
        Platform::WaitForFrame();

        Render::FinishFrame();
    }

    void Shutdown() {
        Running = false;

        Render::Shutdown();
        Platform::Shutdown();
    }
}
