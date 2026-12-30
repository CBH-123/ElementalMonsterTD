#pragma once

#include <SDL3/SDL.h>

/**
 * @brief Tiny built-in pixel font used by SDL-rendered UI.
 *
 * The project does not depend on a font file at runtime. Text is drawn from a
 * compact bitmap glyph table so menus, HUD, dialogs, and debug labels remain
 * available even when external assets fail to load.
 */
class BitmapFont {
public:
    /// Draw ASCII text at integer scale using the built-in glyph table.
    static void drawText(SDL_Renderer* renderer, int x, int y, const char* text, SDL_Color color, int scale = 2);

    /// Measure the pixel width that drawText will occupy at the same scale.
    static int textWidth(const char* text, int scale = 2);

private:
    /// Return the bitmap row data for a supported ASCII glyph.
    static const unsigned char* glyph(char c);
};
