#include "Element.h"

const char* toString(Element element) {
    switch (element) {
    case Element::Fire:
        return "FIRE";
    case Element::Water:
        return "WATER";
    case Element::Grass:
        return "GRASS";
    case Element::Electric:
        return "ELECTRIC";
    case Element::Normal:
    default:
        return "NORMAL";
    }
}

SDL_Color elementColor(Element element) {
    switch (element) {
    case Element::Fire:
        return SDL_Color{230, 74, 61, 255};
    case Element::Water:
        return SDL_Color{57, 134, 229, 255};
    case Element::Grass:
        return SDL_Color{72, 176, 95, 255};
    case Element::Electric:
        return SDL_Color{236, 194, 56, 255};
    case Element::Normal:
    default:
        return SDL_Color{180, 184, 190, 255};
    }
}
