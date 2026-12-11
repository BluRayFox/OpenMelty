
#include "Core/Logger.h"
#include <chrono>
#include <thread>

using ms = std::chrono::milliseconds;
using sec = std::chrono::seconds;

namespace Log = Engine::Logger;


namespace Engine {
    bool Running = false;
    const unsigned short Version = 1;

    struct {
        bool VSync = false;
        int FramerateLimit = 60;
    } Config;

    void Init(){
        Log::Info("Engine Started.");

        Running = true;

    };

    void Update(){
        if (!Running){
            return;
        }
           
        // Do stuff

        // Sleep
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    };

    void Shutdown(){
        Running = false;
    };

}