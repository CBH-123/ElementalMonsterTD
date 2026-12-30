#pragma once

/**
 * @brief Placeholder manager for the built-in bitmap font system.
 *
 * BitmapFont currently stores its glyph data statically, so there is no file
 * resource to load or release. Keeping this manager in ResourceManager gives
 * the project a clear extension point if real font files are added later.
 */
class FontManager {
public:
    void load() {}
    void release() {}
};
