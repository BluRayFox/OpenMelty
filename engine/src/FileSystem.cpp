#include "Core/FileSystem.h"
#include "Util/Path.h"

#include <cstdio>
#include <limits>

namespace Engine::FileSystem {

    bool ReadFile(const std::string& path, std::vector<std::uint8_t>& output) {
        const std::string normalized = Util::Path::Normalize(path);
        if (normalized.empty()) {
            return false;
        }

        std::FILE* file = std::fopen(normalized.c_str(), "rb");
        if (!file) {
            return false;
        }

        if (std::fseek(file, 0, SEEK_END) != 0) {
            std::fclose(file);
            return false;
        }

        const long fileSize = std::ftell(file);
        if (fileSize < 0 ||
            static_cast<unsigned long long>(fileSize) >
                static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max())) {
            std::fclose(file);
            return false;
        }

        if (std::fseek(file, 0, SEEK_SET) != 0) {
            std::fclose(file);
            return false;
        }

        std::vector<std::uint8_t> buffer(static_cast<std::size_t>(fileSize));
        const std::size_t read = buffer.empty()
            ? 0
            : std::fread(buffer.data(), 1, buffer.size(), file);

        const bool success = read == buffer.size() && std::ferror(file) == 0;
        std::fclose(file);

        if (!success) {
            return false;
        }

        output.swap(buffer);
        return true;
    }

    bool WriteFile(const std::string& path, const std::vector<std::uint8_t>& data) {
        const std::string normalized = Util::Path::Normalize(path);
        if (normalized.empty()) {
            return false;
        }

        std::FILE* file = std::fopen(normalized.c_str(), "wb");
        if (!file) {
            return false;
        }

        const std::size_t written = data.empty()
            ? 0
            : std::fwrite(data.data(), 1, data.size(), file);
        const bool success = written == data.size() && std::fflush(file) == 0;
        const bool closeSuccess = std::fclose(file) == 0;
        return success && closeSuccess;
    }

    bool Exists(const std::string& path) {
        const std::string normalized = Util::Path::Normalize(path);
        if (normalized.empty()) {
            return false;
        }

        std::FILE* file = std::fopen(normalized.c_str(), "rb");
        if (!file) {
            return false;
        }

        std::fclose(file);
        return true;
    }

}
