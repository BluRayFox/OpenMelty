#pragma once

namespace Engine {
    namespace Platform {
        // Initialize platform-specific systems.
        void Init();

        // Poll platform input and update the input state for this frame.
        void UpdateInput();

        // Returns true when the platform requests the application to quit.
        bool ShouldQuit();

        // Wait until the next frame.
        void WaitForFrame();

        // Shut down platform-specific systems.
        void Shutdown();
    }
}
