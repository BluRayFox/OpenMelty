/*
    Minimal PSP GU diagnostic.
    Uses the standard PSPSDK framebuffer setup and frame lifecycle.
    No textures or engine draw commands are involved.
*/

#include "Core/Renderer.h"

#include <pspgu.h>
#include <pspdisplay.h>
#include <pspdebug.h>

namespace {
    constexpr int ScreenWidth = 480;
    constexpr int ScreenHeight = 272;
    constexpr int BufferWidth = 512;

    alignas(16) unsigned int DisplayList[262144];

    void* DrawBuffer = nullptr;
    void* DisplayBuffer = nullptr;
    void* DepthBuffer = nullptr;
    bool GuInitialized = false;
}

bool Engine::Renderer::Init() {
    // Match the PSPSDK GU sample's initialization order. Its debug-screen
    // initialization establishes the display before GU takes over output.
    pspDebugScreenInit();

    // Allocate all three buffers from the PSP's EDRAM using PSPSDK helpers.
    DrawBuffer = guGetStaticVramBuffer(BufferWidth, ScreenHeight, GU_PSM_8888);
    DisplayBuffer = guGetStaticVramBuffer(BufferWidth, ScreenHeight, GU_PSM_8888);
    DepthBuffer = guGetStaticVramBuffer(BufferWidth, ScreenHeight, GU_PSM_4444);

    if (!DrawBuffer || !DisplayBuffer || !DepthBuffer) {
        return false;
    }

    sceGuInit();
    sceGuStart(GU_DIRECT, DisplayList);

    sceGuDrawBuffer(GU_PSM_8888, DrawBuffer, BufferWidth);
    sceGuDispBuffer(ScreenWidth, ScreenHeight, DisplayBuffer, BufferWidth);
    sceGuDepthBuffer(DepthBuffer, BufferWidth);
    sceGuOffset(2048 - (ScreenWidth / 2), 2048 - (ScreenHeight / 2));
    sceGuViewport(2048, 2048, ScreenWidth, ScreenHeight);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, ScreenWidth, ScreenHeight);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);

    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    GuInitialized = true;
    return true;
}

void Engine::Renderer::BeginFrame() {
    if (!GuInitialized) return;

    sceGuStart(GU_DIRECT, DisplayList);
    sceGuClearColor(0xFF00FF00);
    sceGuClear(GU_COLOR_BUFFER_BIT);
}

void Engine::Renderer::Render() {
    Detail::ClearCommands();
}

void Engine::Renderer::ReleaseImage(const Image&) {
}

void Engine::Renderer::FinishFrame() {
    if (!GuInitialized) return;

    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
}

void Engine::Renderer::PresentFrame() {
    if (GuInitialized) {
        sceGuSwapBuffers();
    }
}

void Engine::Renderer::Shutdown() {
    Detail::ClearCommands();
    if (GuInitialized) {
        sceGuDisplay(GU_FALSE);
        sceGuTerm();
        GuInitialized = false;
    }
}
