#include "Services/Audio.h"
#include "Core/AudioMixer.h"
#include "Core/FileSystem.h"
#include "Core/Logger.h"
#include "Core/Platform.h"

#define MINIMP3_NO_STDIO
#define MINIMP3_IMPLEMENTATION
#include "ThirdParty/minimp3_ex.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>
#include <utility>

namespace {
    constexpr std::size_t StreamChunkFrames = 1152;  // One MP3 frame

    // An MP3 kept compressed in memory and decoded one chunk at a time.
    struct Stream {
        std::vector<std::uint8_t> File;     // The decoder points into this
        mp3dec_ex_t Decoder{};
        std::vector<std::int16_t> Chunk;
        std::size_t ChunkStart = 0;         // First frame held in Chunk
        std::size_t ChunkFrames = 0;        // Valid frames in Chunk
        std::size_t NextFrame = 0;          // Where the decoder will read next

        Stream() = default;
        Stream(const Stream&) = delete;
        Stream& operator=(const Stream&) = delete;
        ~Stream() { mp3dec_ex_close(&Decoder); }

        // Returns the interleaved samples of one frame, or nullptr on failure.
        const std::int16_t* Frame(std::size_t frame, unsigned int channels) {
            if (frame < ChunkStart || frame >= ChunkStart + ChunkFrames) {
                // Seek only on jumps (loop, rewind); normal playback reads on.
                const bool sequential = frame >= NextFrame &&
                                        frame < NextFrame + StreamChunkFrames;
                if (!sequential) {
                    if (mp3dec_ex_seek(&Decoder, static_cast<std::uint64_t>(frame) * channels) != 0)
                        return nullptr;
                    NextFrame = frame;
                }
                do {
                    ChunkStart = NextFrame;
                    ChunkFrames = mp3dec_ex_read(&Decoder, Chunk.data(), Chunk.size()) / channels;
                    NextFrame += ChunkFrames;
                    if (ChunkFrames == 0) return nullptr;
                } while (frame >= NextFrame);
            }
            return &Chunk[(frame - ChunkStart) * channels];
        }
    };

    struct Sound {
        std::vector<std::int16_t> Samples;  // Fully decoded sounds
        std::unique_ptr<Stream> Streamed;   // Streamed sounds
        std::size_t StreamFrames = 0;
        unsigned int SampleRate = 0;
        unsigned int Channels = 0;
        std::uint64_t Cursor = 0;   // Source frame, 32.32 fixed point
        std::uint64_t Step = 0;     // Cursor advance per output frame
        float Volume = 1.0f;
        float Speed = 1.0f;
        bool Loop = false;
        bool Playing = false;
        bool Loaded = false;

        std::size_t FrameCount() const {
            if (Streamed) return StreamFrames;
            return Channels == 0 ? 0 : Samples.size() / Channels;
        }
    };

    std::vector<Sound> Sounds;
    float MasterVolume = 1.0f;
    class Lock {
    public:
        Lock() { Engine::Platform::LockAudio(); }
        ~Lock() { Engine::Platform::UnlockAudio(); }
    };

    std::uint16_t ReadU16(const std::vector<std::uint8_t>& data, std::size_t offset) {
        return static_cast<std::uint16_t>(data[offset]) |
               (static_cast<std::uint16_t>(data[offset + 1]) << 8);
    }

    std::uint32_t ReadU32(const std::vector<std::uint8_t>& data, std::size_t offset) {
        return static_cast<std::uint32_t>(data[offset]) |
               (static_cast<std::uint32_t>(data[offset + 1]) << 8) |
               (static_cast<std::uint32_t>(data[offset + 2]) << 16) |
               (static_cast<std::uint32_t>(data[offset + 3]) << 24);
    }

    bool FourCC(const std::vector<std::uint8_t>& data, std::size_t offset, const char* text) {
        return offset + 4 <= data.size() &&
            data[offset] == static_cast<std::uint8_t>(text[0]) &&
            data[offset + 1] == static_cast<std::uint8_t>(text[1]) &&
            data[offset + 2] == static_cast<std::uint8_t>(text[2]) &&
            data[offset + 3] == static_cast<std::uint8_t>(text[3]);
    }

