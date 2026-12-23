#pragma once   
// #include "chrono"

namespace Engine {
    namespace Platform {
        
        // Init Platform stuff
        void Init();
        void Shutdown();

        void WaitForFrame();
    }
}