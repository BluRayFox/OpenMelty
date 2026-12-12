
#include "Core/Renderer.h"

// TODO: RendererImpl
// GLFW ? SDL ?

namespace Engine::Renderer {

    void Init(){};
    
    void BeginFrame(){};
    void Render(){};
    void FinishFrame(){};
    
    void WaitForSync(){}; // VSync
    
    void Shutdown(){};

}