    bool DecodeMp3(const std::vector<std::uint8_t>& bytes, Sound& sound) {
        if (bytes.empty() ||
            bytes.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            return false;

        mp3dec_t decoder;
        mp3dec_file_info_t info{};
        const int result = mp3dec_load_buf(
            &decoder, bytes.data(), bytes.size(), &info, nullptr, nullptr);

        if (result != 0 || !info.buffer || info.samples == 0 ||
            (info.channels != 1 && info.channels != 2) || info.hz <= 0 ||
            info.samples % static_cast<std::size_t>(info.channels) != 0) {
            MINIMP3_FREE(info.buffer);
            return false;
        }

        sound.Samples.assign(info.buffer, info.buffer + info.samples);
        MINIMP3_FREE(info.buffer);

        sound.SampleRate = static_cast<unsigned int>(info.hz);
        sound.Channels = static_cast<unsigned int>(info.channels);
        sound.Cursor = 0;
        sound.Volume = 1.0f;
        sound.Speed = 1.0f;
        sound.Loop = false;
        sound.Playing = false;
        sound.Loaded = true;
        return true;
    }

    bool OpenMp3Stream(std::vector<std::uint8_t>& bytes, Sound& sound) {
        if (bytes.empty()) return false;

        auto stream = std::make_unique<Stream>();
        stream->File.swap(bytes);
        if (mp3dec_ex_open_buf(&stream->Decoder, stream->File.data(),
                               stream->File.size(), MP3D_SEEK_TO_SAMPLE) != 0)
            return false;

        const int channels = stream->Decoder.info.channels;
        const int rate = stream->Decoder.info.hz;
        if ((channels != 1 && channels != 2) || rate <= 0 ||
            stream->Decoder.samples < static_cast<std::uint64_t>(channels))
            return false;

        stream->Chunk.resize(StreamChunkFrames * channels);
        sound.StreamFrames = static_cast<std::size_t>(stream->Decoder.samples / channels);
        sound.SampleRate = static_cast<unsigned int>(rate);
        sound.Channels = static_cast<unsigned int>(channels);
        sound.Streamed = std::move(stream);
        sound.Loaded = true;
        return true;
    }

    bool DecodeWav(const std::vector<std::uint8_t>& bytes, Sound& sound) {
        if (bytes.size() < 12 || !FourCC(bytes, 0, "RIFF") ||
            !FourCC(bytes, 8, "WAVE")) return false;

        bool haveFormat = false;
        bool haveData = false;
        std::uint16_t format = 0;
        std::uint16_t channels = 0;
        std::uint16_t bitsPerSample = 0;
        std::uint32_t sampleRate = 0;
        std::size_t dataOffset = 0;
        std::size_t dataSize = 0;

        for (std::size_t offset = 12; offset + 8 <= bytes.size();) {
            const std::uint32_t chunkSize = ReadU32(bytes, offset + 4);
            const std::size_t chunkStart = offset + 8;
            if (chunkSize > bytes.size() - chunkStart) return false;

            if (FourCC(bytes, offset, "fmt ")) {
                if (chunkSize < 16) return false;
                format = ReadU16(bytes, chunkStart);
                channels = ReadU16(bytes, chunkStart + 2);
                sampleRate = ReadU32(bytes, chunkStart + 4);
                bitsPerSample = ReadU16(bytes, chunkStart + 14);
                haveFormat = true;
            } else if (FourCC(bytes, offset, "data") && !haveData) {
                dataOffset = chunkStart;
                dataSize = chunkSize;
                haveData = true;
            }

            const std::size_t paddedSize = static_cast<std::size_t>(chunkSize) + (chunkSize & 1u);
            if (paddedSize > bytes.size() - chunkStart) break;
            offset = chunkStart + paddedSize;
        }

        if (!haveFormat || !haveData || format != 1 ||
            (channels != 1 && channels != 2) ||
            (bitsPerSample != 8 && bitsPerSample != 16) ||
            sampleRate == 0) return false;

        const std::size_t bytesPerSample = bitsPerSample / 8;
        const std::size_t frameBytes = bytesPerSample * channels;
        if (frameBytes == 0 || dataSize < frameBytes) return false;
        const std::size_t sampleCount = dataSize / bytesPerSample;
        sound.Samples.resize(sampleCount);

        for (std::size_t i = 0; i < sampleCount; ++i) {
            const std::size_t position = dataOffset + i * bytesPerSample;
            if (bitsPerSample == 8) {
                sound.Samples[i] = static_cast<std::int16_t>(
                    (static_cast<int>(bytes[position]) - 128) << 8);
            } else {
                sound.Samples[i] = static_cast<std::int16_t>(ReadU16(bytes, position));
            }
        }

        sound.SampleRate = sampleRate;
        sound.Channels = channels;
        sound.Cursor = 0;
        sound.Volume = 1.0f;
        sound.Speed = 1.0f;
        sound.Playing = false;
        sound.Loaded = true;
        return true;
    }

    constexpr double CursorOne = 4294967296.0;  // 1.0 in 32.32

    void UpdateStep(Sound& sound) {
        sound.Step = static_cast<std::uint64_t>(
            static_cast<double>(sound.SampleRate) * sound.Speed /
            Engine::Audio::Detail::OutputSampleRate * CursorOne);
    }

    // Takes ownership of a loaded sound and returns its ID.
    Engine::Audio::SoundId AddSound(Sound&& sound) {
        UpdateStep(sound);
        Lock guard;
        if (Sounds.size() >= std::numeric_limits<Engine::Audio::SoundId>::max() - 1) return 0;
        Sounds.push_back(std::move(sound));
        return static_cast<Engine::Audio::SoundId>(Sounds.size());
    }

    Sound* FindSound(Engine::Audio::SoundId id) {
        if (id == 0 || static_cast<std::size_t>(id) > Sounds.size()) return nullptr;
        Sound& sound = Sounds[id - 1];
        return sound.Loaded ? &sound : nullptr;
    }

    float ClampVolume(float value) {
        if (!std::isfinite(value)) return 0.0f;
        return std::max(0.0f, std::min(value, 1.0f));
    }

    std::int16_t ToSample(float value) {
        value = std::max(-32768.0f, std::min(value, 32767.0f));
        return static_cast<std::int16_t>(value);
    }
}

namespace Engine::Audio {
    namespace { bool Initialized = false; }

