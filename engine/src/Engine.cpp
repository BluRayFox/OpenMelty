
#include "Core/Logger.h"
#include "Core/Renderer.h"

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
        int FramerateLimit = 60;
    } Config;

    void Init(){
        Render::Init();
        Log::Info("Engine Started.");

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

        // Sleep
        // std::this_thread::sleep_for(std::chrono::milliseconds(10)); // Vsync?
    };

    void Shutdown(){
        Running = false;
    };

}