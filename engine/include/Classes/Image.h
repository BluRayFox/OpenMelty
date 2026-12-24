#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Engine {

    enum class ImageFilter {
        Nearest,
        Linear
    };

    // CPU-side decoded image data. GPU resources will be owned by the renderer.
    class Image {
    public:
        Image() = default;
        explicit Image(const std::string& path);
        ~Image() = default;

        Image(const Image&) = delete;
        Image& operator=(const Image&) = delete;

        Image(Image&& other) noexcept;
        Image& operator=(Image&& other) noexcept;

        bool Load(const std::string& path);
        void Unload() noexcept;

        bool IsLoaded() const noexcept { return !Pixels.empty(); }

        std::uint32_t GetWidth() const noexcept { return Width; }
        std::uint32_t GetHeight() const noexcept { return Height; }
        std::uint32_t GetStride() const noexcept { return Width * 4; }

        const std::uint8_t* GetPixels() const noexcept {
            return Pixels.empty() ? nullptr : Pixels.data();
        }

        const std::vector<std::uint8_t>& GetPixelData() const noexcept {
            return Pixels;
        }

        ImageFilter Filter = ImageFilter::Linear;

    private:
        std::uint32_t Width = 0;
        std::uint32_t Height = 0;
        std::vector<std::uint8_t> Pixels;
    };

}
