/*
    Temporary PSP display diagnostic using the PSPSDK debug screen.
    Initialize before main() and before any engine subsystem starts.
*/

#include "Core/Renderer.h"

#include <pspdebug.h>
#include <pspdisplay.h>

namespace {
    __attribute__((constructor))
    void InitializeDebugDisplay() {
        pspDebugScreenInit();
        pspDebugScreenSetBackColor(0x0000AA00);
        pspDebugScreenSetTextColor(0x00FFFFFF);
        pspDebugScreenClear();
        pspDebugScreenPrintf("OpenMelty PSP display diagnostic\n");
        pspDebugScreenPrintf("\n");
        pspDebugScreenPrintf("Initialized before main().\n");
        pspDebugScreenPrintf("No GU renderer or audio subsystem yet.\n");
    }
}

bool Engine::Renderer::Init() {
    // Reassert the LCD mode and framebuffer after engine startup.
    sceDisplaySetMode(PSP_DISPLAY_MODE_LCD, 480, 272);
    pspDebugScreenInit();
    pspDebugScreenSetBackColor(0x0000AA00);
    pspDebugScreenSetTextColor(0x00FFFFFF);
    pspDebugScreenClear();
    pspDebugScreenPrintf("OpenMelty PSP display diagnostic\n");
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("Pre-main and engine initialization ran.\n");
    pspDebugScreenPrintf("If this remains visible, display works.\n");
    sceDisplayWaitVblankStart();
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
