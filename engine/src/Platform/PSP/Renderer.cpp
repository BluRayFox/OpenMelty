/*
    Temporary PSP display diagnostic using the PSPSDK debug screen.
    This intentionally bypasses the GU renderer and all engine draw commands.
*/

#include "Core/Renderer.h"

#include <pspdebug.h>

bool Engine::Renderer::Init() {
    pspDebugScreenInit();
    pspDebugScreenSetBackColor(0x0000AA00);
    pspDebugScreenSetTextColor(0x00FFFFFF);
    pspDebugScreenClear();
    pspDebugScreenPrintf("OpenMelty PSP display diagnostic\n");
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("If you can read this, the PSP display\n");
    pspDebugScreenPrintf("and framebuffer are working.\n");
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("The problem is in GU initialization or\n");
    pspDebugScreenPrintf("the engine's GU rendering path.\n");
    return true;
}

void Engine::Renderer::BeginFrame() {
}

void Engine::Renderer::Render() {
    Detail::ClearCommands();
}

void Engine::Renderer::ReleaseImage(const Image&) {
}

void Engine::Renderer::FinishFrame() {
}

void Engine::Renderer::PresentFrame() {
}

void Engine::Renderer::Shutdown() {
    Detail::ClearCommands();
}