    bool Init() {
        Initialized = Platform::InitAudio();
        return Initialized;
    }

    bool IsInitialized() {
        return Initialized;
    }

    void Shutdown() {
        Platform::ShutdownAudio();
        Initialized = false;
        Lock guard;
        for (Sound& sound : Sounds) {
            sound.Playing = false;
            sound.Loaded = false;
            sound.Samples.clear();
        }
        Sounds.clear();
        MasterVolume = 1.0f;
    }

    SoundId Load(const char* path) {
        if (!path || !*path) return 0;

        std::vector<std::uint8_t> bytes;
        if (!FileSystem::ReadFile(path, bytes)) {
            Logger::Warning("Audio: failed to read '%s'", path);
            return 0;
        }

        Sound sound;
        const bool isWav = FourCC(bytes, 0, "RIFF");
        const bool decoded = isWav
            ? DecodeWav(bytes, sound)
            : DecodeMp3(bytes, sound);
        if (!decoded) {
            Logger::Warning("Audio: unsupported or invalid audio file '%s'", path);
            return 0;
        }

        return AddSound(std::move(sound));
    }

    SoundId LoadStream(const char* path) {
        if (!path || !*path) return 0;

        std::vector<std::uint8_t> bytes;
        if (!FileSystem::ReadFile(path, bytes)) {
            Logger::Warning("Audio: failed to read '%s'", path);
            return 0;
        }

        Sound sound;
        if (!OpenMp3Stream(bytes, sound)) {
            Logger::Warning("Audio: cannot stream '%s' (MP3 only)", path);
            return 0;
        }
        return AddSound(std::move(sound));
    }

