#pragma once

#include "Element.h"

/**
 * @brief Element matchup table for tower attacks against enemy elements.
 *
 * Keeping the multiplier logic in a separate utility makes the battle formula
 * easy to explain in the report and keeps individual tower classes focused on
 * targeting and attack timing.
 */
class TypeChart {
public:
    /// Return the damage multiplier for an attacking element versus a defender.
    static float multiplier(Element attack, Element defense);
};
