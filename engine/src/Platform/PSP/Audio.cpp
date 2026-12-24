/*
    PSP audio output using a dedicated kernel thread.

    Temporary diagnostic: generate a tone directly, bypassing the mixer.
*/

#include "Core/AudioMixer.h"
#include "Core/Platform.h"

#include <pspaudio.h>
#include <pspkernel.h>

#include <cmath>
#include <cstdint>

namespace {
    constexpr int AudioFrames = 1024;
    constexpr int AudioPriority = 0x12;
    constexpr int AudioStackSize = 0x10000;
    constexpr bool TestTone = false;

    volatile bool AudioRunning = false;
    SceUID AudioThread = -1;
    int AudioChannel = -1;
    alignas(64) std::int16_t AudioBuffer[AudioFrames * 2];

    int AudioThreadMain(SceSize, void*) {
        double phase = 0.0;
        constexpr double TwoPi = 6.28318530717958647692;
        constexpr double Step = TwoPi * 440.0 / Engine::Audio::Detail::OutputSampleRate;

        while (AudioRunning) {
            if constexpr (TestTone) {
                for (int i = 0; i < AudioFrames; ++i) {
                    const auto sample = static_cast<std::int16_t>(std::sin(phase) * 7000.0);
                    AudioBuffer[i * 2] = sample;
                    AudioBuffer[i * 2 + 1] = sample;
                    phase += Step;
                    if (phase >= TwoPi) phase -= TwoPi;
                }
            } else {
                Engine::Audio::Detail::Mix(AudioBuffer, AudioFrames);
            }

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
