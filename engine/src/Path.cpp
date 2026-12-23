#include "Util/Path.h"

#include <cctype>
#include <vector>

namespace Engine::Util::Path {

    std::string Normalize(const std::string& path) {
        if (path.empty()) {
            return {};
        }

        std::string input = path;
        for (char& character : input) {
            if (character == '\\') {
                character = '/';
            }
        }

        const bool absolute = !input.empty() && input[0] == '/';
        const bool trailingSeparator = input.size() > 1 && input.back() == '/';
        std::vector<std::string> components;

        std::size_t start = 0;
        while (start < input.size()) {
            while (start < input.size() && input[start] == '/') {
                ++start;
            }

            const std::size_t end = input.find('/', start);
            const std::size_t length = (end == std::string::npos ? input.size() : end) - start;
            if (length != 0) {
                const std::string component = input.substr(start, length);
                if (component != ".") {
                    components.push_back(component);
                }
            }

            if (end == std::string::npos) {
                break;
            }
            start = end + 1;
        }

        std::string result = absolute ? "/" : "";
        for (const std::string& component : components) {
            if (!result.empty() && result.back() != '/') {
                result += '/';
            }
            result += component;
        }

        if (trailingSeparator && !result.empty() && result.back() != '/') {
            result += '/';
        }

        return result.empty() && absolute ? "/" : result;
    }

    std::string Join(const std::string& base, const std::string& relative) {
        if (base.empty() || IsAbsolute(relative)) {
            return Normalize(relative);
        }
        if (relative.empty()) {
            return Normalize(base);
        }

        return Normalize(base + "/" + relative);
    }

    std::string GetExtension(const std::string& path) {
        const std::string normalized = Normalize(path);
        const std::size_t separator = normalized.find_last_of('/');
        const std::size_t dot = normalized.find_last_of('.');
        if (dot == std::string::npos ||
            (separator != std::string::npos && dot < separator) ||
            dot == (separator == std::string::npos ? 0 : separator + 1)) {
            return {};
        }

        return normalized.substr(dot);
    }

    bool IsAbsolute(const std::string& path) {
        if (path.empty()) {
            return false;
        }

        if (path[0] == '/' || path[0] == '\\') {
            return true;
        }

        return path.size() >= 3 &&
               std::isalpha(static_cast<unsigned char>(path[0])) &&
               path[1] == ':' &&
               (path[2] == '/' || path[2] == '\\');
    }

}
