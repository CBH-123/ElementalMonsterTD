#pragma once

#include "AudioManager.h"
#include "FontManager.h"
#include "TextureManager.h"

class Renderer;

/**
 * @brief Central access point for game resources.
 *
 * TextureManager owns image loading and release. Audio stays in AudioManager
 * because it already has independent playback state and settings. BitmapFont
 * remains a static drawing helper for the built-in font.
 *
 * ResourceManager is intentionally a composition-only class: it has no base
 * class and no derived classes. Game owns one ResourceManager and asks it for
 * subsystem references instead of keeping texture/audio/font ownership spread
 * across unrelated files.
 */
class ResourceManager {
public:
    /// Initialize font resources before text rendering begins.
    void loadFonts() { fonts.load(); }

    /// Release font resources during Game shutdown.
    void releaseFonts() { fonts.release(); }

    /// Load all texture assets through Renderer so SDL texture ownership is consistent.
    void loadTextures(Renderer& renderer) { textures.load(renderer); }

    /// Destroy all SDL textures with the same Renderer that created them.
    void releaseTextures(Renderer& renderer) { textures.release(renderer); }

    AudioManager& audioManager() { return audio; }
    const AudioManager& audioManager() const { return audio; }

    FontManager& fontManager() { return fonts; }
    const FontManager& fontManager() const { return fonts; }

    TextureManager& textureManager() { return textures; }
    const TextureManager& textureManager() const { return textures; }

    TextureAssets& textureAssets() { return textures.assets(); }
    const TextureAssets& textureAssets() const { return textures.assets(); }

private:
    AudioManager audio;
    FontManager fonts;
    TextureManager textures;
};
