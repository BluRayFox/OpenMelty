#pragma once

#include <cstdio>
#include <cstdarg>

namespace Engine::Logger {

    enum class LogLevel {
        Info,
        Warning,
        Error
    };

    inline void LogV(LogLevel level, const char* format, va_list args) {
        FILE* output = level == LogLevel::Error ? stderr : stdout;

        switch (level) {
            case LogLevel::Info:
                std::fprintf(output, "[INFO] ");
                break;
            case LogLevel::Warning:
                std::fprintf(output, "[WARNING] ");
                break;
            case LogLevel::Error:
                std::fprintf(output, "[ERROR] ");
                break;
        }

        std::vfprintf(output, format, args);
        std::fprintf(output, "\n");
    }

    inline void Log(LogLevel level, const char* format, ...) {
        va_list args;
        va_start(args, format);
        LogV(level, format, args);
        va_end(args);
    }

    inline void Info(const char* format, ...) {
        va_list args;
        va_start(args, format);
        LogV(LogLevel::Info, format, args);
        va_end(args);
    }

    inline void Warning(const char* format, ...) {
        va_list args;
        va_start(args, format);
        LogV(LogLevel::Warning, format, args);
        va_end(args);
    }

    inline void Error(const char* format, ...) {
        va_list args;
        va_start(args, format);
        LogV(LogLevel::Error, format, args);
        va_end(args);
    }

    inline void LogInto(FILE* destination, LogLevel level, const char* format, ...) {
    va_list args;
    va_start(args, format);

    switch (level) {
        case LogLevel::Info:
            std::fprintf(destination, "[INFO] ");
            break;

        case LogLevel::Warning:
            std::fprintf(destination, "[WARNING] ");
            break;

        case LogLevel::Error:
            std::fprintf(destination, "[ERROR] ");
            break;
    }

    std::vfprintf(destination, format, args);
    std::fprintf(destination, "\n");

    va_end(args);
}

}

