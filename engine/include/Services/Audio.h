/*
    Audio service.

    Supported files: PCM WAV (8-bit or 16-bit, mono or stereo) and MP3.
    Volume is in the range [0, 1]. Playback speed is clamped to [0.05, 4].
    Sound time values are expressed in seconds.
*/

#pragma once

namespace Engine::Audio {
    using SoundId = unsigned int;

    bool Init();
    void Shutdown();
    bool IsInitialized();

    // Returns 0 when the file cannot be loaded.
    // Load decodes the whole file into memory: use it for short effects.
    SoundId Load(const char* path);
    // LoadStream decodes while playing (MP3 only): use it for music.
    SoundId LoadStream(const char* path);
    void Unload(SoundId sound);

    // Play restarts the sound from the beginning.
    void Play(SoundId sound);
    void Stop(SoundId sound);

    void SetVolume(float volume);
    void SetSoundVolume(SoundId sound, float volume);
    void SetSoundLoop(SoundId sound, bool loop);

    void SetSoundSpeed(SoundId sound, float speed);
    void SetSoundTime(SoundId sound, float time);
    float GetSoundTime(SoundId sound);
}
