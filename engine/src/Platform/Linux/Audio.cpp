/*
    Linux audio output using SDL2's audio callback.
*/

#include "Core/AudioMixer.h"
#include "Core/Platform.h"
#include "Core/Logger.h"

#include <SDL2/SDL.h>

#include <atomic>

namespace {
    SDL_AudioDeviceID AudioDevice = 0;
    std::atomic_flag AudioMutex = ATOMIC_FLAG_INIT;

    void AudioCallback(void*, Uint8* stream, int length) {
        auto* output = reinterpret_cast<std::int16_t*>(stream);
        const std::size_t frames = static_cast<std::size_t>(length) /
            (sizeof(std::int16_t) * 2);
        Engine::Audio::Detail::Mix(output, frames);
    }
}

bool Engine::Platform::InitAudio() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        Logger::Warning("Audio subsystem unavailable: %s", SDL_GetError());
        return false;
    }

    SDL_AudioSpec desired{};
    desired.freq = static_cast<int>(Engine::Audio::Detail::OutputSampleRate);
    desired.format = AUDIO_S16SYS;
    desired.channels = 2;
    desired.samples = 1024;
    desired.callback = AudioCallback;

    SDL_AudioSpec obtained{};
    AudioDevice = SDL_OpenAudioDevice(nullptr, 0, &desired, &obtained, 0);
    if (!AudioDevice) {
        Logger::Warning("Audio output unavailable: %s", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }

    SDL_PauseAudioDevice(AudioDevice, 0);
    return true;
}

void Engine::Platform::ShutdownAudio() {
    if (AudioDevice) {
        SDL_CloseAudioDevice(AudioDevice);
        AudioDevice = 0;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
}

void Engine::Platform::LockAudio() {
    while (AudioMutex.test_and_set(std::memory_order_acquire)) {}
}

void Engine::Platform::UnlockAudio() {
    AudioMutex.clear(std::memory_order_release);
}
