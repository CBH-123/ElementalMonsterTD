#pragma once

#include <algorithm>

#include <SDL3/SDL.h>

#include "GameTypes.h"

namespace game_internal {

inline bool pointInRect(int x, int y, const SDL_Rect& rect) {
    return x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h;
}

inline Vec2 lerp(Vec2 a, Vec2 b, float t) {
    return a + (b - a) * std::clamp(t, 0.0f, 1.0f);
}

} // namespace game_internal
