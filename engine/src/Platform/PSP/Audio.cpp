/*
    PSP audio output using a dedicated kernel thread.
*/

#include "Core/AudioMixer.h"
#include "Core/Platform.h"

#include <pspaudio.h>
#include <pspkernel.h>

#include <cstdint>

namespace {
    constexpr int AudioFrames = 1024;
    constexpr int AudioPriority = 0x12;
    constexpr int AudioStackSize = 0x4000;

    volatile bool AudioRunning = false;
    SceUID AudioThread = -1;
    int AudioChannel = -1;
    alignas(64) std::int16_t AudioBuffer[AudioFrames * 2];

    int AudioThreadMain(SceSize, void*) {
        while (AudioRunning) {
            Engine::Audio::Detail::Mix(AudioBuffer, AudioFrames);
            sceAudioOutputBlocking(AudioChannel, PSP_AUDIO_VOLUME_MAX, AudioBuffer);
        }
        return 0;
    }
}

bool Engine::Platform::InitAudio() {
    AudioChannel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, AudioFrames,
                                     PSP_AUDIO_FORMAT_STEREO);
    if (AudioChannel < 0) return false;

    AudioRunning = true;
    AudioThread = sceKernelCreateThread(
        "OpenMelty Audio", AudioThreadMain, AudioPriority,
        AudioStackSize, PSP_THREAD_ATTR_USER, nullptr
    );
    if (AudioThread < 0) {
        AudioRunning = false;
        sceAudioChRelease(AudioChannel);
        AudioChannel = -1;
        return false;
    }

    if (sceKernelStartThread(AudioThread, 0, nullptr) < 0) {
        AudioRunning = false;
        sceKernelDeleteThread(AudioThread);
        AudioThread = -1;
        sceAudioChRelease(AudioChannel);
        AudioChannel = -1;
        return false;
    }
    return true;
}

void Engine::Platform::ShutdownAudio() {
    AudioRunning = false;
    if (AudioThread >= 0) {
        sceKernelWaitThreadEnd(AudioThread, nullptr);
        sceKernelDeleteThread(AudioThread);
        AudioThread = -1;
    }
    if (AudioChannel >= 0) {
        sceAudioChRelease(AudioChannel);
        AudioChannel = -1;
    }
}
