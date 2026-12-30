#include "TypeChart.h"

float TypeChart::multiplier(Element attack, Element defense) {
    if (attack == Element::Fire && defense == Element::Grass) return 1.6f;
    if (attack == Element::Water && defense == Element::Fire) return 1.6f;
    if (attack == Element::Grass && defense == Element::Water) return 1.6f;
    if (attack == Element::Electric && defense == Element::Water) return 1.7f;

    if (attack == Element::Fire && defense == Element::Water) return 0.65f;
    if (attack == Element::Water && defense == Element::Grass) return 0.65f;
    if (attack == Element::Grass && defense == Element::Fire) return 0.65f;
    if (attack == Element::Electric && defense == Element::Grass) return 0.75f;

    return 1.0f;
}
