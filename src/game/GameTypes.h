#pragma once

#include <cmath>

/// Lightweight 2D vector used for world-space positions and directions.
struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

/// Integer grid coordinate for tower placement, path cells, and terrain data.
struct GridPos {
    int x = 0;
    int y = 0;

    bool operator==(const GridPos& other) const {
        return x == other.x && y == other.y;
    }
};

/// Difficulty controls starting lives and wave scaling.
enum class Difficulty {
    Easy,
    Normal,
    Hard
};

/// Convert difficulty to the uppercase UI label used on the main menu.
inline const char* difficultyName(Difficulty difficulty) {
    switch (difficulty) {
    case Difficulty::Easy:
        return "EASY";
    case Difficulty::Normal:
        return "NORMAL";
    case Difficulty::Hard:
        return "HARD";
    default:
        return "NORMAL";
    }
}

/// Convert menu button index to difficulty, defaulting to Normal.
inline Difficulty difficultyFromIndex(int index) {
    switch (index) {
    case 0:
        return Difficulty::Easy;
    case 2:
        return Difficulty::Hard;
    case 1:
    default:
        return Difficulty::Normal;
    }
}

/// Convert difficulty back to its menu button index.
inline int difficultyIndex(Difficulty difficulty) {
    switch (difficulty) {
    case Difficulty::Easy:
        return 0;
    case Difficulty::Hard:
        return 2;
    case Difficulty::Normal:
    default:
        return 1;
    }
}

/// Squared distance avoids a square root when only comparisons are needed.
inline float distanceSquared(Vec2 a, Vec2 b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return dx * dx + dy * dy;
}

/// Euclidean distance in world pixels.
inline float distance(Vec2 a, Vec2 b) {
    return std::sqrt(distanceSquared(a, b));
}

/// Basic vector arithmetic helpers keep movement code readable.
inline Vec2 operator+(Vec2 a, Vec2 b) {
    return {a.x + b.x, a.y + b.y};
}

inline Vec2 operator-(Vec2 a, Vec2 b) {
    return {a.x - b.x, a.y - b.y};
}

inline Vec2 operator*(Vec2 a, float scalar) {
    return {a.x * scalar, a.y * scalar};
}
