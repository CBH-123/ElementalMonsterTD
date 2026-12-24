#include "GameRenderWorldHelpers.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "BitmapFont.h"
#include "GameRenderHelpers.h"
#include "GameRenderStyle.h"
#include "Renderer.h"
#include "TextureManager.h"

void drawWideSegment(Renderer& renderer, Vec2 from, Vec2 to, int width, SDL_Color color) {
    const int half = width / 2;
    const int x1 = static_cast<int>(std::round(from.x));
    const int y1 = static_cast<int>(std::round(from.y));
    const int x2 = static_cast<int>(std::round(to.x));
    const int y2 = static_cast<int>(std::round(to.y));

    if (std::abs(x2 - x1) >= std::abs(y2 - y1)) {
        const int left = std::min(x1, x2);
        const int right = std::max(x1, x2);
        renderer.fillRect(SDL_Rect{left, y1 - half, right - left, width}, color);
    } else {
        const int top = std::min(y1, y2);
        const int bottom = std::max(y1, y2);
        renderer.fillRect(SDL_Rect{x1 - half, top, width, bottom - top}, color);
    }

    renderer.fillCircle(x1, y1, half, color);
    renderer.fillCircle(x2, y2, half, color);
}

float animationPulse(float progress, float start, float end) {
    if (progress <= start || progress >= end || end <= start) {
        return 0.0f;
    }
    const float phase = (progress - start) / (end - start);
    return std::sin(phase * 3.14159265f);
}

void drawParticleSegment(Renderer& renderer, Vec2 from, Vec2 to, int radius, SDL_Color color, int steps) {
    for (int i = 0; i <= steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const Vec2 point = from + (to - from) * t;
        renderer.fillCircle(
            static_cast<int>(std::round(point.x)),
            static_cast<int>(std::round(point.y)),
            radius,
            color
        );
    }
}

int enemyFacingRow(EnemyFacing facing) {
    switch (facing) {
    case EnemyFacing::Left:
        return 1;
    case EnemyFacing::Right:
        return 2;
    case EnemyFacing::Up:
        return 3;
    case EnemyFacing::Down:
    default:
        return 0;
    }
}

Vec2 enemyFacingVector(EnemyFacing facing) {
    switch (facing) {
    case EnemyFacing::Left:
        return Vec2{-1.0f, 0.0f};
    case EnemyFacing::Right:
        return Vec2{1.0f, 0.0f};
    case EnemyFacing::Up:
        return Vec2{0.0f, -1.0f};
    case EnemyFacing::Down:
    default:
        return Vec2{0.0f, 1.0f};
    }
}

bool isValidEnemyWalkTexture(SDL_Texture* texture) {
    if (!texture) {
        return false;
    }

    float width = 0.0f;
    float height = 0.0f;
    return SDL_GetTextureSize(texture, &width, &height) &&
        static_cast<int>(std::round(width)) == 1024 &&
        static_cast<int>(std::round(height)) == 1024;
}

float enemyFootstepPulse(float cycle) {
    const float halfStride = std::fmod(std::max(0.0f, cycle), 0.5f);
    const float distanceFromContact = std::min(halfStride, 0.5f - halfStride);
    return std::clamp(1.0f - distanceFromContact * 12.0f, 0.0f, 1.0f);
}

