/*
    Minimal PSP GU diagnostic.
    This intentionally tests GU initialization and framebuffer presentation
    without involving textures or the engine draw-command queue.
*/

#include "Core/Renderer.h"

#include <pspgu.h>
#include <pspdisplay.h>

namespace {
    constexpr int ScreenWidth = 480;
    constexpr int ScreenHeight = 272;
    constexpr int BufferWidth = 512;

    alignas(16) unsigned int DisplayList[4096];

    bool GuInitialized = false;
}

bool Engine::Renderer::Init() {
    sceDisplaySetMode(PSP_DISPLAY_MODE_LCD, ScreenWidth, ScreenHeight);

    sceGuInit();
    sceGuStart(GU_DIRECT, DisplayList);

    sceGuDrawBuffer(GU_PSM_8888, (void*)0x00000, BufferWidth);
    sceGuDispBuffer(ScreenWidth, ScreenHeight, (void*)0x88000, BufferWidth);
    sceGuOffset(2048 - (ScreenWidth / 2), 2048 - (ScreenHeight / 2));
    sceGuViewport(2048, 2048, ScreenWidth, ScreenHeight);
    sceGuScissor(0, 0, ScreenWidth, ScreenHeight);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_DEPTH_TEST);

    // Draw one unmistakable frame using only the GU clear operation.
    sceGuClearColor(0xFF00FF00);
    sceGuClear(GU_COLOR_BUFFER_BIT);

    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();

    // Present the buffer that was just cleared.
    sceGuSwapBuffers();
    sceGuDisplay(GU_TRUE);

    GuInitialized = true;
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
    if (GuInitialized) {
        sceGuDisplay(GU_FALSE);
        sceGuTerm();
        GuInitialized = false;
    }
}