    void Unload(SoundId id) {
        Lock guard;
        Sound* sound = FindSound(id);
        if (!sound) return;
        sound->Playing = false;
        sound->Loaded = false;
        sound->Samples.clear();
        sound->Samples.shrink_to_fit();
        sound->Streamed.reset();
    }

    void Play(SoundId id) {
        Lock guard;
        Sound* sound = FindSound(id);
        if (!sound) return;
        sound->Cursor = 0;
        sound->Playing = true;
    }

    void Stop(SoundId id) {
        Lock guard;
        Sound* sound = FindSound(id);
        if (sound) sound->Playing = false;
    }

    void SetVolume(float volume) {
        Lock guard;
        MasterVolume = ClampVolume(volume);
    }

    void SetSoundVolume(SoundId id, float volume) {
        Lock guard;
        Sound* sound = FindSound(id);
        if (sound) sound->Volume = ClampVolume(volume);
    }

    void SetSoundLoop(SoundId id, bool loop) {
        Lock guard;
        Sound* sound = FindSound(id);
        if (sound) sound->Loop = loop;
    }

    void SetSoundSpeed(SoundId id, float speed) {
        Lock guard;
        Sound* sound = FindSound(id);
        if (!sound || !std::isfinite(speed)) return;
        sound->Speed = std::max(0.05f, std::min(speed, 4.0f));
        UpdateStep(*sound);
    }

    void SetSoundTime(SoundId id, float time) {
        Lock guard;
        Sound* sound = FindSound(id);
        if (!sound || !std::isfinite(time)) return;
        const double duration = static_cast<double>(sound->FrameCount()) / sound->SampleRate;
        const double clampedTime = std::max(0.0, std::min(static_cast<double>(time), duration));
        const double frame = clampedTime * sound->SampleRate;
        sound->Cursor = static_cast<std::uint64_t>(frame * CursorOne);
        if (frame >= static_cast<double>(sound->FrameCount()) && !sound->Loop)
            sound->Playing = false;
    }

    float GetSoundTime(SoundId id) {
        Lock guard;
        Sound* sound = FindSound(id);
        if (!sound) return 0.0f;
        return static_cast<float>(sound->Cursor / CursorOne / sound->SampleRate);
    }
}

void Engine::Audio::Detail::Mix(std::int16_t* output, std::size_t frameCount) {
    if (!output) return;
    Lock guard;

    for (std::size_t frame = 0; frame < frameCount; ++frame) {
        float left = 0.0f;
        float right = 0.0f;

        for (Sound& sound : Sounds) {
            if (!sound.Loaded || !sound.Playing) continue;

            const std::uint64_t length = static_cast<std::uint64_t>(sound.FrameCount()) << 32;
            if (sound.Cursor >= length) {
                if (sound.Loop) {
                    sound.Cursor %= length;
                } else {
                    sound.Playing = false;
                    continue;
                }
            }
            const std::size_t sourceFrame = static_cast<std::size_t>(sound.Cursor >> 32);

            const std::int16_t* source = sound.Streamed
                ? sound.Streamed->Frame(sourceFrame, sound.Channels)
                : &sound.Samples[sourceFrame * sound.Channels];
            if (!source) {
                sound.Playing = false;
                continue;
            }

            const float sampleLeft = source[0];
            const float sampleRight = source[sound.Channels - 1];

            const float gain = sound.Volume * MasterVolume;
            left += sampleLeft * gain;
            right += sampleRight * gain;

            sound.Cursor += sound.Step;
            if (sound.Cursor >= length) {
                if (sound.Loop) {
                    sound.Cursor %= length;
                } else {
                    sound.Cursor = length;
                    sound.Playing = false;
                }
            }
        }

        output[frame * 2] = ToSample(left);
        output[frame * 2 + 1] = ToSample(right);
    }
}
