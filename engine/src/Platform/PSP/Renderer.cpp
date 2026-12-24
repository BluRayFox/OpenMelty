/*
    PSP renderer implementation using the Graphics Utility (GU).
*/

#include "Core/Renderer.h"

#include <pspgu.h>
#include <pspdisplay.h>
#include <pspkernel.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <malloc.h>
#include <memory>
#include <unordered_map>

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

    struct CachedTexture {
        const std::uint8_t* SourcePixels = nullptr;
        std::uint32_t SourceWidth = 0;
        std::uint32_t SourceHeight = 0;
        int TextureWidth = 0;
        int TextureHeight = 0;
        // sceGuTexImage requires the texture buffer to be 16-byte aligned.
        // std::vector<uint8_t> does not guarantee that alignment.
        std::unique_ptr<std::uint8_t, decltype(&std::free)> Pixels{nullptr, &std::free};
    };

    std::unordered_map<const Engine::Image*, CachedTexture> Textures;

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

    CachedTexture& GetTexture(const Engine::Image& image) {
        auto& cached = Textures[&image];
        if (cached.SourcePixels == image.GetPixels() &&
            cached.SourceWidth == image.GetWidth() &&
            cached.SourceHeight == image.GetHeight() &&
            cached.Pixels) {
            return cached;
        }

        cached = {};
        cached.SourcePixels = image.GetPixels();
        cached.SourceWidth = image.GetWidth();
        cached.SourceHeight = image.GetHeight();
        cached.TextureWidth = NextPowerOfTwo(static_cast<int>(image.GetWidth()));
        cached.TextureHeight = NextPowerOfTwo(static_cast<int>(image.GetHeight()));
        const std::size_t textureBytes =
            static_cast<std::size_t>(cached.TextureWidth) * cached.TextureHeight * 4;
        auto* texturePixels = static_cast<std::uint8_t*>(memalign(16, textureBytes));
        if (!texturePixels) return cached;
        std::memset(texturePixels, 0, textureBytes);
        cached.Pixels.reset(texturePixels);

        const std::uint8_t* source = image.GetPixels();
        const int width = static_cast<int>(image.GetWidth());
        const int height = static_cast<int>(image.GetHeight());
        for (int row = 0; row < height; ++row) {
            std::uint8_t* destination = cached.Pixels.get() +
                static_cast<std::size_t>(row) * cached.TextureWidth * 4;
            const std::uint8_t* sourceRow = source +
                static_cast<std::size_t>(row) * width * 4;
            for (int column = 0; column < width * 4; ++column)
                destination[column] = sourceRow[column];
        }

        sceKernelDcacheWritebackInvalidateAll();
        return cached;
    }

    void RotatePoint(float& x, float& y, float centerX, float centerY, float radians) {
        const float dx = x - centerX;
        const float dy = y - centerY;
        const float cosine = std::cos(radians);
        const float sine = std::sin(radians);
        x = centerX + dx * cosine - dy * sine;
        y = centerY + dx * sine + dy * cosine;
    }

    void DrawRectangleCommand(const Engine::Renderer::Detail::DrawCommand& command) {
        const float left = command.X - command.WorldOffset.X;
        const float top = command.Y - command.WorldOffset.Y;
        const float right = left + command.Width;
        const float bottom = top + command.Height;
        const float centerX = (left + right) * 0.5f;
        const float centerY = (top + bottom) * 0.5f;
        float x[4] = {left, right, left, right};
        float y[4] = {top, top, bottom, bottom};

        for (int i = 0; i < 4; ++i)
            RotatePoint(x[i], y[i], centerX, centerY, command.Rotation);

        // Rectangle vertices contain positions only. The previous code passed
        // the textured Vertex layout while omitting GU_TEXTURE_32BITF, causing
        // the GU to read the UV floats as the color attribute.
        struct PositionVertex {
            float X;
            float Y;
            float Z;
        };

        auto* vertices = static_cast<PositionVertex*>(
            sceGuGetMemory(sizeof(PositionVertex) * 4));
        if (!vertices) return;

        vertices[0] = {x[0], y[0], 0};
        vertices[1] = {x[1], y[1], 0};
        vertices[2] = {x[2], y[2], 0};
        vertices[3] = {x[3], y[3], 0};

        sceGuDisable(GU_TEXTURE_2D);
        sceGuColor(PackColor(command.Tint));
        sceGuDrawArray(GU_TRIANGLE_STRIP,
            GU_VERTEX_32BITF | GU_TRANSFORM_2D,
            4, nullptr, vertices);
    }

    void DrawImageCommand(const Engine::Renderer::Detail::DrawCommand& command) {
        const Engine::Image& image = *command.ImageData;
        if (!image.IsLoaded()) return;
        CachedTexture& texture = GetTexture(image);

        sceGuTexMode(GU_PSM_8888, 0, 0, 0);
        if (!texture.Pixels) return;

        sceGuTexImage(0, texture.TextureWidth, texture.TextureHeight,
                      texture.TextureWidth, texture.Pixels.get());
        sceGuTexFilter(GU_LINEAR, GU_LINEAR);
        sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
        sceGuEnable(GU_TEXTURE_2D);

        const float left = command.X - command.WorldOffset.X;
        const float top = command.Y - command.WorldOffset.Y;
        const float right = left + command.Width;
        const float bottom = top + command.Height;
        const float centerX = (left + right) * 0.5f;
        const float centerY = (top + bottom) * 0.5f;
        float x[4] = {left, right, left, right};
        float y[4] = {top, top, bottom, bottom};
        for (int i = 0; i < 4; ++i)
            RotatePoint(x[i], y[i], centerX, centerY, command.Rotation);

        const unsigned int color = PackColor(command.Tint);
        auto* vertices = static_cast<Vertex*>(sceGuGetMemory(sizeof(Vertex) * 4));
        if (!vertices) return;

        vertices[0] = {0, 0, color, x[0], y[0], 0};
        vertices[1] = {static_cast<float>(image.GetWidth()), 0, color, x[1], y[1], 0};
        vertices[2] = {0, static_cast<float>(image.GetHeight()), color, x[2], y[2], 0};
        vertices[3] = {static_cast<float>(image.GetWidth()),
                       static_cast<float>(image.GetHeight()), color, x[3], y[3], 0};

        sceGuDrawArray(GU_TRIANGLE_STRIP,
            GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
            4, nullptr, vertices);
    }
}

