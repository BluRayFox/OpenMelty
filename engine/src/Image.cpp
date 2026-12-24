#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_ONLY_TGA
#define STBI_NO_STDIO
#define STB_IMAGE_IMPLEMENTATION
#include "ThirdParty/stb_image.h"

#include "Classes/Image.h"
#include "Core/FileSystem.h"

#include <climits>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>

namespace Engine {

    Image::Image(Image&& other) noexcept
        : Filter(other.Filter),
          Width(other.Width), Height(other.Height),
          Pixels(std::move(other.Pixels)) {
        other.Width = 0;
        other.Height = 0;
    }

    Image& Image::operator=(Image&& other) noexcept {
        if (this != &other) {
            Width = other.Width;
            Height = other.Height;
            Pixels = std::move(other.Pixels);
            Filter = other.Filter;
            other.Width = 0;
            other.Height = 0;
        }
        return *this;
    }

    Image::Image(const std::string& path) {
        Load(path);
    }

    bool Image::Load(const std::string& path) {
        std::vector<std::uint8_t> fileData;
        if (!FileSystem::ReadFile(path, fileData) ||
            fileData.empty() ||
            fileData.size() > static_cast<std::size_t>(INT_MAX)) {
            return false;
        }

        int width = 0;
        int height = 0;
        int sourceChannels = 0;
        stbi_uc* decoded = stbi_load_from_memory(
            fileData.data(),
            static_cast<int>(fileData.size()),
            &width,
            &height,
            &sourceChannels,
            STBI_rgb_alpha
        );

        if (!decoded || width <= 0 || height <= 0) {
            if (decoded) {
                stbi_image_free(decoded);
            }
            return false;
        }

        const std::uint64_t pixelCount =
            static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height);
        if (pixelCount > std::numeric_limits<std::size_t>::max() / 4) {
            stbi_image_free(decoded);
            return false;
        }

        std::vector<std::uint8_t> pixels(
            static_cast<std::size_t>(pixelCount) * 4
        );

        const std::size_t dataSize = pixels.size();
        for (std::size_t index = 0; index < dataSize; ++index) {
            pixels[index] = decoded[index];
        }
        stbi_image_free(decoded);

        Width = static_cast<std::uint32_t>(width);
        Height = static_cast<std::uint32_t>(height);
        Pixels.swap(pixels);
        return true;
    }

    void Image::Unload() noexcept {
        Width = 0;
        Height = 0;
        std::vector<std::uint8_t>().swap(Pixels);
    }

}
