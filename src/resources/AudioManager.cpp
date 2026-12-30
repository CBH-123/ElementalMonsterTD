#include "AudioManager.h"

#include <algorithm>
#include <filesystem>
#include <string>

namespace {
constexpr float kSoundCleanupPadding = 0.35f;

template <typename Enum>
size_t indexOf(Enum value) {
    return static_cast<size_t>(value);
}

std::string findAssetPath(const char* relativePath) {
    const std::string path(relativePath);
    const std::string candidates[] = {
        path,
        "../" + path,
        "../../" + path,
        "../../../" + path
    };

    for (const std::string& candidate : candidates) {
        if (std::filesystem::exists(candidate)) {
            return candidate;
        }
    }
    return path;
}

float durationSeconds(const SDL_AudioSpec& spec, Uint32 length) {
    const int frameSize = SDL_AUDIO_FRAMESIZE(spec);
    if (spec.freq <= 0 || frameSize <= 0) {
        return 0.5f;
    }

    return static_cast<float>(length) / static_cast<float>(frameSize * spec.freq);
}
} // namespace

AudioManager::~AudioManager() {
    shutdown();
}

bool AudioManager::initialize() {
    if (initialized) {
        return true;
    }

    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0) {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            return false;
        }
        ownsAudioSubsystem = true;
    }

    device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    if (device == 0) {
        if (ownsAudioSubsystem) {
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            ownsAudioSubsystem = false;
        }
        return false;
    }

    loadClip(musicClips[indexOf(MusicId::Menu)], "assets/audio/music/menu_theme.wav");
    loadClip(musicClips[indexOf(MusicId::Battle)], "assets/audio/music/battle_theme.wav");

    loadClip(soundClips[indexOf(SoundId::UiClick)], "assets/audio/sfx/ui_click.wav");
    loadClip(soundClips[indexOf(SoundId::GameStart)], "assets/audio/sfx/game_start.wav");
    loadClip(soundClips[indexOf(SoundId::BuildTower)], "assets/audio/sfx/build_tower.wav");
    loadClip(soundClips[indexOf(SoundId::InvalidAction)], "assets/audio/sfx/invalid_action.wav");
    loadClip(soundClips[indexOf(SoundId::HitFire)], "assets/audio/sfx/hit_fire.wav");
    loadClip(soundClips[indexOf(SoundId::HitWater)], "assets/audio/sfx/hit_water.wav");
    loadClip(soundClips[indexOf(SoundId::HitGrass)], "assets/audio/sfx/hit_grass.wav");
    loadClip(soundClips[indexOf(SoundId::HitElectric)], "assets/audio/sfx/hit_electric.wav");
    loadClip(soundClips[indexOf(SoundId::EnemyDefeat)], "assets/audio/sfx/enemy_defeat.wav");
    loadClip(soundClips[indexOf(SoundId::Capture)], "assets/audio/sfx/capture.wav");
    loadClip(soundClips[indexOf(SoundId::Victory)], "assets/audio/sfx/victory.wav");
    loadClip(soundClips[indexOf(SoundId::Defeat)], "assets/audio/sfx/defeat.wav");

    SDL_ResumeAudioDevice(device);
    initialized = true;
    return true;
}

void AudioManager::shutdown() {
    destroyMusicStream();
    clearActiveSounds();

    for (AudioClip& clip : musicClips) {
        freeClip(clip);
    }
    for (AudioClip& clip : soundClips) {
        freeClip(clip);
    }

    if (device != 0) {
        SDL_CloseAudioDevice(device);
        device = 0;
    }

    if (ownsAudioSubsystem) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        ownsAudioSubsystem = false;
    }

    currentMusic = MusicId::Count;
    initialized = false;
}

void AudioManager::update(float dt) {
    for (ActiveSound& sound : activeSounds) {
        sound.remaining -= dt;
    }

    activeSounds.erase(
        std::remove_if(
            activeSounds.begin(),
            activeSounds.end(),
            [](const ActiveSound& sound) {
                if (sound.remaining > 0.0f) {
                    return false;
                }
                SDL_DestroyAudioStream(sound.stream);
                return true;
            }
        ),
        activeSounds.end()
    );

    if (!musicStream || muted || currentMusic == MusicId::Count) {
        return;
    }

    const AudioClip& clip = musicClips[indexOf(currentMusic)];
    const int queued = SDL_GetAudioStreamQueued(musicStream);
    if (queued >= 0 && queued < static_cast<int>(clip.length / 2)) {
        queueClip(musicStream, clip, false);
    }
}