void drawEnemyFootstep(
    Renderer& renderer,
    Element element,
    Vec2 position,
    EnemyFacing facing,
    float cycle,
    bool boss
) {
    const float pulse = enemyFootstepPulse(cycle);
    if (pulse <= 0.08f) {
        return;
    }

    const Vec2 forward = enemyFacingVector(facing);
    const float trailDistance = boss ? 22.0f : 10.0f;
    const Vec2 feet{
        position.x - forward.x * trailDistance,
        position.y + (boss ? 34.0f : 17.0f) - forward.y * trailDistance * 0.35f
    };
    const int size = boss ? 8 : 4;
    const Uint8 alpha = static_cast<Uint8>(55.0f + pulse * 145.0f);

    switch (element) {
    case Element::Fire:
        renderer.fillCircle(
            static_cast<int>(feet.x),
            static_cast<int>(feet.y),
            size + 3,
            SDL_Color{255, 82, 28, static_cast<Uint8>(alpha / 2)}
        );
        drawPixelGem(renderer, static_cast<int>(feet.x - size), static_cast<int>(feet.y), size, SDL_Color{255, 178, 54, alpha});
        drawPixelGem(renderer, static_cast<int>(feet.x + size), static_cast<int>(feet.y - size), std::max(2, size - 2), SDL_Color{255, 232, 122, alpha});
        break;
    case Element::Water:
        renderer.drawCircle(
            static_cast<int>(feet.x),
            static_cast<int>(feet.y),
            size + static_cast<int>(pulse * (boss ? 14.0f : 8.0f)),
            SDL_Color{104, 218, 255, alpha}
        );
        renderer.drawCircle(
            static_cast<int>(feet.x),
            static_cast<int>(feet.y),
            std::max(2, size / 2 + static_cast<int>(pulse * 5.0f)),
            SDL_Color{224, 250, 255, static_cast<Uint8>(alpha * 3 / 4)}
        );
        break;
    case Element::Grass:
        drawPixelGem(renderer, static_cast<int>(feet.x - size), static_cast<int>(feet.y), size, SDL_Color{132, 226, 84, alpha});
        drawPixelGem(renderer, static_cast<int>(feet.x + size + 2), static_cast<int>(feet.y - size), std::max(2, size - 2), SDL_Color{211, 248, 116, alpha});
        break;
    case Element::Electric: {
        const Vec2 left{feet.x - static_cast<float>(size * 2), feet.y + static_cast<float>(size)};
        const Vec2 middle{feet.x, feet.y - static_cast<float>(size)};
        const Vec2 right{feet.x + static_cast<float>(size * 2), feet.y + static_cast<float>(size / 2)};
        drawParticleSegment(renderer, left, middle, boss ? 2 : 1, SDL_Color{255, 228, 74, alpha}, 3);
        drawParticleSegment(renderer, middle, right, boss ? 2 : 1, SDL_Color{236, 249, 255, alpha}, 3);
        break;
    }
    case Element::Normal:
    default:
        break;
    }
}

void drawRoutePath(Renderer& renderer, const std::vector<Vec2>& route, int width, SDL_Color color) {
    for (size_t i = 1; i < route.size(); ++i) {
        drawWideSegment(renderer, route[i - 1], route[i], width, color);
    }
}

void drawMapHoverPanel(Renderer& renderer, MapId id, const SDL_Rect& rect) {
    SDL_Color fill{18, 38, 29, 248};
    SDL_Color accent = rgb(112, 220, 120);
    SDL_Color secondary = rgb(255, 214, 92);

    switch (id) {
    case MapId::Riverbend:
        fill = SDL_Color{12, 35, 49, 248};
        accent = rgb(86, 205, 238);
        secondary = rgb(176, 238, 255);
        break;
    case MapId::Ruins:
        fill = SDL_Color{31, 27, 43, 248};
        accent = rgb(126, 174, 255);
        secondary = rgb(193, 137, 255);
        break;
    case MapId::Meadow:
    default:
        break;
    }

    drawElementalFrame(renderer, rect, fill, accent, true);
    renderer.fillRect(SDL_Rect{rect.x + 43, rect.y + 8, 2, rect.h - 16}, withAlpha(secondary, 135));
    renderer.fillRect(SDL_Rect{rect.x + 50, rect.y + 28, rect.w - 64, 2}, withAlpha(accent, 82));

    const int iconX = rect.x + 24;
    const int iconY = rect.y + rect.h / 2;
    if (id == MapId::Meadow) {
        renderer.fillCircle(iconX - 5, iconY + 4, 8, withAlpha(accent, 205));
        renderer.fillCircle(iconX + 5, iconY - 5, 7, withAlpha(rgb(174, 244, 112), 220));
        renderer.fillRect(SDL_Rect{iconX - 1, iconY - 3, 3, 18}, withAlpha(secondary, 190));
    } else if (id == MapId::Riverbend) {
        renderer.drawCircle(iconX, iconY, 13, withAlpha(accent, 215));
        renderer.drawCircle(iconX, iconY, 8, withAlpha(secondary, 195));
        renderer.fillCircle(iconX, iconY, 3, rgb(224, 250, 255));
    } else {
        drawPixelGem(renderer, iconX, iconY, 10, accent);
        renderer.fillRect(SDL_Rect{iconX - 14, iconY + 13, 9, 2}, withAlpha(secondary, 150));
        renderer.fillRect(SDL_Rect{iconX + 5, iconY - 15, 8, 2}, withAlpha(secondary, 150));
    }

    drawShadowedText(renderer, rect.x + 54, rect.y + 8, mapName(id), secondary, 2);
    const char* difficulty = mapDifficultyLabel(id);
    renderer.drawText(
        rect.x + rect.w - 12 - BitmapFont::textWidth(difficulty, 1),
        rect.y + 12,
        difficulty,
        withAlpha(accent, 235),
        1
    );
    drawFittedText(
        renderer,
        SDL_Rect{rect.x + 54, rect.y + 35, rect.w - 66, 12},
        mapRuleLine1(id),
        rgb(230, 238, 242),
        1
    );
    drawFittedText(
        renderer,
        SDL_Rect{rect.x + 54, rect.y + 50, rect.w - 66, 12},
        mapRuleLine2(id),
        withAlpha(accent, 235),
        1
    );
}


