#pragma once

#include <string>

namespace Engine::Util::Path {

    // Converts backslashes to forward slashes and removes redundant separators
    // and "." path components. It does not access the filesystem.
    std::string Normalize(const std::string& path);

    // Joins two path fragments and normalizes the result.
    std::string Join(const std::string& base, const std::string& relative);

    // Returns the final filename extension, including the dot.
    std::string GetExtension(const std::string& path);

    // Checks whether a path is absolute (Unix-style or drive-letter form).
    bool IsAbsolute(const std::string& path);

}
