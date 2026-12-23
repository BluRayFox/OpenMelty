#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Engine::FileSystem {

    // Reads an entire file into memory. Output is unchanged if reading fails.
    bool ReadFile(const std::string& path, std::vector<std::uint8_t>& output);

    // Writes the complete buffer, replacing the destination file.
    bool WriteFile(const std::string& path, const std::vector<std::uint8_t>& data);

    // Returns true when a filesystem entry exists at the path.
    bool Exists(const std::string& path);

}
