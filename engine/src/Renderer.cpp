#include "Core/Renderer.h"

#include <vector>

namespace Engine::Renderer {

    const Color Color::White{255, 255, 255, 255};
    const Color Color::Black{0, 0, 0, 255};
    const Color Color::Red{255, 0, 0, 255};
    const Color Color::Green{0, 255, 0, 255};
    const Color Color::Blue{0, 0, 255, 255};
    const Color Color::Transparent{0, 0, 0, 0};

    namespace {
        std::vector<Detail::DrawCommand> Commands;
        Math::Vector2 WorldOffset{};
        Color ClearColor{20, 20, 26, 255};
    }

    void Clear(Color color) {
        ClearColor = color;
    }

    void DrawImage(const Image& image, float width, float height,
                   float x, float y, float rotation, Color tint) {
        if (!image.IsLoaded() || width <= 0.0f || height <= 0.0f) {
            return;
        }

        Detail::DrawCommand command;
        command.Type = Detail::CommandType::Image;
        command.ImageData = &image;
        command.X = x;
        command.Y = y;
        command.Width = width;
        command.Height = height;
        command.Rotation = rotation;
        command.Tint = tint;
        Commands.push_back(command);
    }

    void DrawRectangle(float x, float y, float width, float height, Color color) {
        if (width <= 0.0f || height <= 0.0f) {
            return;
        }

        Detail::DrawCommand command;
        command.Type = Detail::CommandType::Rectangle;
        command.X = x;
        command.Y = y;
        command.Width = width;
        command.Height = height;
        command.Tint = color;
        Commands.push_back(command);
    }

    void ReleaseImage(const Image& image) {
        (void)image;
        // The platform backend owns and releases its cached GPU representation.
    }

    void SetWorldOffset(const Math::Vector2& offset) {
        WorldOffset = offset;
    }

    Math::Vector2 GetWorldOffset() {
        return WorldOffset;
    }

    namespace Detail {
        const DrawCommand* GetCommands() {
            return Commands.empty() ? nullptr : Commands.data();
        }

        std::uint32_t GetCommandCount() {
            return static_cast<std::uint32_t>(Commands.size());
        }

        void ClearCommands() {
            Commands.clear();
        }

        Color GetClearColor() {
            return ClearColor;
        }
    }

}
