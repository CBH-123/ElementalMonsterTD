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

namespace {
Vec2 officialTowerFacingDrawOffset(TowerKind kind, int level, bool backFacing, bool flipHorizontal) {
    Vec2 offset = officialTowerDrawOffset(kind, level);
    if (kind == TowerKind::Fire && level == 2 && backFacing) {
        offset.x = 3.0f;
    }
    if (flipHorizontal) {
        offset.x = -offset.x;
    }
    return offset;
}
} // namespace

/**
 * @brief Draw all living player towers and their selection/animation layers.
 *
 * Main steps:
 * 1. Draw selection range and base circles.
 * 2. Resolve equipped skins and official evolution animation frames.
 * 3. Apply attack squash/offset only to the tower body, keeping UI badges fixed.
 * 4. Draw tower stats such as level, cooldown, and element accents.
 */
void Game::drawTowers() {
    // Tower bases and UI badges stay fixed. Only the tower body receives attack
    // animation offsets so selection rings, level labels, and range circles are
    // stable while the projectile launch is visually synchronized.
    for (int i = 0; i < static_cast<int>(towers.size()); ++i) {
        if (!towers[i]) {
            continue;
        }

        const MonsterTower& tower = *towers[i];
        const Vec2 pos = tower.position();
        const SDL_Color color = elementColor(tower.element());
        const int level = tower.level();
        const int baseRadius = 22 + level * 3;
        const int auraRadius = 16 + level * 3;

        if (i == selectedTowerIndex) {
            renderer->drawCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), static_cast<int>(tower.range()), SDL_Color{255, 245, 180, 105});
            renderer->fillCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 34, SDL_Color{255, 235, 130, 34});
            renderer->drawCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 34, rgb(255, 238, 132));
        }

        renderer->fillCircle(static_cast<int>(pos.x), static_cast<int>(pos.y) + 16, baseRadius, SDL_Color{0, 0, 0, 90});
        renderer->fillCircle(static_cast<int>(pos.x), static_cast<int>(pos.y) + 9, baseRadius + 2, SDL_Color{64, 50, 39, 245});
        renderer->drawCircle(static_cast<int>(pos.x), static_cast<int>(pos.y) + 9, baseRadius + 3, rgb(214, 190, 132));
        renderer->fillCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), auraRadius, withAlpha(color, static_cast<Uint8>(105 + level * 20)));

        Vec2 bodyCenter{pos.x, pos.y - 8.0f};
        float bodyWidthScale = 1.0f;
        float bodyHeightScale = 1.0f;
        float bodyAngle = 0.0f;
        float attackProgress = 1.0f;
        float attackFlash = 0.0f;
        const Vec2 attackDirection = tower.attackDirection();
        const ShopSkinId activeSkin = equippedSkinForTowerKind(tower.kind());
        const OfficialAnimationSet& officialAnimation =
            resources.textureManager().officialAnimation(tower.kind(), tower.level(), tower.usesBackFacingSprite());
        const bool useOfficialCast =
            isOfficialPixelSkin(activeSkin) &&
            officialAnimation.valid();

        if (tower.isAttackAnimating()) {
            attackProgress = tower.attackAnimationProgress();
            attackFlash = animationPulse(attackProgress, 0.16f, 0.78f);

            if (!useOfficialCast) {
                switch (tower.kind()) {
            case TowerKind::Fire: {
                const float windup = animationPulse(attackProgress, 0.0f, 0.34f);
                const float thrust = animationPulse(attackProgress, 0.18f, 0.72f);
                bodyCenter = bodyCenter - attackDirection * (4.0f * windup);
                bodyCenter = bodyCenter + attackDirection * (12.0f * thrust);
                bodyWidthScale = 1.0f + 0.10f * thrust - 0.04f * windup;
                bodyHeightScale = 1.0f - 0.06f * thrust + 0.04f * windup;
                bodyAngle = attackDirection.x * 7.0f * thrust;
                break;
            }
            case TowerKind::Water: {
                const float charge = animationPulse(attackProgress, 0.0f, 0.46f);
                const float release = animationPulse(attackProgress, 0.28f, 0.86f);
                bodyCenter.y += 5.0f * charge - 8.0f * release;
                bodyCenter = bodyCenter + attackDirection * (4.0f * release);
                bodyWidthScale = 1.0f + 0.10f * charge - 0.05f * release;
                bodyHeightScale = 1.0f - 0.13f * charge + 0.09f * release;
                bodyAngle = attackDirection.x * 3.0f * release;
                break;
            }
            case TowerKind::Grass: {
                const float sway = animationPulse(attackProgress, 0.0f, 0.56f);
                const float release = animationPulse(attackProgress, 0.30f, 0.94f);
                bodyCenter = bodyCenter + attackDirection * (7.0f * release);
                bodyCenter.x -= attackDirection.x * 3.0f * sway;
                bodyAngle = attackDirection.x * (11.0f * release - 5.0f * sway);
                bodyWidthScale = 1.0f + 0.05f * release;
                bodyHeightScale = 1.0f - 0.04f * release;
                break;
            }
            case TowerKind::Electric: {
                const float pulse = animationPulse(attackProgress, 0.0f, 0.88f);
                const float jitterX = std::sin(attackProgress * 68.0f) * 3.0f * pulse;
                const float jitterY = std::cos(attackProgress * 54.0f) * 2.0f * pulse;
                bodyCenter.x += jitterX + attackDirection.x * 4.0f * pulse;
                bodyCenter.y += jitterY + attackDirection.y * 4.0f * pulse;
                bodyWidthScale = 1.0f + 0.08f * pulse;
                bodyHeightScale = 1.0f + 0.08f * pulse;
                bodyAngle = std::sin(attackProgress * 52.0f) * 4.0f * pulse;
                break;
            }
            case TowerKind::Agate:
                break;
                }
            }
        }

        const int size = 64 + level * 8;
        const Vec2 muzzle = bodyCenter + attackDirection * (static_cast<float>(size) * 0.38f);

        if (tower.isAttackAnimating() && attackFlash > 0.0f) {
            const Uint8 softAlpha = static_cast<Uint8>(55.0f + attackFlash * 80.0f);
            const Uint8 brightAlpha = static_cast<Uint8>(110.0f + attackFlash * 120.0f);

            if (useOfficialCast) {
                drawOfficialCastEffect(
                    *renderer,
                    activeSkin,
                    muzzle,
                    attackDirection,
                    attackFlash,
                    false
                );
            } else {
                switch (tower.kind()) {
            case TowerKind::Fire: {
                const int radius = 7 + static_cast<int>(attackFlash * 10.0f);
                const SDL_Color outer = (activeSkin == ShopSkinId::FireCharmander || activeSkin == ShopSkinId::FireCharmanderOfficial)
                    ? SDL_Color{255, 118, 34, softAlpha}
                    : SDL_Color{255, 72, 26, softAlpha};
                const SDL_Color inner = (activeSkin == ShopSkinId::FireCharmander || activeSkin == ShopSkinId::FireCharmanderOfficial)
                    ? SDL_Color{255, 228, 124, brightAlpha}
                    : SDL_Color{255, 210, 72, brightAlpha};
                renderer->fillCircle(
                    static_cast<int>(muzzle.x),
                    static_cast<int>(muzzle.y),
                    radius + 7,
                    outer
                );
                renderer->fillCircle(
                    static_cast<int>(muzzle.x),
                    static_cast<int>(muzzle.y),
                    radius,
                    inner
                );
                drawParticleSegment(
                    *renderer,
                    muzzle - attackDirection * 6.0f,
                    muzzle + attackDirection * (18.0f + attackFlash * 10.0f),
                    2,
                    (activeSkin == ShopSkinId::FireCharmander || activeSkin == ShopSkinId::FireCharmanderOfficial)
                        ? SDL_Color{255, 246, 172, brightAlpha}
                        : SDL_Color{255, 238, 140, brightAlpha},
                    5
                );
                if (activeSkin == ShopSkinId::FireCharmander || activeSkin == ShopSkinId::FireCharmanderOfficial) {
                    renderer->fillCircle(
                        static_cast<int>(muzzle.x + attackDirection.x * 12.0f),
                        static_cast<int>(muzzle.y + attackDirection.y * 12.0f),
                        4 + static_cast<int>(attackFlash * 4.0f),
                        SDL_Color{255, 160, 70, brightAlpha}
                    );
                }
                break;
            }
            case TowerKind::Water: {
                const int rippleRadius = 12 + static_cast<int>(attackProgress * 20.0f);
                renderer->drawCircle(
                    static_cast<int>(pos.x),
                    static_cast<int>(pos.y) + 3,
                    rippleRadius,
                    SDL_Color{104, 210, 255, softAlpha}
                );
                renderer->drawCircle(
                    static_cast<int>(muzzle.x),
                    static_cast<int>(muzzle.y),
                    7 + static_cast<int>(attackFlash * 6.0f),
                    SDL_Color{220, 250, 255, brightAlpha}
                );
                renderer->fillCircle(
                    static_cast<int>(muzzle.x),
                    static_cast<int>(muzzle.y),
                    5,
                    (activeSkin == ShopSkinId::WaterBlastoise || activeSkin == ShopSkinId::WaterBlastoiseOfficial)
                        ? SDL_Color{64, 150, 255, brightAlpha}
                        : SDL_Color{80, 182, 255, brightAlpha}
                );
                if (activeSkin == ShopSkinId::WaterBlastoise || activeSkin == ShopSkinId::WaterBlastoiseOfficial) {
                    renderer->drawCircle(
                        static_cast<int>(muzzle.x),
                        static_cast<int>(muzzle.y),
                        12 + static_cast<int>(attackFlash * 5.0f),
                        SDL_Color{198, 230, 255, brightAlpha}
                    );
                }
                break;
            }
            case TowerKind::Grass: {
                for (int leaf = 0; leaf < 4; ++leaf) {
                    const float side = static_cast<float>(leaf) - 1.5f;
                    const Vec2 perpendicular{-attackDirection.y, attackDirection.x};
                    const Vec2 leafPos =
                        muzzle + attackDirection * (5.0f + attackFlash * (8.0f + leaf * 3.0f)) +
                        perpendicular * (side * 6.0f);
                    drawPixelGem(
                        *renderer,
                        static_cast<int>(leafPos.x),
                        static_cast<int>(leafPos.y),
                        3 + (leaf % 2),
                        leaf % 2 == 0
                            ? SDL_Color{166, 246, 96, brightAlpha}
                            : SDL_Color{72, 196, 92, brightAlpha}
                    );
                }
                if (activeSkin == ShopSkinId::GrassBulbasaur || activeSkin == ShopSkinId::GrassBulbasaurOfficial) {
                    renderer->fillCircle(
                        static_cast<int>(bodyCenter.x - attackDirection.x * 8.0f),
                        static_cast<int>(bodyCenter.y - attackDirection.y * 6.0f),
                        7 + static_cast<int>(attackFlash * 4.0f),
                        SDL_Color{136, 214, 96, softAlpha}
                    );
                }
                break;
            }
            case TowerKind::Electric: {
                renderer->fillCircle(
                    static_cast<int>(bodyCenter.x),
                    static_cast<int>(bodyCenter.y),
                    30 + static_cast<int>(attackFlash * 7.0f),
                    SDL_Color{255, 225, 72, softAlpha}
                );
                const Vec2 perpendicular{-attackDirection.y, attackDirection.x};
                for (int arc = -1; arc <= 1; ++arc) {
                    const Vec2 arcStart = bodyCenter + perpendicular * static_cast<float>(arc * 7);
                    const Vec2 bend =
                        arcStart + attackDirection * 15.0f +
                        perpendicular * static_cast<float>((arc % 2 == 0 ? 1 : -1) * 5);
                    const Vec2 arcEnd = muzzle + attackDirection * 12.0f + perpendicular * static_cast<float>(arc * 3);
                    drawParticleSegment(
                        *renderer,
                        arcStart,
                        bend,
                        2,
                        SDL_Color{255, 242, 128, brightAlpha},
                        4
                    );
                    drawParticleSegment(
                        *renderer,
                        bend,
                        arcEnd,
                        2,
                        SDL_Color{140, 224, 255, brightAlpha},
                        4
                    );
                }
                if (activeSkin == ShopSkinId::ElectricPikachu || activeSkin == ShopSkinId::ElectricPikachuOfficial) {
                    const Vec2 cheeks{-attackDirection.y * 9.0f, attackDirection.x * 9.0f};
                    renderer->fillCircle(
                        static_cast<int>(bodyCenter.x + cheeks.x),
                        static_cast<int>(bodyCenter.y + cheeks.y),
                        4,
                        SDL_Color{255, 122, 92, brightAlpha}
                    );
                    renderer->fillCircle(
                        static_cast<int>(bodyCenter.x - cheeks.x),
                        static_cast<int>(bodyCenter.y - cheeks.y),
                        4,
                        SDL_Color{255, 122, 92, brightAlpha}
                    );
                }
                break;
            }
            case TowerKind::Agate:
                break;
                }
            }
        }

        if (useOfficialCast) {
            const int frame = tower.isAttackAnimating()
                ? officialCastFrame(attackProgress)
                : 0;
            SDL_Texture* texture = tower.isAttackAnimating()
                ? officialAnimation.frames[static_cast<std::size_t>(frame)]
                : officialAnimation.staticFrame;
            const int officialWidth = officialTowerDisplaySizeForKind(texture, tower.kind(), level);
            const bool flipHorizontal = tower.usesBackFacingSprite()
                ? !tower.facesRightSide()
                : tower.facesRightSide();
            const Vec2 drawOffset = officialTowerFacingDrawOffset(
                tower.kind(),
                level,
                tower.usesBackFacingSprite(),
                flipHorizontal
            );
            drawOfficialAnimationTexture(
                *renderer,
                texture,
                bodyCenter + drawOffset,
                officialWidth,
                flipHorizontal
            );
        } else if (SDL_Texture* texture = towerTexture(tower.kind())) {
            const int bodyWidth = std::max(1, static_cast<int>(std::round(size * bodyWidthScale)));
            const int bodyHeight = std::max(1, static_cast<int>(std::round(size * bodyHeightScale)));
            renderer->drawTextureRotated(
                texture,
                rectFromCenter(bodyCenter, bodyWidth, bodyHeight),
                bodyAngle
            );
        } else {
            renderer->fillCircle(
                static_cast<int>(bodyCenter.x),
                static_cast<int>(bodyCenter.y),
                static_cast<int>(auraRadius * std::max(bodyWidthScale, bodyHeightScale)),
                color
            );
        }

        char levelText[8]{};
        std::snprintf(levelText, sizeof(levelText), "%d", tower.level());
        const SDL_Rect badge{static_cast<int>(pos.x) + 18, static_cast<int>(pos.y) - 32, 20, 19};
        renderer->fillRect(badge, rgb(255, 230, 120));
        renderer->drawRect(badge, rgb(30, 34, 38));
        renderer->drawText(badge.x + 4, badge.y + 2, levelText, rgb(20, 24, 28), 2);
    }
}

