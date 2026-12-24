/*
    PSP renderer: 2D sprites and rectangles through the GU.

    Coordinates are screen pixels (480x272), origin top-left, rotation in radians.
    Textures are cached in main RAM as RGBA8888, at most 512x512.
*/

#include "Core/Renderer.h"

#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <malloc.h>
#include <unordered_map>

namespace Engine::Renderer {
namespace {

    constexpr int ScreenWidth = 480;
    constexpr int ScreenHeight = 272;
    constexpr int BufferWidth = 512;
    constexpr int MinTextureSize = 8;
    constexpr int MaxTextureSize = 512;
    constexpr int VertexFormat = GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D;

    struct Texture {
        std::uint32_t* Pixels = nullptr;
        const std::uint8_t* Source = nullptr;
        std::uint32_t SourceWidth = 0;
        std::uint32_t SourceHeight = 0;
        int Width = 0;          // Area holding the image
        int Height = 0;
        int StorageWidth = 0;   // Power-of-two size in memory
        int StorageHeight = 0;
    };

    struct ColorVertex {
        std::uint32_t Color;
        float X, Y, Z;
    };

    struct TextureVertex {
        float U, V;
        std::uint32_t Color;
        float X, Y, Z;
    };

    struct Point {
        float X, Y;
    };

    alignas(16) unsigned int DisplayList[65536];
    std::unordered_map<const Image*, Texture> Textures;
    bool Initialized = false;

    // The GU expects ABGR
    std::uint32_t Pack(const Color& color) {
        return (static_cast<std::uint32_t>(color.A) << 24) |
               (static_cast<std::uint32_t>(color.B) << 16) |
               (static_cast<std::uint32_t>(color.G) << 8) |
               static_cast<std::uint32_t>(color.R);
    }

    int NextPowerOfTwo(int value) {
        int result = MinTextureSize;
        while (result < value) result *= 2;
        return result;
    }

    // Returns the cached texture, uploading it first if the image is new or changed
    const Texture* GetTexture(const Image& image) {
        Texture& texture = Textures[&image];
        if (texture.Pixels && texture.Source == image.GetPixels() &&
            texture.SourceWidth == image.GetWidth() &&
            texture.SourceHeight == image.GetHeight()) {
            return &texture;
        }

        std::free(texture.Pixels);
        texture = {};

        const int sourceWidth = static_cast<int>(image.GetWidth());
        const int sourceHeight = static_cast<int>(image.GetHeight());
        const int width = std::min(sourceWidth, MaxTextureSize);
        const int height = std::min(sourceHeight, MaxTextureSize);
        const int storageWidth = NextPowerOfTwo(width);
        const int storageHeight = NextPowerOfTwo(height);
        const std::size_t bytes =
            static_cast<std::size_t>(storageWidth) * storageHeight * sizeof(std::uint32_t);

        auto* pixels = static_cast<std::uint32_t*>(memalign(16, bytes));
        if (!pixels) return nullptr;
        std::memset(pixels, 0, bytes);

        // Oversized images are shrunk with nearest-neighbour sampling
        const std::uint8_t* source = image.GetPixels();
        for (int y = 0; y < height; ++y) {
            const int sourceY = y * sourceHeight / height;
            for (int x = 0; x < width; ++x) {
                const int sourceX = x * sourceWidth / width;
                const std::size_t offset =
                    (static_cast<std::size_t>(sourceY) * sourceWidth + sourceX) * 4;
                std::memcpy(&pixels[y * storageWidth + x], source + offset, 4);
            }
        }

        // The GPU reads RAM directly so flush the CPU data cache
        sceKernelDcacheWritebackRange(pixels, bytes);

        texture = {pixels, source, image.GetWidth(), image.GetHeight(),
                   width, height, storageWidth, storageHeight};
        return &texture;
    }

    // Triangle strip order: top-left, top-right, bottom-left, bottom-right
    void GetCorners(const Detail::DrawCommand& command, Point (&corners)[4]) {
        const float halfWidth = command.Width * 0.5f;
        const float halfHeight = command.Height * 0.5f;
        const float centerX = command.X - command.WorldOffset.X + halfWidth;
        const float centerY = command.Y - command.WorldOffset.Y + halfHeight;
        const float cosine = std::cos(command.Rotation);
        const float sine = std::sin(command.Rotation);

        for (int i = 0; i < 4; ++i) {
            const float x = (i & 1) ? halfWidth : -halfWidth;
            const float y = (i & 2) ? halfHeight : -halfHeight;
            corners[i] = {centerX + x * cosine - y * sine,
                          centerY + x * sine + y * cosine};
        }
    }

