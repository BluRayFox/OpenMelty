/*
    PSP renderer implementation.
    Uses the PSP Graphics Utility (GU).
*/

#include "Core/Renderer.h"

#include <pspgu.h>
#include <pspdisplay.h>

namespace {
    constexpr int ScreenWidth = 480;
    constexpr int ScreenHeight = 272;
    constexpr int BufferWidth = 512;

    static unsigned int DisplayList[262144] __attribute__((aligned(16)));

    struct Vertex {
        unsigned int Color;
        float X;
        float Y;
        float Z;
    };

    static const Vertex Triangle[] __attribute__((aligned(16))) = {
        { 0xff4040ff, 240.0f,  64.0f, 0.0f },
        { 0xff40ff40, 112.0f, 224.0f, 0.0f },
        { 0xffff4040, 368.0f, 224.0f, 0.0f }
    };
}

bool Engine::Renderer::Init() {
    sceGuInit();

    sceGuStart(GU_DIRECT, DisplayList);

    sceGuDrawBuffer(GU_PSM_8888, (void*)0, BufferWidth);
    sceGuDispBuffer(ScreenWidth, ScreenHeight, (void*)0x88000, BufferWidth);
    sceGuOffset(2048 - (ScreenWidth / 2), 2048 - (ScreenHeight / 2));
    sceGuViewport(2048, 2048, ScreenWidth, ScreenHeight);

    sceGuScissor(0, 0, ScreenWidth, ScreenHeight);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuShadeModel(GU_SMOOTH);

    sceGuFinish();
    sceGuSync(0, 0);

    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    return true;
}

void Engine::Renderer::BeginFrame() {
    sceGuStart(GU_DIRECT, DisplayList);
    sceGuClearColor(0xff181818);
    sceGuClear(GU_COLOR_BUFFER_BIT);
}

void Engine::Renderer::Render() {
    sceGuDrawArray(
        GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        3,
        nullptr,
        Triangle
    );
}

void Engine::Renderer::FinishFrame() {
    sceGuFinish();
    sceGuSync(0, 0);
}

void Engine::Renderer::PresentFrame() {
    sceGuSwapBuffers();
}

void Engine::Renderer::Shutdown() {
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
}
