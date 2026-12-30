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
 * @brief Draw transient hit, capture, death, level-up, lightning, and crystal effects.
 *
 * Main steps:
 * 1. Draw delayed lightning chain textures between linked enemies.
 * 2. Draw sprite-backed or primitive fallback effects by EffectKind.
 * 3. Draw level-up official evolution accents when a skin is equipped.
 * 4. Draw Agate crystal particles after larger effect sprites.
 */
void Game::drawEffects() {
    for (const LightningChainVisual& chain : lightningChains) {
        if (chain.age < 0.0f) {
            continue;
        }

        const float t = std::clamp(chain.age / chain.duration, 0.0f, 1.0f);
        const float fadeIn = std::clamp(t / 0.10f, 0.0f, 1.0f);
        const float fadeOut = std::clamp((1.0f - t) / 0.28f, 0.0f, 1.0f);
        const Uint8 alpha = static_cast<Uint8>(245.0f * std::min(fadeIn, fadeOut));
        const Vec2 delta = chain.to - chain.from;
        const float length = std::max(1.0f, std::sqrt(delta.x * delta.x + delta.y * delta.y));
        const Vec2 center = chain.from + delta * 0.5f;
        const double angleDegrees = std::atan2(delta.y, delta.x) * 57.2957795 + 90.0;

        if (SDL_Texture* texture = lightningTexture(chain.textureIndex)) {
            SDL_SetTextureAlphaMod(texture, alpha);
            renderer->drawTextureRotated(
                texture,
                rectFromCenter(center, chain.size, static_cast<int>(length)),
                angleDegrees
            );
            SDL_SetTextureAlphaMod(texture, 255);
        }
    }

    for (const EffectVisual& effect : effects) {
        const float t = std::clamp(effect.age / effect.duration, 0.0f, 1.0f);
        const float intensity = std::clamp(effect.intensity, 0.2f, 1.0f);
        const float hitScale = effect.kind == EffectKind::Hit ? (0.56f + 0.44f * intensity) : 1.0f;
        const float hitAlphaScale = effect.kind == EffectKind::Hit ? (0.34f + 0.66f * intensity) : 1.0f;
        const int size = static_cast<int>(std::round(
            (static_cast<float>(effect.size) + static_cast<float>(effect.size) * 0.35f * t) * hitScale
        ));
        const SDL_Color color = skinAccentColor(effect.skinId, effect.element);
        const SDL_Color highlight = skinHighlightColor(effect.skinId, effect.element);

        if (effect.kind == EffectKind::Hit || effect.kind == EffectKind::AgateStrike) {
            renderer->fillCircle(
                static_cast<int>(effect.position.x),
                static_cast<int>(effect.position.y),
                static_cast<int>(std::round((18.0f + 10.0f * t) * hitScale)),
                SDL_Color{color.r, color.g, color.b, static_cast<Uint8>(70.0f * hitAlphaScale)}
            );
        } else if (effect.kind == EffectKind::Capture) {
            renderer->drawCircle(static_cast<int>(effect.position.x), static_cast<int>(effect.position.y), 32 + static_cast<int>(20.0f * t), rgb(255, 255, 255));
            renderer->fillCircle(static_cast<int>(effect.position.x), static_cast<int>(effect.position.y), 20, SDL_Color{255, 230, 120, 54});
        } else if (effect.kind == EffectKind::LevelUp) {
            const int outerRadius = 34 + static_cast<int>(36.0f * t);
            const int innerRadius = 22 + static_cast<int>(18.0f * (1.0f - t));
            renderer->fillCircle(static_cast<int>(effect.position.x), static_cast<int>(effect.position.y), outerRadius, SDL_Color{255, 220, 110, 52});
            renderer->fillCircle(static_cast<int>(effect.position.x), static_cast<int>(effect.position.y), innerRadius, SDL_Color{color.r, color.g, color.b, 92});
            renderer->drawCircle(static_cast<int>(effect.position.x), static_cast<int>(effect.position.y), outerRadius + 4, SDL_Color{255, 245, 180, 180});
            renderer->drawCircle(static_cast<int>(effect.position.x), static_cast<int>(effect.position.y), 16 + static_cast<int>(24.0f * t), SDL_Color{highlight.r, highlight.g, highlight.b, 168});
        } else {
            renderer->fillCircle(static_cast<int>(effect.position.x), static_cast<int>(effect.position.y), 24 + static_cast<int>(16.0f * t), SDL_Color{255, 220, 120, 62});
        }

        if (effect.kind == EffectKind::LevelUp) {
            SDL_Texture* stageTexture = nullptr;
            if (isOfficialPixelSkin(effect.skinId)) {
                stageTexture = resources.textureManager().officialAnimation(effect.skinId, effect.stage).staticFrame;
            } else {
                stageTexture = shopSkinTexture(effect.skinId);
            }

            if (stageTexture) {
                const int alpha = static_cast<int>(220.0f * (1.0f - t));
                SDL_SetTextureAlphaMod(stageTexture, static_cast<Uint8>(std::clamp(alpha, 0, 255)));
                drawTextureCentered(
                    *renderer,
                    stageTexture,
                    Vec2{effect.position.x, effect.position.y - 10.0f * t},
                    size + static_cast<int>(20.0f * (1.0f - t)),
                    size + static_cast<int>(20.0f * (1.0f - t))
                );
                SDL_SetTextureAlphaMod(stageTexture, 255);
            } else {
                renderer->drawCircle(static_cast<int>(effect.position.x), static_cast<int>(effect.position.y), size / 2, color);
            }
        } else if (SDL_Texture* texture = effectTexture(effect.kind)) {
            SDL_SetTextureColorMod(texture, color.r, color.g, color.b);
            if (effect.kind == EffectKind::Hit) {
                SDL_SetTextureAlphaMod(texture, static_cast<Uint8>(std::clamp(255.0f * hitAlphaScale, 0.0f, 255.0f)));
            }
            drawTextureCentered(*renderer, texture, effect.position, size, size);
            SDL_SetTextureColorMod(texture, 255, 255, 255);
            if (effect.kind == EffectKind::Hit) {
                SDL_SetTextureAlphaMod(texture, 255);
            }
        } else {
            renderer->drawCircle(static_cast<int>(effect.position.x), static_cast<int>(effect.position.y), size / 2, color);
        }

        if (effect.kind == EffectKind::Hit) {
            switch (effect.skinId) {
            case ShopSkinId::FireCharmander:
            case ShopSkinId::FireCharmanderOfficial:
                renderer->fillCircle(
                    static_cast<int>(effect.position.x),
                    static_cast<int>(effect.position.y),
                    static_cast<int>(std::round((9.0f + 6.0f * (1.0f - t)) * hitScale)),
                    SDL_Color{highlight.r, highlight.g, highlight.b, static_cast<Uint8>(110.0f * hitAlphaScale)}
                );
                break;
            case ShopSkinId::WaterBlastoise:
            case ShopSkinId::WaterBlastoiseOfficial:
                renderer->drawCircle(
                    static_cast<int>(effect.position.x),
                    static_cast<int>(effect.position.y),
                    static_cast<int>(std::round((14.0f + 12.0f * t) * hitScale)),
                    SDL_Color{highlight.r, highlight.g, highlight.b, static_cast<Uint8>(128.0f * hitAlphaScale)}
                );
                break;
            case ShopSkinId::GrassBulbasaur:
            case ShopSkinId::GrassBulbasaurOfficial:
                for (int leaf = -1; leaf <= 1; ++leaf) {
                    drawPixelGem(
                        *renderer,
                        static_cast<int>(std::round(effect.position.x + leaf * 12.0f * hitScale)),
                        static_cast<int>(std::round(effect.position.y - 8.0f * hitScale + std::abs(leaf) * 5.0f * hitScale)),
                        std::max(1, static_cast<int>(std::round(3.0f * hitScale))),
                        SDL_Color{highlight.r, highlight.g, highlight.b, static_cast<Uint8>(188.0f * hitAlphaScale)}
                    );
                }
                break;
            case ShopSkinId::ElectricPikachu:
            case ShopSkinId::ElectricPikachuOfficial:
                {
                const float arcX = 18.0f * hitScale;
                const float arcY = 10.0f * hitScale;
                const float crossX = 16.0f * hitScale;
                const float crossY = 4.0f * hitScale;
                const int sparkRadius = std::max(1, static_cast<int>(std::round(2.0f * hitScale)));
                drawParticleSegment(
                    *renderer,
                    Vec2{effect.position.x - arcX, effect.position.y + arcY},
                    Vec2{effect.position.x + arcX, effect.position.y - arcY},
                    sparkRadius,
                    SDL_Color{highlight.r, highlight.g, highlight.b, static_cast<Uint8>(176.0f * hitAlphaScale)},
                    4
                );
                drawParticleSegment(
                    *renderer,
                    Vec2{effect.position.x - crossX, effect.position.y - crossY},
                    Vec2{effect.position.x + crossX, effect.position.y + crossY},
                    sparkRadius,
                    SDL_Color{255, 214, 92, static_cast<Uint8>(146.0f * hitAlphaScale)},
                    4
                );
                }
                break;
            case ShopSkinId::Count:
            default:
                break;
            }
        }

        if (effect.kind == EffectKind::AgateStrike) {
            const Uint8 alpha = static_cast<Uint8>(255.0f * (1.0f - t));
            drawCenteredOutlinedText(
                *renderer,
                static_cast<int>(effect.position.x),
                static_cast<int>(effect.position.y) - 54 - static_cast<int>(t * 20.0f),
                "-30% MAX HP",
                SDL_Color{220, 250, 255, alpha},
                1
            );
        }

        if (effect.kind == EffectKind::LevelUp) {
            const Uint8 alpha = static_cast<Uint8>(230.0f * (1.0f - t));
            const char* label = effect.skinId == ShopSkinId::Count ? "LEVEL UP!" : "EVOLVE!";
            drawCenteredOutlinedText(
                *renderer,
                static_cast<int>(effect.position.x),
                static_cast<int>(effect.position.y) - 74 - static_cast<int>(t * 24.0f),
                label,
                SDL_Color{255, 242, 176, alpha},
                2
            );

            for (int ray = 0; ray < 6; ++ray) {
                const float angle = static_cast<float>(ray) * 6.2831853f / 6.0f + t * 1.4f;
                const Vec2 rayFrom{
                    effect.position.x + std::cos(angle) * 14.0f,
                    effect.position.y + std::sin(angle) * 14.0f
                };
                const Vec2 rayTo{
                    effect.position.x + std::cos(angle) * (32.0f + 18.0f * t),
                    effect.position.y + std::sin(angle) * (32.0f + 18.0f * t)
                };
                drawParticleSegment(
                    *renderer,
                    rayFrom,
                    rayTo,
                    2,
                    SDL_Color{highlight.r, highlight.g, highlight.b, alpha},
                    4
                );
            }
        }
    }

    for (const CrystalParticle& particle : crystalParticles) {
        const float life = 1.0f - std::clamp(particle.age / particle.duration, 0.0f, 1.0f);
        SDL_Color color = particle.color;
        color.a = static_cast<Uint8>(255.0f * life);
        const int size = std::max(1, static_cast<int>(static_cast<float>(particle.size) * (0.55f + life * 0.7f)));
        drawPixelGem(
            *renderer,
            static_cast<int>(particle.position.x),
            static_cast<int>(particle.position.y),
            size,
            color
        );
    }
}

