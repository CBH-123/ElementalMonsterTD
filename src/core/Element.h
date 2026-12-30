#pragma once

#include <SDL3/SDL.h>

/// Element type used by towers, enemies, projectile hits, UI colors, and bonuses.
enum class Element {
    Normal,
    Fire,
    Water,
    Grass,
    Electric
};

/// Convert an element enum into the short uppercase UI label.
const char* toString(Element element);

/// Return the representative UI color for an element.
SDL_Color elementColor(Element element);
