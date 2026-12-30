#pragma once

class AudioManager;
class Config;

/**
 * @brief Synchronizes runtime audio state with persistent Config settings.
 */
class AudioSettingsSystem {
public:
    static void toggleMasterMute(AudioManager& audio, Config& config);
    static void setMasterVolume(AudioManager& audio, Config& config, float value);
    static void setMusicVolume(AudioManager& audio, Config& config, float value);
    static void setSoundVolume(AudioManager& audio, Config& config, float value);
    static void toggleMusicVolume(AudioManager& audio, Config& config);
    static void toggleSoundVolume(AudioManager& audio, Config& config);
};
