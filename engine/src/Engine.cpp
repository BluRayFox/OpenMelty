
#include "iostream"

#include "Core/Logger.h"
#include "Core/Renderer.h"
#include "Core/Platform.h"

#include <chrono>
#include <thread>

using ms = std::chrono::milliseconds;
using sec = std::chrono::seconds;

namespace Log = Engine::Logger;
namespace Render = Engine::Renderer;

namespace Engine {
    bool Running = false;
    const unsigned short Version = 1;

    /*\ CONFIG \*/
    struct {
        bool VSync = false;
        bool FramerateLimitEnabled = true;
        int FramerateLimit = 30;
    } Config;

    void Init(){
        Platform::Init();
        Render::Init();
        Log::Info("Engine Started.");

         std::cout << "test";

        Running = true;
    };

    void Update(){
        if (!Running){
            return;
        }
           
        // Do stuff

        Render::BeginFrame();
        Render::Render();
        Render::FinishFrame();

        Platform::WaitForFrame();

        // Sleep
        //if (Config.FramerateLimitEnabled) {
            // auto delay = std::chrono::duration<float>(1.0f / Config.FramerateLimit);
            // std::this_thread::sleep_for(delay);
        //}
    };

    void Shutdown(){
        Running = false;

        Renderer::Shutdown();
        Platform::Shutdown();
    };

}