void AudioManager::playMusic(MusicId id) {
    currentMusic = id;
    destroyMusicStream();

    if (!initialized || muted || id == MusicId::Count) {
        return;
    }

    const AudioClip& clip = musicClips[indexOf(id)];
    // Use the current music volume; muted playback would use zero gain.
    const float gain = muted ? 0.0f : musicVolume_;
    musicStream = createStream(clip, gain);
    if (!musicStream) {
        return;
    }

    queueClip(musicStream, clip, false);
}

void AudioManager::stopMusic() {
    destroyMusicStream();
    currentMusic = MusicId::Count;
}

void AudioManager::playSound(SoundId id) {
    if (!initialized || muted || id == SoundId::Count) {
        return;
    }

    const AudioClip& clip = soundClips[indexOf(id)];
    // Use the current sound-effect volume for newly created streams.
    SDL_AudioStream* stream = createStream(clip, soundVolume_);
    if (!stream) {
        return;
    }

    if (!queueClip(stream, clip, true)) {
        SDL_DestroyAudioStream(stream);
        return;
    }

    activeSounds.push_back(ActiveSound{stream, clip.duration + kSoundCleanupPadding});
}

void AudioManager::playHit(Element element) {
    switch (element) {
    case Element::Fire:
        playSound(SoundId::HitFire);
        break;
    case Element::Water:
        playSound(SoundId::HitWater);
        break;
    case Element::Grass:
        playSound(SoundId::HitGrass);
        break;
    case Element::Electric:
        playSound(SoundId::HitElectric);
        break;
    case Element::Normal:
    default:
        playSound(SoundId::HitFire);
        break;
    }
}

void AudioManager::setMuted(bool value) {
    if (muted == value) {
        return;
    }

    muted = value;
    if (muted) {
        destroyMusicStream();
        clearActiveSounds();
    } else if (currentMusic != MusicId::Count) {
        // Resume music with the current saved music volume.
        const MusicId musicToResume = currentMusic;
        playMusic(musicToResume);
    }
}

void AudioManager::toggleMuted() {
    setMuted(!muted);
}

void AudioManager::setMusicVolume(float volume) {
    musicVolume_ = std::clamp(volume, 0.0f, 1.0f);
    if (musicStream) {
        // Apply the new volume to the currently playing music stream.
        SDL_SetAudioStreamGain(musicStream, muted ? 0.0f : musicVolume_);
    }
}

void AudioManager::setSoundVolume(float volume) {
    soundVolume_ = std::clamp(volume, 0.0f, 1.0f);
    // Existing sound-effect streams are short; new sounds use the new volume.
}

bool AudioManager::loadClip(AudioClip& clip, const char* relativePath) {
    freeClip(clip);

    const std::string path = findAssetPath(relativePath);
    if (!SDL_LoadWAV(path.c_str(), &clip.spec, &clip.data, &clip.length)) {
        clip = AudioClip{};
        return false;
    }

    clip.duration = durationSeconds(clip.spec, clip.length);
    return true;
}

void AudioManager::freeClip(AudioClip& clip) {
    if (clip.data) {
        SDL_free(clip.data);
    }
    clip = AudioClip{};
}

SDL_AudioStream* AudioManager::createStream(const AudioClip& clip, float gain) {
    if (device == 0 || !clip.data || clip.length == 0) {
        return nullptr;
    }

    SDL_AudioStream* stream = SDL_CreateAudioStream(&clip.spec, nullptr);
    if (!stream) {
        return nullptr;
    }

    SDL_SetAudioStreamGain(stream, gain);
    if (!SDL_BindAudioStream(device, stream)) {
        SDL_DestroyAudioStream(stream);
        return nullptr;
    }

    return stream;
}

bool AudioManager::queueClip(SDL_AudioStream* stream, const AudioClip& clip, bool flush) {
    if (!stream || !clip.data || clip.length == 0) {
        return false;
    }

    if (!SDL_PutAudioStreamData(stream, clip.data, static_cast<int>(clip.length))) {
        return false;
    }

    return !flush || SDL_FlushAudioStream(stream);
}

void AudioManager::destroyMusicStream() {
    if (musicStream) {
        SDL_DestroyAudioStream(musicStream);
        musicStream = nullptr;
    }
}

void AudioManager::clearActiveSounds() {
    for (ActiveSound& sound : activeSounds) {
        SDL_DestroyAudioStream(sound.stream);
    }
    activeSounds.clear();
}
