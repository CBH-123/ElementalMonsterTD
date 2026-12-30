#pragma once

#include <array>

#include "Element.h"

/**
 * @brief Runtime player resources and capture statistics.
 *
 * Player is intentionally small: Game owns one instance and resets it when a
 * new run starts. Long-term shop coins and owned skins live in Config instead.
 */
class Player {
public:
    /// Gold used for building, upgrading, selling, and clearing obstacles.
    int money = 215;
    /// Lives remaining before defeat.
    int lives = 15;
    /// Available capture attempts for weakened monsters.
    int captureBalls = 5;
    /// Captured monster count grouped by element enum index.
    std::array<int, 5> capturedByElement{};

    /// Record a successful capture for the given element.
    void addCaptured(Element element) {
        capturedByElement[indexOf(element)] += 1;
    }

private:
    static int indexOf(Element element) {
        return static_cast<int>(element);
    }
};
