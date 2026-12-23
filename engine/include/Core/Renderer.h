#pragma once

#include "Core/Math.h"
#include "Classes/Image.h"

#include <cstdint>

namespace Engine::Renderer {

    struct Color {
        std::uint8_t R = 255;
        std::uint8_t G = 255;
        std::uint8_t B = 255;
        std::uint8_t A = 255;

        constexpr Color() = default;
        constexpr Color(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a = 255)
            : R(r), G(g), B(b), A(a) {}

        static const Color White;
        static const Color Black;
        static const Color Red;
        static const Color Green;
        static const Color Blue;
        static const Color Transparent;
    };

    bool Init();

    // Drawing commands are queued and executed by Render().
    void Clear(Color color = Color(20, 20, 26, 255));
    void DrawImage(const Image& image, float width, float height,
                   float x, float y, float rotation = 0.0f,
                   Color tint = Color::White);
    void DrawRectangle(float x, float y, float width, float height,
                       Color color = Color::White);

    // Release the renderer's cached GPU copy before unloading or destroying an image.
    void ReleaseImage(const Image& image);

    // World coordinates are translated by the negative world offset.
    void SetWorldOffset(const Math::Vector2& offset);
    Math::Vector2 GetWorldOffset();

    void BeginFrame();
    void Render();
    void FinishFrame();
    void PresentFrame();
    void Shutdown();

    namespace Detail {
        enum class CommandType : std::uint8_t { Image, Rectangle };

        struct DrawCommand {
            CommandType Type = CommandType::Rectangle;
            const Engine::Image* ImageData = nullptr;
            float X = 0.0f;
            float Y = 0.0f;
            float Width = 0.0f;
            float Height = 0.0f;
            float Rotation = 0.0f;
            Color Tint = Color::White;
            Math::Vector2 WorldOffset{};
        };

        const DrawCommand* GetCommands();
        std::uint32_t GetCommandCount();
        void ClearCommands();
        Color GetClearColor();
    }

}