/**
 * @brief Draw the full-screen Agate ultimate overlay.
 *
 * This is a cosmetic pass controlled by agateUltimateTimer and
 * agateImpactFlashTimer; it does not apply gameplay damage.
 */
void Game::drawAgateUltimateOverlay() {
    if (agateUltimateTimer <= 0.0f && agateImpactFlashTimer <= 0.0f) {
        return;
    }

    if (agateImpactFlashTimer > 0.0f) {
        const float impactLife = std::clamp(agateImpactFlashTimer / 0.2f, 0.0f, 1.0f);
        renderer->fillRect(
            SDL_Rect{0, 0, WindowWidth, WindowHeight},
            SDL_Color{190, 242, 255, static_cast<Uint8>(72.0f * impactLife)}
        );
    }

    if (agateUltimateTimer <= 0.0f) {
        return;
    }

    const float progress = 1.0f - std::clamp(agateUltimateTimer / 1.05f, 0.0f, 1.0f);
    const float crestFadeIn = std::clamp(progress / 0.14f, 0.0f, 1.0f);
    const float crestFadeOut = std::clamp((0.92f - progress) / 0.32f, 0.0f, 1.0f);
    const Uint8 crestAlpha = static_cast<Uint8>(220.0f * std::min(crestFadeIn, crestFadeOut));

    renderer->fillRect(SDL_Rect{0, 0, WindowWidth, 70}, SDL_Color{5, 18, 42, 125});
    renderer->fillRect(SDL_Rect{0, WindowHeight - 70, WindowWidth, 70}, SDL_Color{5, 18, 42, 125});
    renderer->fillRect(SDL_Rect{0, 70, 58, WindowHeight - 140}, SDL_Color{5, 18, 42, 96});
    renderer->fillRect(SDL_Rect{WindowWidth - 58, 70, 58, WindowHeight - 140}, SDL_Color{5, 18, 42, 96});

    const int centerX = WindowWidth / 2;
    const int centerY = WindowHeight / 2;
    for (int i = 0; i < 12; ++i) {
        const float angle = static_cast<float>(i) * 6.2831853f / 12.0f;
        const Vec2 from{
            static_cast<float>(centerX) + std::cos(angle) * 150.0f,
            static_cast<float>(centerY) + std::sin(angle) * 110.0f
        };
        const Vec2 to{
            static_cast<float>(centerX) + std::cos(angle) * 620.0f,
            static_cast<float>(centerY) + std::sin(angle) * 390.0f
        };
        drawWideSegment(*renderer, from, to, 4, SDL_Color{112, 222, 255, static_cast<Uint8>(crestAlpha / 2)});
    }

    if (uiAssets.agateUltimateCrest && crestAlpha > 0) {
        SDL_SetTextureAlphaMod(uiAssets.agateUltimateCrest, crestAlpha);
        renderer->drawTexture(
            uiAssets.agateUltimateCrest,
            SDL_Rect{centerX - 310, centerY - 194, 620, 388}
        );
        SDL_SetTextureAlphaMod(uiAssets.agateUltimateCrest, 255);
    }

    if (progress < 0.22f) {
        const float flashLife = 1.0f - progress / 0.22f;
        renderer->fillRect(
            SDL_Rect{0, 0, WindowWidth, WindowHeight},
            SDL_Color{220, 252, 255, static_cast<Uint8>(150.0f * flashLife)}
        );
    }

    if (progress > 0.12f && progress < 0.78f) {
        drawCenteredOutlinedText(
            *renderer,
            centerX,
            centerY + 178,
            "AGATE RUSH",
            SDL_Color{220, 250, 255, crestAlpha},
            4
        );
        drawCenteredShadowedText(
            *renderer,
            centerX,
            centerY + 224,
            "EXIT TO SPAWN",
            SDL_Color{126, 218, 255, crestAlpha},
            2
        );
    }
}

