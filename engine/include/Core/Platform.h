#pragma once

namespace Engine {
    namespace Platform {
        // Initialize platform-specific systems.
        void Init();

        // Initialize and shut down the platform audio output.
        bool InitAudio();
        void ShutdownAudio();

        // Serialize access to shared audio mixer state across the audio thread.
        void LockAudio();
        void UnlockAudio();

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