/**
 * @brief Draw fade-out snapshots of towers destroyed by boss skills.
 *
 * The tower object has already been erased, so this pass uses TowerDeathVisual
 * data captured just before deletion. Official skins render their current
 * evolution static frame; normal skins fall back to tower textures.
 */
void Game::drawTowerDeathVisuals() {
    for (const TowerDeathVisual& visual : towerDeathVisuals) {
        const float progress = visual.duration > 0.001f
            ? std::clamp(visual.age / visual.duration, 0.0f, 1.0f)
            : 1.0f;
        const float fade = progress < 0.22f
            ? 1.0f
            : 1.0f - std::clamp((progress - 0.22f) / 0.78f, 0.0f, 1.0f);
        const int alpha = std::clamp(static_cast<int>(fade * 220.0f), 0, 220);
        const float sink = progress * 18.0f;
        const int size = visual.kind == TowerKind::Agate ? 66 : 74;
        const Vec2 center{visual.position.x, visual.position.y - 8.0f + sink};

        renderer->fillCircle(
            static_cast<int>(visual.position.x),
            static_cast<int>(visual.position.y) + 15,
            24,
            SDL_Color{0, 0, 0, static_cast<Uint8>(std::clamp(alpha / 2, 0, 120))}
        );

        const ShopSkinId activeSkin = equippedSkinForTowerKind(visual.kind);
        const OfficialAnimationSet& officialAnimation =
            resources.textureManager().officialAnimation(visual.kind, visual.level, visual.backFacing);
        if (isOfficialPixelSkin(activeSkin) && officialAnimation.valid()) {
            SDL_Texture* texture = officialAnimation.staticFrame;
            SDL_SetTextureColorMod(texture, 8, 8, 8);
            SDL_SetTextureAlphaMod(texture, static_cast<Uint8>(alpha));
            const bool flipHorizontal = visual.backFacing ? !visual.facingRight : visual.facingRight;
            const Vec2 drawOffset = officialTowerFacingDrawOffset(
                visual.kind,
                visual.level,
                visual.backFacing,
                flipHorizontal
            );
            drawOfficialAnimationTexture(
                *renderer,
                texture,
                center + drawOffset,
                officialTowerDisplaySizeForKind(texture, visual.kind, visual.level),
                flipHorizontal
            );
            SDL_SetTextureColorMod(texture, 255, 255, 255);
            SDL_SetTextureAlphaMod(texture, 255);
        } else if (SDL_Texture* texture = towerTexture(visual.kind)) {
            SDL_SetTextureColorMod(texture, 8, 8, 8);
            SDL_SetTextureAlphaMod(texture, static_cast<Uint8>(alpha));
            renderer->drawTexture(texture, rectFromCenter(center, size, size));
            SDL_SetTextureColorMod(texture, 255, 255, 255);
            SDL_SetTextureAlphaMod(texture, 255);
        } else {
            renderer->fillCircle(
                static_cast<int>(center.x),
                static_cast<int>(center.y),
                26,
                SDL_Color{0, 0, 0, static_cast<Uint8>(alpha)}
            );
        }

        const Uint8 sparkAlpha = static_cast<Uint8>(std::clamp(alpha / 2, 0, 110));
        renderer->drawCircle(
            static_cast<int>(visual.position.x),
            static_cast<int>(visual.position.y),
            30 + static_cast<int>(progress * 14.0f),
            withAlpha(elementColor(visual.element), sparkAlpha)
        );
    }
}