/**
 * @brief Draw the full-screen boss execution overlay.
 *
 * This is a cosmetic pass controlled by bossUltimateTimer and
 * bossImpactFlashTimer after combat code has selected/destroyed a tower.
 */
void Game::drawBossUltimateOverlay() {
    if (bossUltimateTimer <= 0.0f && bossImpactFlashTimer <= 0.0f) {
        return;
    }

    const SDL_Color accent = elementColor(bossUltimateElement);
    if (bossImpactFlashTimer > 0.0f) {
        const float impactLife = std::clamp(bossImpactFlashTimer / 0.22f, 0.0f, 1.0f);
        renderer->fillRect(
            SDL_Rect{0, 0, WindowWidth, WindowHeight},
            SDL_Color{255, 54, 92, static_cast<Uint8>(120.0f * impactLife)}
        );
    }

    if (bossUltimateTimer <= 0.0f) {
        return;
    }

    const float progress = 1.0f - std::clamp(bossUltimateTimer / 1.15f, 0.0f, 1.0f);
    const float fadeIn = std::clamp(progress / 0.12f, 0.0f, 1.0f);
    const float fadeOut = std::clamp((1.0f - progress) / 0.26f, 0.0f, 1.0f);
    const float alphaF = std::min(fadeIn, fadeOut);
    const Uint8 alpha = static_cast<Uint8>(220.0f * alphaF);

    renderer->fillRect(SDL_Rect{0, 0, WindowWidth, 86}, SDL_Color{5, 4, 10, static_cast<Uint8>(178.0f * alphaF)});
    renderer->fillRect(SDL_Rect{0, WindowHeight - 86, WindowWidth, 86}, SDL_Color{5, 4, 10, static_cast<Uint8>(178.0f * alphaF)});
    renderer->fillRect(SDL_Rect{0, 86, WindowWidth, WindowHeight - 172}, SDL_Color{32, 0, 24, static_cast<Uint8>(58.0f * alphaF)});

    const Vec2 focus = bossUltimatePosition.x > 0.0f || bossUltimatePosition.y > 0.0f
        ? bossUltimatePosition
        : Vec2{WindowWidth / 2.0f, WindowHeight / 2.0f};
    const int centerX = WindowWidth / 2;
    const int centerY = WindowHeight / 2;
    for (int i = 0; i < 18; ++i) {
        const float y = 110.0f + static_cast<float>(i * 34);
        const float offset = std::fmod(progress * 920.0f + static_cast<float>(i * 73), 420.0f);
        const Vec2 from{-120.0f + offset, y};
        const Vec2 to{static_cast<float>(WindowWidth) + 120.0f + offset * 0.25f, y - 150.0f};
        const Uint8 lineAlpha = static_cast<Uint8>((70.0f + static_cast<float>((i % 4) * 20)) * alphaF);
        const bool useBossRed = i % 2 == 0;
        const Uint8 lineR = useBossRed ? static_cast<Uint8>(255) : accent.r;
        const Uint8 lineG = useBossRed ? static_cast<Uint8>(48) : accent.g;
        const Uint8 lineB = useBossRed ? static_cast<Uint8>(96) : accent.b;
        drawWideSegment(
            *renderer,
            from,
            to,
            3 + (i % 3),
            SDL_Color{lineR, lineG, lineB, lineAlpha}
        );
    }

    for (int i = 0; i < 12; ++i) {
        const float angle = static_cast<float>(i) * 6.2831853f / 12.0f + progress * 1.3f;
        const Vec2 end{
            focus.x + std::cos(angle) * (220.0f + progress * 520.0f),
            focus.y + std::sin(angle) * (150.0f + progress * 390.0f)
        };
        drawWideSegment(
            *renderer,
            focus,
            end,
            5,
            SDL_Color{255, 220, 250, static_cast<Uint8>(72.0f * alphaF)}
        );
    }

    if (uiAssets.bossUltimateCrest && alpha > 0) {
        const int crestSize = 430 + static_cast<int>(progress * 120.0f);
        SDL_SetTextureAlphaMod(uiAssets.bossUltimateCrest, alpha);
        renderer->drawTexture(
            uiAssets.bossUltimateCrest,
            SDL_Rect{centerX - crestSize / 2, centerY - crestSize / 2 - 26, crestSize, crestSize}
        );
        SDL_SetTextureAlphaMod(uiAssets.bossUltimateCrest, 255);
    } else {
        renderer->fillCircle(centerX, centerY - 26, 160 + static_cast<int>(progress * 60.0f), SDL_Color{180, 22, 72, alpha});
        renderer->drawCircle(centerX, centerY - 26, 190, SDL_Color{255, 90, 140, alpha});
    }

    if (progress < 0.18f) {
        const float flashLife = 1.0f - progress / 0.18f;
        renderer->fillRect(
            SDL_Rect{0, 0, WindowWidth, WindowHeight},
            SDL_Color{255, 238, 250, static_cast<Uint8>(132.0f * flashLife)}
        );
    }

    if (progress > 0.10f && progress < 0.86f) {
        drawCenteredOutlinedText(
            *renderer,
            centerX,
            centerY + 168,
            "BOSS EXECUTION",
            SDL_Color{255, 218, 238, alpha},
            4
        );
        drawCenteredShadowedText(
            *renderer,
            centerX,
            centerY + 214,
            "NEAREST TOWER ERASED",
            SDL_Color{255, 110, 150, alpha},
            2
        );
    }
}

