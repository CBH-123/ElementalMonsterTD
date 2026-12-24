#pragma once

#include <array>
#include <vector>

#include <SDL3/SDL.h>

#include "Element.h"

/**
 * @brief Owns SDL audio playback for background music and sound effects.
 *
 * The manager loads WAV assets once, keeps a looping music stream alive, and
 * creates short-lived streams for overlapping sound effects. It also applies
 * saved mute and volume settings from Config.
 */
class AudioManager {
public:
    /// Background music tracks used by menu and battle screens.
    enum class MusicId {
        Menu,
        Battle,
        Count
    };

    /// One-shot sound effects triggered by UI and combat events.
    enum class SoundId {
        UiClick,
        GameStart,
        BuildTower,
        InvalidAction,
        HitFire,
        HitWater,
        HitGrass,
        HitElectric,
        EnemyDefeat,
        Capture,
        Victory,
        Defeat,
        Count
    };

    AudioManager() = default;
    ~AudioManager();

    /// Initialize SDL audio, open the playback device, and load all clips.
    bool initialize();
    /// Release streams, clip memory, and the SDL audio subsystem owned here.
    void shutdown();
    /// Reclaim finished sound streams and keep the current music loop queued.
    void update(float dt);

    /// Start or replace the active background music.
    void playMusic(MusicId id);
    /// Stop the active background music.
    void stopMusic();
    /// Play a short one-shot sound effect.
    void playSound(SoundId id);
    /// Play the element-specific hit sound for a projectile impact.
    void playHit(Element element);

    void setMuted(bool value);
    void toggleMuted();
    bool isMuted() const { return muted; }

    // Volume control API. Values are clamped to 0.0f - 1.0f.
    float musicVolume() const { return musicVolume_; }
    float soundVolume() const { return soundVolume_; }
    void setMusicVolume(float volume);   // 0.0f ~ 1.0f
    void setSoundVolume(float volume);   // 0.0f ~ 1.0f

private:
    struct AudioClip {
        SDL_AudioSpec spec{};
        Uint8* data = nullptr;
        Uint32 length = 0;
        float duration = 0.0f;
    };

    struct ActiveSound {
        SDL_AudioStream* stream = nullptr;
        float remaining = 0.0f;
    };

    SDL_AudioDeviceID device = 0;
    std::array<AudioClip, static_cast<size_t>(MusicId::Count)> musicClips{};
    std::array<AudioClip, static_cast<size_t>(SoundId::Count)> soundClips{};
    std::vector<ActiveSound> activeSounds;
    SDL_AudioStream* musicStream = nullptr;
    MusicId currentMusic = MusicId::Count;
    bool initialized = false;
    bool muted = false;
    bool ownsAudioSubsystem = false;

    float musicVolume_ = 0.42f;   // Default matches the original tuning.
    float soundVolume_ = 0.78f;   // Default matches the original tuning.

    // Low-level helpers isolate SDL allocation and cleanup from gameplay code.
    bool loadClip(AudioClip& clip, const char* relativePath);
    void freeClip(AudioClip& clip);
    SDL_AudioStream* createStream(const AudioClip& clip, float gain);
    bool queueClip(SDL_AudioStream* stream, const AudioClip& clip, bool flush);
    void destroyMusicStream();
    void clearActiveSounds();
};