    void DrawRectangleCommand(const Detail::DrawCommand& command) {
        Point corners[4];
        GetCorners(command, corners);

        auto* vertices = static_cast<ColorVertex*>(sceGuGetMemory(4 * sizeof(ColorVertex)));
        for (int i = 0; i < 4; ++i)
            vertices[i] = {Pack(command.Tint), corners[i].X, corners[i].Y, 0.0f};

        sceGuDisable(GU_TEXTURE_2D);
        sceGuDrawArray(GU_TRIANGLE_STRIP, VertexFormat, 4, nullptr, vertices);
    }

    void DrawImageCommand(const Detail::DrawCommand& command) {
        if (!command.ImageData || !command.ImageData->IsLoaded()) return;

        const Texture* texture = GetTexture(*command.ImageData);
        if (!texture) return;

        Point corners[4];
        GetCorners(command, corners);

        auto* vertices = static_cast<TextureVertex*>(sceGuGetMemory(4 * sizeof(TextureVertex)));
        for (int i = 0; i < 4; ++i) {
            // In 2D mode, texture coordinates are in texels.
            const float u = (i & 1) ? static_cast<float>(texture->Width) : 0.0f;
            const float v = (i & 2) ? static_cast<float>(texture->Height) : 0.0f;
            vertices[i] = {u, v, Pack(command.Tint), corners[i].X, corners[i].Y, 0.0f};
        }

        sceGuEnable(GU_TEXTURE_2D);

        const int filter = command.ImageData->Filter == ImageFilter::Nearest
            ? GU_NEAREST
            : GU_LINEAR;
        sceGuTexFilter(filter, filter);

        sceGuTexImage(0, texture->StorageWidth, texture->StorageHeight,
                      texture->StorageWidth, texture->Pixels);
        sceGuTexFlush();
        sceGuDrawArray(GU_TRIANGLE_STRIP, GU_TEXTURE_32BITF | VertexFormat,
                       4, nullptr, vertices);
    }

} // namespace

bool Init() {
    // These are VRAM offsets so the first one is 0
    void* drawBuffer = guGetStaticVramBuffer(BufferWidth, ScreenHeight, GU_PSM_8888);
    void* displayBuffer = guGetStaticVramBuffer(BufferWidth, ScreenHeight, GU_PSM_8888);

    sceGuInit();
    sceGuStart(GU_DIRECT, DisplayList);

    // Framebuffers and screen area
    sceGuDrawBuffer(GU_PSM_8888, drawBuffer, BufferWidth);
    sceGuDispBuffer(ScreenWidth, ScreenHeight, displayBuffer, BufferWidth);
    sceGuOffset(2048 - (ScreenWidth / 2), 2048 - (ScreenHeight / 2));
    sceGuViewport(2048, 2048, ScreenWidth, ScreenHeight);
    sceGuScissor(0, 0, ScreenWidth, ScreenHeight);
    sceGuEnable(GU_SCISSOR_TEST);

    // Fixed state for 2D drawing
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuTexMode(GU_PSM_8888, 0, 0, GU_FALSE);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);

    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    Initialized = true;
    return true;
}

void BeginFrame() {
    if (!Initialized) return;

    sceGuStart(GU_DIRECT, DisplayList);
    sceGuClearColor(Pack(Detail::GetClearColor()));
    sceGuClear(GU_COLOR_BUFFER_BIT);
}

void Render() {
    if (Initialized) {
        const Detail::DrawCommand* commands = Detail::GetCommands();
        const std::uint32_t count = Detail::GetCommandCount();

        for (std::uint32_t i = 0; i < count; ++i) {
            if (commands[i].Type == Detail::CommandType::Image)
                DrawImageCommand(commands[i]);
            else
                DrawRectangleCommand(commands[i]);
        }
    }
    Detail::ClearCommands();
}

void FinishFrame() {
    if (!Initialized) return;

    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
}

void PresentFrame() {
    if (Initialized) sceGuSwapBuffers();
}

// Call between frames, when the GPU is no longer reading the texture
void ReleaseImage(const Image& image) {
    const auto found = Textures.find(&image);
    if (found == Textures.end()) return;

    std::free(found->second.Pixels);
    Textures.erase(found);
}

void Shutdown() {
    Detail::ClearCommands();

    for (auto& entry : Textures)
        std::free(entry.second.Pixels);
    Textures.clear();

    if (Initialized) {
        sceGuDisplay(GU_FALSE);
        sceGuTerm();
        Initialized = false;
    }
}

}
