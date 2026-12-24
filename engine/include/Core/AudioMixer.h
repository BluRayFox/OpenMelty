#pragma once

#include <cstddef>
#include <cstdint>

namespace Engine::Audio::Detail {
    constexpr unsigned int OutputSampleRate = 44100;

    // Internal platform-backend interface. Output is interleaved stereo PCM16.
    void Mix(std::int16_t* output, std::size_t frameCount);
}
