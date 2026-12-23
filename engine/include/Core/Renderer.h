/*
    Renderer - Rendering.
*/

#pragma once

namespace Engine::Renderer {
    // Returns false if the platform renderer could not be initialized.
    bool Init();

    void BeginFrame();
    void Render();
    void FinishFrame();
    void PresentFrame();

    void Shutdown();
}
