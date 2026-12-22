
/*

Renderer - Rendering.

*/

#pragma once

namespace Engine::Renderer {

    void Init();
    
    void BeginFrame();
    void Render();
    void FinishFrame();
    
    // void WaitForSync(); // VSync
    
    void Shutdown();

}