bool isOfficialPixelSkin(ShopSkinId skinId) {
    return skinId == ShopSkinId::FireCharmanderOfficial ||
        skinId == ShopSkinId::WaterBlastoiseOfficial ||
        skinId == ShopSkinId::GrassBulbasaurOfficial ||
        skinId == ShopSkinId::ElectricPikachuOfficial;
}

int officialShopPreviewSize() {
    return 64;
}

int officialShopPreviewLevel(ShopSkinId skinId) {
    return skinId == ShopSkinId::ElectricPikachuOfficial ? 2 : 1;
}

int officialBuildBarPreviewSize(TowerKind kind) {
    return kind == TowerKind::Electric ? 56 : 48;
}

Vec2 officialBuildBarPreviewOffset(TowerKind kind) {
    if (kind == TowerKind::Electric) {
        return Vec2{0.0f, -4.0f};
    }
    return Vec2{};
}

Vec2 officialTowerDrawOffset(TowerKind kind, int level) {
    if (kind == TowerKind::Fire && level == 2) {
        return Vec2{8.0f, 0.0f};
    }
    return Vec2{};
}

int officialCastFrame(float progress) {
    const float clamped = std::clamp(progress, 0.0f, 1.0f);
    const float slowed = std::clamp(clamped * 0.62f, 0.0f, 0.999f);
    return std::clamp(
        static_cast<int>(std::floor(slowed * static_cast<float>(kOfficialAnimationFrameCount))),
        0,
        kOfficialAnimationFrameCount - 1
    );
}

int officialTowerDisplaySize(SDL_Texture* texture, int level) {
    const int clampedLevel = std::clamp(level, 1, 3);
    int minSize = 46;
    int maxSize = 62;
    if (clampedLevel == 2) {
        minSize = 56;
        maxSize = 72;
    } else if (clampedLevel == 3) {
        minSize = 66;
        maxSize = 86;
    }

    float textureWidth = 0.0f;
    float textureHeight = 0.0f;
    if (!texture || !SDL_GetTextureSize(texture, &textureWidth, &textureHeight) ||
        textureWidth <= 0.0f || textureHeight <= 0.0f) {
        return (minSize + maxSize) / 2;
    }

    const float longestSide = std::max(textureWidth, textureHeight);
    const float areaSide = std::sqrt(textureWidth * textureHeight);
    const float materialSize = areaSide * 0.56f + longestSide * 0.30f;
    const int rounded = static_cast<int>(std::round(materialSize));
    return std::clamp(rounded, minSize, maxSize);
}

int officialTowerDisplaySizeForKind(SDL_Texture* texture, TowerKind kind, int level) {
    int size = officialTowerDisplaySize(texture, level);
    if (kind == TowerKind::Fire && level == 2) {
        size += 6;
    }
    return size;
}

void drawOfficialAnimationTexture(Renderer& renderer, SDL_Texture* texture, Vec2 center, int boundsSize) {
    drawOfficialAnimationTexture(renderer, texture, center, boundsSize, false);
}

