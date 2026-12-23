#pragma once

namespace Engine {
    namespace Platform {
        // Initialize platform-specific systems.
        void Init();

        // Returns true when the platform requests the application to quit.
        bool ShouldQuit();

        // Wait until the next frame.
        void WaitForFrame();

        // Shut down platform-specific systems.
        void Shutdown();
    }
}