bool Engine::Renderer::Init() {
    // Explicitly configure the LCD mode before initializing the GU.
    sceDisplaySetMode(PSP_DISPLAY_MODE_LCD, ScreenWidth, ScreenHeight);
    sceGuInit();
    sceGuStart(GU_DIRECT, DisplayList);
    // Two 8888 framebuffers: draw at EDRAM offset 0, display at 512*272*4.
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
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
    return true;
}

void Engine::Renderer::BeginFrame() {
    sceGuStart(GU_DIRECT, DisplayList);
    // Temporary diagnostic: a bright green clear makes framebuffer output
    // unmistakable, independently of game assets and queued draw commands.
    sceGuClearColor(0xFF00FF00);
    sceGuClear(GU_COLOR_BUFFER_BIT);
}

void Engine::Renderer::Render() {
    const Detail::DrawCommand* commands = Detail::GetCommands();
    const std::uint32_t count = Detail::GetCommandCount();

    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);

    for (std::uint32_t i = 0; i < count; ++i) {
        if (commands[i].Type == Detail::CommandType::Image)
            DrawImageCommand(commands[i]);
        else
            DrawRectangleCommand(commands[i]);
    }

    sceGuDisable(GU_TEXTURE_2D);
    Detail::ClearCommands();
}

void Engine::Renderer::ReleaseImage(const Image& image) {
    Textures.erase(&image);
}

void Engine::Renderer::FinishFrame() {
    sceGuFinish();
    sceGuSync(0, 0);
}

void Engine::Renderer::PresentFrame() {
    sceGuSwapBuffers();
}

void Engine::Renderer::Shutdown() {
    Textures.clear();
    Detail::ClearCommands();
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
}
