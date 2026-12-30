#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "BitmapFont.h"
#include "Config.h"
#include "GameMath.h"
#include "GameRenderHelpers.h"
#include "GameRenderStyle.h"
#include "GameRenderWorldHelpers.h"
#include "SkinRuntime.h"
#include "TypeChart.h"

using namespace game_internal;

/**
 * @brief Draw active projectile visuals between towers and enemies.
 *
 * Projectiles are purely visual in this pass; damage is already handled by
 * GameCombatProjectiles.cpp. The renderer chooses official skin colors/effects,
 * elemental projectile textures, and fallback primitive shapes.
 */
void Game::drawProjectiles() {
    for (const ProjectileVisual& projectile : projectiles) {
        if (projectile.age < 0.0f) {
            continue;
        }
        const SDL_Color color = skinAccentColor(projectile.skinId, projectile.element);
        const SDL_Color highlight = skinHighlightColor(projectile.skinId, projectile.element);
        const Vec2 pos = projectile.position;
        const Vec2 motion = pos - projectile.previousPosition;
        const float motionLength = std::sqrt(motion.x * motion.x + motion.y * motion.y);
        const Vec2 trail = motionLength > 0.001f
            ? pos - motion * (std::min(34.0f, motionLength) / motionLength)
            : projectile.previousPosition;

        drawWideSegment(*renderer, trail, pos, 8, SDL_Color{color.r, color.g, color.b, 82});
        renderer->fillCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 13, SDL_Color{color.r, color.g, color.b, 90});
        renderer->fillCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 5, SDL_Color{highlight.r, highlight.g, highlight.b, 170});

        if (SDL_Texture* texture = projectileTexture(projectile.element)) {
            const int size = projectile.element == Element::Electric ? 42 : 36;
            SDL_SetTextureColorMod(texture, color.r, color.g, color.b);
            drawTextureCentered(*renderer, texture, pos, size, size);
            SDL_SetTextureColorMod(texture, 255, 255, 255);
        } else {
            renderer->fillCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 8, color);
            renderer->drawCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 11, rgb(255, 255, 255));
        }

        switch (projectile.skinId) {
        case ShopSkinId::FireCharmander:
        case ShopSkinId::FireCharmanderOfficial:
            renderer->fillCircle(static_cast<int>(pos.x - 7), static_cast<int>(pos.y + 4), 3, SDL_Color{255, 174, 90, 138});
            break;
        case ShopSkinId::WaterBlastoise:
        case ShopSkinId::WaterBlastoiseOfficial:
            renderer->drawCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 15, SDL_Color{214, 238, 255, 112});
            break;
        case ShopSkinId::GrassBulbasaur:
        case ShopSkinId::GrassBulbasaurOfficial:
            drawPixelGem(*renderer, static_cast<int>(pos.x + 7), static_cast<int>(pos.y - 2), 3, SDL_Color{182, 244, 110, 200});
            break;
        case ShopSkinId::ElectricPikachu:
        case ShopSkinId::ElectricPikachuOfficial:
            drawParticleSegment(
                *renderer,
                Vec2{pos.x - 10.0f, pos.y + 6.0f},
                Vec2{pos.x + 10.0f, pos.y - 6.0f},
                2,
                SDL_Color{255, 246, 164, 168},
                3
            );
            break;
        case ShopSkinId::Count:
        default:
            break;
        }
    }
}

/**
 * @brief Draw Agate's road-rush actor and its swing trail.
 *
 * The rush state is updated in combat code; this pass converts its route
 * position, phase, and angle into a sprite/particle presentation.
 */
void Game::drawAgateRush() {
    if (!agateRush.active()) {
        return;
    }

    const float totalLength = map.routeLength();
    Vec2 drawPosition = agateRush.position;
    float scale = 1.0f;
    if (agateRush.phase == AgateRushPhase::Summoning) {
        drawPosition = map.routePointAt(std::max(0.0f, totalLength - 30.0f));
        const float progress = 1.0f - std::clamp(agateRush.phaseTimer / 0.55f, 0.0f, 1.0f);
        scale = 0.25f + 0.75f * (1.0f - std::pow(1.0f - progress, 3.0f));
    } else if (agateRush.phase == AgateRushPhase::Vanishing) {
        drawPosition = map.routePointAt(std::min(30.0f, totalLength));
        scale = std::clamp(agateRush.phaseTimer / 0.52f, 0.0f, 1.0f);
    }

    const Vec2 direction = map.routeDirectionAt(agateRush.routeDistance, true);
    if (agateRush.phase == AgateRushPhase::Rushing && uiAssets.agateTower) {
        for (int i = 2; i >= 1; --i) {
            const float trailDistance = std::min(totalLength, agateRush.routeDistance + 34.0f * static_cast<float>(i));
            const Vec2 trailPosition = map.routePointAt(trailDistance);
            const Vec2 trailDirection = map.routeDirectionAt(trailDistance, true);
            const float trailAngle = std::atan2(trailDirection.y, trailDirection.x) * 57.2957795f;
            SDL_SetTextureAlphaMod(uiAssets.agateTower, static_cast<Uint8>(34 + i * 20));
            renderer->drawTextureRotated(
                uiAssets.agateTower,
                rectFromCenter(trailPosition, 126 - i * 10, 84 - i * 7),
                trailAngle
            );
        }
        SDL_SetTextureAlphaMod(uiAssets.agateTower, 255);
    }

    renderer->fillCircle(
        static_cast<int>(drawPosition.x),
        static_cast<int>(drawPosition.y) + 22,
        static_cast<int>(44.0f * scale),
        SDL_Color{0, 0, 0, 96}
    );

    if (agateRush.phase == AgateRushPhase::Rushing && uiAssets.agateSwing) {
        const Vec2 shockPosition{
            drawPosition.x + direction.x * 54.0f,
            drawPosition.y + direction.y * 54.0f
        };
        SDL_SetTextureAlphaMod(uiAssets.agateSwing, 190);
        renderer->drawTextureRotated(
            uiAssets.agateSwing,
            rectFromCenter(shockPosition, 112, 112),
            agateRush.angleDegrees
        );
        SDL_SetTextureAlphaMod(uiAssets.agateSwing, 255);
    }

    if (uiAssets.agateTower) {
        renderer->drawTextureRotated(
            uiAssets.agateTower,
            rectFromCenter(
                drawPosition,
                static_cast<int>(144.0f * scale),
                static_cast<int>(96.0f * scale)
            ),
            agateRush.angleDegrees
        );
    }

    if (agateRush.phase == AgateRushPhase::Rushing) {
        renderer->drawCircle(
            static_cast<int>(drawPosition.x),
            static_cast<int>(drawPosition.y),
            52,
            SDL_Color{150, 235, 255, 118}
        );
    }
}

