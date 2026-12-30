#include "AudioSettingsSystem.h"

#include "AudioManager.h"
#include "Config.h"

void AudioSettingsSystem::toggleMasterMute(AudioManager& audio, Config& config) {
    audio.toggleMuted();
    config.setMuted(audio.isMuted());
    config.save();
}

void AudioSettingsSystem::setMasterVolume(AudioManager& audio, Config& config, float value) {
    audio.setMuted(false);
    audio.setMusicVolume(value);
    audio.setSoundVolume(value);
    config.setMuted(false);
    config.setMusicVolume(value);
    config.setSoundVolume(value);
    config.save();
}

void AudioSettingsSystem::setMusicVolume(AudioManager& audio, Config& config, float value) {
    audio.setMuted(false);
    audio.setMusicVolume(value);
    config.setMuted(false);
    config.setMusicVolume(value);
    config.save();
}

void AudioSettingsSystem::setSoundVolume(AudioManager& audio, Config& config, float value) {
    audio.setMuted(false);
    audio.setSoundVolume(value);
    config.setMuted(false);
    config.setSoundVolume(value);
    config.save();
}

void AudioSettingsSystem::toggleMusicVolume(AudioManager& audio, Config& config) {
    const bool enable = audio.musicVolume() <= 0.001f;
    setMusicVolume(audio, config, enable ? 0.42f : 0.0f);
}

void AudioSettingsSystem::toggleSoundVolume(AudioManager& audio, Config& config) {
    const bool enable = audio.soundVolume() <= 0.001f;
    setSoundVolume(audio, config, enable ? 0.78f : 0.0f);
}
