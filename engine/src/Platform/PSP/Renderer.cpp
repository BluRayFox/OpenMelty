/*
    PSP renderer implementation using the Graphics Utility (GU).
*/

#include "Core/Renderer.h"

#include <pspgu.h>
#include <pspdisplay.h>

#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace {
    constexpr int ScreenWidth = 480;
    constexpr int ScreenHeight = 272;
    constexpr int BufferWidth = 512;

    static unsigned int DisplayList[262144] __attribute__((aligned(16)));

    struct Vertex {
        float U;
        float V;
        unsigned int Color;
        float X;
        float Y;
        float Z;
    };

    std::vector<std::vector<std::uint8_t>> FrameTextures;

    unsigned int PackColor(const Engine::Renderer::Color& color) {
        return (static_cast<unsigned int>(color.A) << 24) |
               (static_cast<unsigned int>(color.B) << 16) |
               (static_cast<unsigned int>(color.G) << 8) |
               static_cast<unsigned int>(color.R);
    }

    int NextPowerOfTwo(int value) {
        int result = 1;
        while (result < value) result <<= 1;
        return result;
    }

    void RotatePoint(float& x, float& y, float centerX, float centerY, float radians) {
        const float dx = x - centerX;
        const float dy = y - centerY;
        const float cosine = std::cos(radians);
        const float sine = std::sin(radians);
        x = centerX + dx * cosine - dy * sine;
        y = centerY + dx * sine + dy * cosine;
    }

    void DrawRectangle(const Engine::Renderer::Detail::DrawCommand& command,
                       const Engine::Math::Vector2& offset) {
        const float left = command.X - offset.X;
        const float top = command.Y - offset.Y;
        const float right = left + command.Width;
        const float bottom = top + command.Height;
        const float centerX = (left + right) * 0.5f;
        const float centerY = (top + bottom) * 0.5f;
        float x[4] = {left, right, left, right};
        float y[4] = {top, top, bottom, bottom};

        for (int i = 0; i < 4; ++i)
            RotatePoint(x[i], y[i], centerX, centerY, command.Rotation);

        const unsigned int color = PackColor(command.Tint);
        const Vertex vertices[4] __attribute__((aligned(16))) = {
            {0, 0, color, x[0], y[0], 0},
            {0, 0, color, x[1], y[1], 0},
            {0, 0, color, x[2], y[2], 0},
            {0, 0, color, x[3], y[3], 0}
        };

        sceGuDisable(GU_TEXTURE_2D);
        sceGuDrawArray(GU_TRIANGLE_STRIP,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
            4, nullptr, vertices);
    }

    void DrawImage(const Engine::Renderer::Detail::DrawCommand& command,
                   const Engine::Math::Vector2& offset) {
        const Engine::Image& image = *command.ImageData;
        const int width = static_cast<int>(image.GetWidth());
        const int height = static_cast<int>(image.GetHeight());
        const int textureWidth = NextPowerOfTwo(width);
        const int textureHeight = NextPowerOfTwo(height);

        std::vector<std::uint8_t> pixels(
            static_cast<std::size_t>(textureWidth) * textureHeight * 4, 0);
        const std::uint8_t* source = image.GetPixels();
        for (int row = 0; row < height; ++row) {
            std::uint8_t* destination = pixels.data() +
                static_cast<std::size_t>(row) * textureWidth * 4;
            const std::uint8_t* sourceRow = source +
                static_cast<std::size_t>(row) * width * 4;
            for (int column = 0; column < width * 4; ++column)
                destination[column] = sourceRow[column];
        }

        FrameTextures.push_back(std::move(pixels));
        const void* textureData = FrameTextures.back().data();

        sceGuTexMode(GU_PSM_8888, 0, 0, 0);
        sceGuTexImage(0, textureWidth, textureHeight, textureWidth, textureData);
        sceGuTexFilter(GU_LINEAR, GU_LINEAR);
        sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
        sceGuEnable(GU_TEXTURE_2D);

        const float left = command.X - offset.X;
        const float top = command.Y - offset.Y;
        const float right = left + command.Width;
        const float bottom = top + command.Height;
        const float centerX = (left + right) * 0.5f;
        const float centerY = (top + bottom) * 0.5f;
        float x[4] = {left, right, left, right};
        float y[4] = {top, top, bottom, bottom};
        for (int i = 0; i < 4; ++i)
            RotatePoint(x[i], y[i], centerX, centerY, command.Rotation);

        const unsigned int color = PackColor(command.Tint);
        const Vertex vertices[4] __attribute__((aligned(16))) = {
            {0, 0, color, x[0], y[0], 0},
            {static_cast<float>(width), 0, color, x[1], y[1], 0},
            {0, static_cast<float>(height), color, x[2], y[2], 0},
            {static_cast<float>(width), static_cast<float>(height), color, x[3], y[3], 0}
        };

        sceGuDrawArray(GU_TRIANGLE_STRIP,
            GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
            4, nullptr, vertices);
    }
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
    const Color clear = Detail::GetClearColor();
    sceGuClearColor(PackColor(clear));
    sceGuClear(GU_COLOR_BUFFER_BIT);
}

void Engine::Renderer::Render() {
    const Detail::DrawCommand* commands = Detail::GetCommands();
    const std::uint32_t count = Detail::GetCommandCount();
    const Math::Vector2 offset = Detail::GetWorldOffset();

    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);

    for (std::uint32_t i = 0; i < count; ++i) {
        if (commands[i].Type == Detail::CommandType::Image)
            DrawImage(commands[i], offset);
        else
            DrawRectangle(commands[i], offset);
    }

    sceGuDisable(GU_TEXTURE_2D);
    Detail::ClearCommands();
}

void Engine::Renderer::FinishFrame() {
    sceGuFinish();
    sceGuSync(0, 0);
    FrameTextures.clear();
}

void Engine::Renderer::PresentFrame() {
    sceGuSwapBuffers();
}

void Engine::Renderer::Shutdown() {
    FrameTextures.clear();
    Detail::ClearCommands();
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
}