void drawOfficialAnimationTexture(Renderer& renderer, SDL_Texture* texture, Vec2 center, int boundsSize, bool flipHorizontal) {
    if (!texture) {
        return;
    }
    const SDL_Rect bounds = rectFromCenter(center, boundsSize, boundsSize);

    float textureWidth = 0.0f;
    float textureHeight = 0.0f;
    if (!SDL_GetTextureSize(texture, &textureWidth, &textureHeight) ||
        textureWidth <= 0.0f || textureHeight <= 0.0f) {
        renderer.drawTextureRotated(texture, bounds, 0.0, flipHorizontal ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
        return;
    }

    const float sourceAspect = textureWidth / textureHeight;
    const float destAspect = static_cast<float>(bounds.w) / static_cast<float>(bounds.h);
    SDL_Rect dest = bounds;
    if (sourceAspect > destAspect) {
        dest.h = std::max(1, static_cast<int>(std::round(static_cast<float>(bounds.w) / sourceAspect)));
        dest.y += (bounds.h - dest.h) / 2;
    } else {
        dest.w = std::max(1, static_cast<int>(std::round(static_cast<float>(bounds.h) * sourceAspect)));
        dest.x += (bounds.w - dest.w) / 2;
    }

    renderer.drawTextureRotated(texture, dest, 0.0, flipHorizontal ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void drawOfficialCastEffect(
    Renderer& renderer,
    ShopSkinId skinId,
    Vec2 origin,
    Vec2 direction,
    float intensity,
    bool compact
) {
    const float clamped = std::clamp(intensity, 0.0f, 1.0f);
    if (clamped <= 0.02f) {
        return;
    }

    const Vec2 perpendicular{-direction.y, direction.x};
    const float scale = compact ? 0.58f : 0.72f;
    const Uint8 softAlpha = static_cast<Uint8>(38.0f + clamped * 82.0f);
    const Uint8 brightAlpha = static_cast<Uint8>(96.0f + clamped * 126.0f);

    switch (skinId) {
    case ShopSkinId::FireCharmanderOfficial: {
        const Vec2 flame = origin + direction * (12.0f * scale);
        renderer.fillCircle(
            static_cast<int>(flame.x),
            static_cast<int>(flame.y),
            static_cast<int>((8.0f + clamped * 7.0f) * scale),
            SDL_Color{255, 90, 28, softAlpha}
        );
        drawParticleSegment(
            renderer,
            origin,
            origin + direction * ((25.0f + clamped * 17.0f) * scale),
            compact ? 1 : 2,
            SDL_Color{255, 232, 116, brightAlpha},
            compact ? 4 : 6
        );
        drawPixelGem(
            renderer,
            static_cast<int>(flame.x + perpendicular.x * 7.0f * scale),
            static_cast<int>(flame.y + perpendicular.y * 7.0f * scale),
            compact ? 2 : 3,
            SDL_Color{255, 170, 62, brightAlpha}
        );
        break;
    }
    case ShopSkinId::WaterBlastoiseOfficial: {
        const Vec2 water = origin + direction * (14.0f * scale);
        drawParticleSegment(
            renderer,
            origin,
            origin + direction * ((31.0f + clamped * 14.0f) * scale),
            compact ? 2 : 3,
            SDL_Color{112, 210, 255, brightAlpha},
            compact ? 5 : 8
        );
        renderer.drawCircle(
            static_cast<int>(water.x),
            static_cast<int>(water.y),
            static_cast<int>((8.0f + clamped * 7.0f) * scale),
            SDL_Color{224, 250, 255, brightAlpha}
        );
        renderer.drawCircle(
            static_cast<int>(origin.x - direction.x * 5.0f * scale),
            static_cast<int>(origin.y - direction.y * 5.0f * scale),
            static_cast<int>((10.0f + clamped * 8.0f) * scale),
            SDL_Color{78, 170, 255, softAlpha}
        );
        break;
    }
    case ShopSkinId::GrassBulbasaurOfficial: {
        renderer.fillCircle(
            static_cast<int>(origin.x - direction.x * 7.0f * scale),
            static_cast<int>(origin.y - direction.y * 7.0f * scale),
            static_cast<int>((10.0f + clamped * 6.0f) * scale),
            SDL_Color{116, 218, 92, softAlpha}
        );
        for (int leaf = -1; leaf <= 1; ++leaf) {
            const Vec2 leafPosition =
                origin + direction * ((13.0f + clamped * 18.0f) * scale) +
                perpendicular * (static_cast<float>(leaf * 8) * scale);
            drawPixelGem(
                renderer,
                static_cast<int>(leafPosition.x),
                static_cast<int>(leafPosition.y),
                compact ? 2 : 3,
                leaf == 0
                    ? SDL_Color{202, 246, 112, brightAlpha}
                    : SDL_Color{78, 196, 92, brightAlpha}
            );
        }
        break;
    }
    case ShopSkinId::ElectricPikachuOfficial: {
        renderer.fillCircle(
            static_cast<int>(origin.x),
            static_cast<int>(origin.y),
            static_cast<int>((17.0f + clamped * 8.0f) * scale),
            SDL_Color{255, 224, 68, softAlpha}
        );
        for (int arc = -1; arc <= 1; ++arc) {
            const Vec2 start = origin + perpendicular * (static_cast<float>(arc * 6) * scale);
            const Vec2 bend =
                start + direction * (13.0f * scale) +
                perpendicular * (static_cast<float>((arc % 2 == 0 ? 5 : -5)) * scale);
            const Vec2 end =
                origin + direction * ((28.0f + clamped * 12.0f) * scale) +
                perpendicular * (static_cast<float>(arc * 3) * scale);
            drawParticleSegment(renderer, start, bend, compact ? 1 : 2, SDL_Color{255, 248, 154, brightAlpha}, 3);
            drawParticleSegment(renderer, bend, end, compact ? 1 : 2, SDL_Color{124, 218, 255, brightAlpha}, 3);
        }
        break;
    }
    case ShopSkinId::Count:
    default:
        break;
    }
}

int cellVariant(GridPos cell, int salt) {
    return std::abs(cell.x * 37 + cell.y * 61 + salt * 19) % 11;
}

void drawWaterTerrainMark(Renderer& renderer, const SDL_Rect& rect, GridPos cell) {
    const int cx = rect.x + rect.w / 2;
    const int cy = rect.y + rect.h / 2;
    const int shift = cellVariant(cell, 1) - 5;
    const SDL_Color ripple = SDL_Color{130, 222, 255, 68};
    const SDL_Color shine = SDL_Color{224, 250, 255, 58};

    renderer.fillCircle(cx - 7, cy + 4, 23, SDL_Color{42, 148, 174, 26});
    drawWideSegment(renderer, Vec2{static_cast<float>(cx - 22), static_cast<float>(cy - 10 + shift / 3)},
        Vec2{static_cast<float>(cx + 10), static_cast<float>(cy - 10 + shift / 3)}, 2, ripple);
    drawWideSegment(renderer, Vec2{static_cast<float>(cx - 13), static_cast<float>(cy + 3)},
        Vec2{static_cast<float>(cx + 20), static_cast<float>(cy + 3)}, 2, ripple);
    drawWideSegment(renderer, Vec2{static_cast<float>(cx - 21), static_cast<float>(cy + 15)},
        Vec2{static_cast<float>(cx + 2), static_cast<float>(cy + 15)}, 1, SDL_Color{126, 220, 255, 54});
    renderer.fillCircle(cx + 15, cy - 13, 2, shine);
    renderer.fillCircle(cx - 23, cy + 6, 2, SDL_Color{224, 250, 255, 42});
}

void drawGroveTerrainMark(Renderer& renderer, const SDL_Rect& rect, GridPos cell) {
    const int cx = rect.x + rect.w / 2;
    const int cy = rect.y + rect.h / 2;
    const int shift = cellVariant(cell, 2) - 5;
    const SDL_Color glow = SDL_Color{104, 220, 106, 28};
    const SDL_Color leaf = SDL_Color{130, 236, 96, 82};
    const SDL_Color leafDark = SDL_Color{58, 164, 82, 76};

    renderer.fillCircle(cx - 2, cy + 7, 18, glow);
    drawWideSegment(renderer, Vec2{static_cast<float>(cx - 10), static_cast<float>(cy + 14)},
        Vec2{static_cast<float>(cx + 11), static_cast<float>(cy - 9)}, 2, leafDark);
    renderer.fillCircle(cx - 13, cy - 3 + shift / 3, 5, leaf);
    renderer.fillCircle(cx + 3, cy - 13, 4, SDL_Color{162, 246, 104, 82});
    renderer.fillCircle(cx + 13, cy + 5, 5, leaf);
    renderer.fillCircle(cx - 3, cy + 15, 4, leafDark);
}

void drawCrystalTerrainMark(Renderer& renderer, const SDL_Rect& rect, GridPos cell) {
    const int cx = rect.x + rect.w / 2;
    const int cy = rect.y + rect.h / 2;
    const int shift = cellVariant(cell, 3) - 5;
    const SDL_Color glow = SDL_Color{96, 222, 255, 34};
    const SDL_Color beam = SDL_Color{128, 236, 255, 82};
    const SDL_Color core = SDL_Color{245, 252, 255, 96};

    renderer.fillCircle(cx + 1, cy, 18, glow);
    renderer.fillCircle(cx + 1, cy, 4, SDL_Color{80, 210, 255, 88});
    drawWideSegment(renderer, Vec2{static_cast<float>(cx - 14), static_cast<float>(cy)},
        Vec2{static_cast<float>(cx + 14), static_cast<float>(cy)}, 1, beam);
    drawWideSegment(renderer, Vec2{static_cast<float>(cx + 1), static_cast<float>(cy - 14)},
        Vec2{static_cast<float>(cx + 1), static_cast<float>(cy + 14)}, 1, beam);
    renderer.fillCircle(cx + 16, cy - 12 + shift / 4, 2, core);
    renderer.fillCircle(cx - 14, cy + 13, 2, SDL_Color{245, 252, 255, 64});
}

void drawCrackedTerrainMark(Renderer& renderer, const SDL_Rect& rect, GridPos cell) {
    const int cx = rect.x + rect.w / 2;
    const int cy = rect.y + rect.h / 2;
    const int shift = cellVariant(cell, 4) - 5;
    const SDL_Color crack = SDL_Color{144, 216, 255, 74};
    const SDL_Color dust = SDL_Color{210, 196, 154, 30};

    renderer.fillCircle(cx, cy, 17, dust);
    drawWideSegment(renderer, Vec2{static_cast<float>(cx - 18), static_cast<float>(cy - 7)},
        Vec2{static_cast<float>(cx - 5), static_cast<float>(cy - 7)}, 1, crack);
    drawWideSegment(renderer, Vec2{static_cast<float>(cx - 4), static_cast<float>(cy - 7)},
        Vec2{static_cast<float>(cx - 4), static_cast<float>(cy + 8 + shift / 4)}, 1, crack);
    drawWideSegment(renderer, Vec2{static_cast<float>(cx - 4), static_cast<float>(cy + 8 + shift / 4)},
        Vec2{static_cast<float>(cx + 16), static_cast<float>(cy + 8 + shift / 4)}, 1, SDL_Color{144, 216, 255, 54});
    renderer.fillRect(SDL_Rect{cx + 9, cy - 16, 6, 2}, SDL_Color{210, 196, 154, 40});
    renderer.fillRect(SDL_Rect{cx - 18, cy + 16, 8, 2}, SDL_Color{210, 196, 154, 34});
}

SDL_Color terrainDecalColor(MapTerrain terrain) {
    switch (terrain) {
    case MapTerrain::Channel:
        return SDL_Color{86, 214, 255, 190};
    case MapTerrain::Grove:
        return SDL_Color{126, 238, 94, 180};
    case MapTerrain::Crystal:
        return SDL_Color{164, 116, 255, 190};
    case MapTerrain::Cracked:
        return SDL_Color{116, 224, 255, 170};
    case MapTerrain::Ember:
        return SDL_Color{255, 138, 58, 185};
    case MapTerrain::Plain:
    default:
        return SDL_Color{255, 255, 255, 0};
    }
}

void drawTerrainDecalTexture(Renderer& renderer, const SDL_Rect& rect, GridPos cell, MapTerrain terrain, SDL_Texture* texture) {
    const Vec2 center{static_cast<float>(rect.x + rect.w / 2), static_cast<float>(rect.y + rect.h / 2)};
    const int variant = cellVariant(cell, 7);
    const float seconds = static_cast<float>(SDL_GetTicks()) * 0.001f;
    const float breathe = 0.5f + 0.5f * std::sin(seconds * 1.65f + static_cast<float>(variant) * 0.55f);
    const int size = 40 + variant % 2;
    const Uint8 decalAlpha = static_cast<Uint8>(96.0f + breathe * 54.0f);
    const SDL_Color accent = terrainDecalColor(terrain);

    renderer.fillCircle(static_cast<int>(center.x), static_cast<int>(center.y) + 2, 23, SDL_Color{0, 0, 0, 22});
    renderer.fillCircle(static_cast<int>(center.x), static_cast<int>(center.y), 25, SDL_Color{255, 242, 178, static_cast<Uint8>(18.0f + breathe * 34.0f)});
    renderer.fillCircle(static_cast<int>(center.x), static_cast<int>(center.y), 24, withAlpha(accent, static_cast<Uint8>(12.0f + breathe * 24.0f)));
    renderer.drawCircle(static_cast<int>(center.x), static_cast<int>(center.y), 24, SDL_Color{255, 248, 210, static_cast<Uint8>(38.0f + breathe * 52.0f)});
    renderer.drawCircle(static_cast<int>(center.x), static_cast<int>(center.y), 23, withAlpha(accent, static_cast<Uint8>(34.0f + breathe * 40.0f)));

    SDL_SetTextureAlphaMod(texture, decalAlpha);
    renderer.drawTexture(texture, rectFromCenter(center, size, size));
    SDL_SetTextureAlphaMod(texture, 255);

    const float angle = static_cast<float>(variant) * 0.74f;
    for (int i = 0; i < 4; ++i) {
        const float a = angle + static_cast<float>(i) * 1.5707963f;
        const int px = static_cast<int>(std::round(center.x + std::cos(a) * 22.0f));
        const int py = static_cast<int>(std::round(center.y + std::sin(a) * 17.0f));
        renderer.fillCircle(px, py, 1, SDL_Color{255, 244, 188, static_cast<Uint8>(54.0f + breathe * 48.0f)});
    }
}

void drawTerrainMark(Renderer& renderer, const Map& map, GridPos cell, SDL_Texture* texture) {
    const MapTerrain terrain = map.terrainAt(cell);
    if (terrain == MapTerrain::Plain || map.isPath(cell) || map.hasObstacle(cell)) {
        return;
    }

    const SDL_Rect rect = map.cellRect(cell);
    if (texture) {
        drawTerrainDecalTexture(renderer, rect, cell, terrain, texture);
        return;
    }

    switch (terrain) {
    case MapTerrain::Channel:
        drawWaterTerrainMark(renderer, rect, cell);
        break;
    case MapTerrain::Grove:
        drawGroveTerrainMark(renderer, rect, cell);
        break;
    case MapTerrain::Crystal:
        drawCrystalTerrainMark(renderer, rect, cell);
        break;
    case MapTerrain::Cracked:
        drawCrackedTerrainMark(renderer, rect, cell);
        break;
    case MapTerrain::Ember:
        renderer.fillCircle(rect.x + rect.w / 2 - 4, rect.y + rect.h / 2 + 6, 16, SDL_Color{255, 128, 64, 28});
        renderer.fillCircle(rect.x + rect.w / 2 + 8, rect.y + rect.h / 2 - 5, 3, SDL_Color{255, 230, 120, 72});
        renderer.fillCircle(rect.x + rect.w / 2 - 11, rect.y + rect.h / 2 + 10, 2, SDL_Color{255, 120, 72, 58});
        break;
    case MapTerrain::Plain:
    default:
        break;
    }
}

void drawObstacleCostBadge(Renderer& renderer, const Map& map, GridPos cell, SDL_Texture* coinIcon) {
    const int cost = map.obstacleRemoveCost(cell);
    if (cost <= 0) {
        return;
    }

    const SDL_Rect cellRect = map.cellRect(cell);
    char costText[16]{};
    std::snprintf(costText, sizeof(costText), "%d", cost);
    const int textW = BitmapFont::textWidth(costText, 1);
    const int badgeW = std::clamp(textW + 28, 38, 56);
    const SDL_Rect badge{
        cellRect.x + (cellRect.w - badgeW) / 2,
        cellRect.y + cellRect.h - 18,
        badgeW,
        16
    };

    renderer.fillRect(SDL_Rect{badge.x + 2, badge.y + 2, badge.w, badge.h}, SDL_Color{0, 0, 0, 95});
    renderer.fillRect(badge, SDL_Color{18, 25, 32, 216});
    renderer.drawRect(badge, SDL_Color{255, 217, 92, 150});
    if (coinIcon) {
        renderer.drawTexture(coinIcon, SDL_Rect{badge.x + 3, badge.y + 2, 12, 12});
        drawShadowedText(renderer, badge.x + 18, badge.y + 3, costText, rgb(255, 230, 120), 1);
    } else {
        drawShadowedText(renderer, badge.x + (badge.w - textW) / 2, badge.y + 3, costText, rgb(255, 230, 120), 1);
    }
}

void drawMapObstacle(Renderer& renderer, const Map& map, GridPos cell, SDL_Texture* texture, SDL_Texture* coinIcon) {
    const MapObstacle obstacle = map.obstacleAt(cell);
    if (obstacle == MapObstacle::None || map.isPath(cell)) {
        return;
    }

    const SDL_Rect cellRect = map.cellRect(cell);
    const Vec2 center = map.cellCenter(cell);
    const SDL_Color color = obstacleColor(obstacle);
    renderer.fillCircle(static_cast<int>(center.x), static_cast<int>(center.y) + 15, 24, SDL_Color{0, 0, 0, 92});

    if (texture) {
        SDL_Rect dest{};
        switch (obstacle) {
        case MapObstacle::Tree:
            dest = SDL_Rect{cellRect.x - 10, cellRect.y - 22, cellRect.w + 20, cellRect.h + 24};
            break;
        case MapObstacle::Crystal:
            dest = SDL_Rect{cellRect.x - 5, cellRect.y - 22, cellRect.w + 10, cellRect.h + 24};
            break;
        case MapObstacle::Rubble:
            dest = SDL_Rect{cellRect.x - 7, cellRect.y - 9, cellRect.w + 14, cellRect.h + 14};
            break;
        case MapObstacle::RiverRock:
            dest = SDL_Rect{cellRect.x - 7, cellRect.y - 10, cellRect.w + 14, cellRect.h + 14};
            break;
        case MapObstacle::Rock:
        default:
            dest = SDL_Rect{cellRect.x - 6, cellRect.y - 8, cellRect.w + 12, cellRect.h + 12};
            break;
        }

        renderer.drawTexture(texture, dest);
        drawObstacleCostBadge(renderer, map, cell, coinIcon);
        return;
    }

    switch (obstacle) {
    case MapObstacle::Tree:
        renderer.fillCircle(static_cast<int>(center.x) - 11, static_cast<int>(center.y) - 3, 15, color);
        renderer.fillCircle(static_cast<int>(center.x) + 9, static_cast<int>(center.y) - 6, 17, SDL_Color{86, 166, 82, 240});
        renderer.fillCircle(static_cast<int>(center.x), static_cast<int>(center.y) - 18, 14, SDL_Color{108, 196, 94, 240});
        renderer.fillRect(SDL_Rect{static_cast<int>(center.x) - 5, static_cast<int>(center.y) + 3, 10, 21}, SDL_Color{96, 64, 36, 245});
        break;
    case MapObstacle::Crystal:
        renderer.fillRect(SDL_Rect{static_cast<int>(center.x) - 9, static_cast<int>(center.y) - 23, 18, 42}, color);
        renderer.fillRect(SDL_Rect{static_cast<int>(center.x) - 20, static_cast<int>(center.y) - 6, 15, 28}, SDL_Color{65, 168, 224, 230});
        renderer.fillRect(SDL_Rect{static_cast<int>(center.x) + 7, static_cast<int>(center.y) - 2, 16, 30}, SDL_Color{150, 238, 255, 230});
        renderer.drawRect(SDL_Rect{static_cast<int>(center.x) - 9, static_cast<int>(center.y) - 23, 18, 42}, rgb(230, 250, 255));
        break;
    case MapObstacle::Rubble:
        renderer.fillRect(SDL_Rect{cellRect.x + 14, cellRect.y + 23, 34, 21}, color);
        renderer.fillRect(SDL_Rect{cellRect.x + 24, cellRect.y + 12, 22, 18}, SDL_Color{158, 136, 116, 238});
        renderer.fillRect(SDL_Rect{cellRect.x + 9, cellRect.y + 36, 18, 14}, SDL_Color{112, 94, 84, 238});
        renderer.drawRect(SDL_Rect{cellRect.x + 14, cellRect.y + 23, 34, 21}, SDL_Color{226, 204, 172, 175});
        break;
    case MapObstacle::RiverRock:
        renderer.fillRect(SDL_Rect{cellRect.x + 12, cellRect.y + 24, 36, 24}, color);
        renderer.fillRect(SDL_Rect{cellRect.x + 24, cellRect.y + 14, 24, 28}, SDL_Color{116, 154, 168, 235});
        renderer.drawRect(SDL_Rect{cellRect.x + 12, cellRect.y + 24, 38, 25}, SDL_Color{194, 232, 238, 150});
        break;
    case MapObstacle::Rock:
    default:
        renderer.fillRect(SDL_Rect{cellRect.x + 13, cellRect.y + 22, 34, 27}, color);
        renderer.fillRect(SDL_Rect{cellRect.x + 22, cellRect.y + 13, 27, 29}, SDL_Color{150, 156, 158, 235});
        renderer.drawRect(SDL_Rect{cellRect.x + 13, cellRect.y + 22, 36, 28}, SDL_Color{226, 232, 230, 140});
        break;
    }
    drawObstacleCostBadge(renderer, map, cell, coinIcon);
}