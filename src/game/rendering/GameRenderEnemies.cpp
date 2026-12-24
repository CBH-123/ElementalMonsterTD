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
 * @brief Draw all enemies, boss variants, status bars, and selection indicators.
 *
 * Main steps:
 * 1. Draw elemental footstep effects under moving enemies.
 * 2. Choose boss, walking, or idle textures depending on enemy state.
 * 3. Draw HP bars, trait badges, boss warning accents, and selection rings.
 */
void Game::drawEnemies() {
    // Enemy rendering is driven by movement distance rather than wall-clock time.
    // Slow effects, pause, turns, and Agate knockback therefore affect the walk
    // cycle naturally without changing collision or route logic.
    for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
        const Enemy& enemy = enemies[i];
        const Vec2 pos = enemy.position();
        const SDL_Color color = elementColor(enemy.element());

        const bool boss = enemy.isBoss();
        const int selectionRadius = boss ? 64 : 32;
        const int capturableRadius = boss ? 0 : 28;
        const float walkCycle = enemy.walkCycle();
        const float walkAngle = walkCycle * 6.28318530718f;
        const float lift = enemy.isMoving() ? std::abs(std::sin(walkAngle)) : 0.0f;
        const float landing = enemy.isMoving()
            ? std::pow(std::abs(std::cos(walkAngle)), 8.0f)
            : 0.0f;
        const Vec2 forward = enemyFacingVector(enemy.facing());
        const Vec2 knockbackOffset = enemy.isKnockedBack()
            ? forward * (boss ? -8.0f : -4.0f)
            : Vec2{};

        if (boss) {
            renderer->fillCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 66, SDL_Color{255, 88, 70, 44});
            renderer->drawCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 67, rgb(255, 210, 90));
            renderer->drawCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 58, SDL_Color{255, 255, 255, 92});
            renderer->drawCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), 48, SDL_Color{255, 92, 82, 120});
            if (enemy.isBossSkillPaused()) {
                const float pulse = 0.5f + 0.5f * std::sin(walkCycle * 6.28318530718f + static_cast<float>(enemy.id()));
                renderer->fillCircle(
                    static_cast<int>(pos.x),
                    static_cast<int>(pos.y),
                    72 + static_cast<int>(pulse * 10.0f),
                    SDL_Color{22, 8, 34, static_cast<Uint8>(58 + pulse * 42.0f)}
                );
                renderer->drawCircle(
                    static_cast<int>(pos.x),
                    static_cast<int>(pos.y),
                    76 + static_cast<int>(pulse * 10.0f),
                    SDL_Color{185, 80, 255, 150}
                );
            }
        }

        if (enemy.isMoving()) {
            drawEnemyFootstep(
                *renderer,
                enemy.element(),
                pos,
                enemy.facing(),
                walkCycle,
                boss
            );
        }

        const int shadowRadius = boss
            ? 38 + static_cast<int>(landing * 5.0f)
            : 18;
        const Uint8 shadowAlpha = boss
            ? static_cast<Uint8>(68.0f + landing * 35.0f)
            : 80;
        renderer->fillCircle(
            static_cast<int>(pos.x),
            static_cast<int>(pos.y) + (boss ? 25 : 10),
            shadowRadius,
            SDL_Color{0, 0, 0, shadowAlpha}
        );

        if (boss && enemy.isMoving() && landing > 0.55f) {
            const int ringRadius = 35 + static_cast<int>((landing - 0.55f) * 30.0f);
            renderer->drawCircle(
                static_cast<int>(pos.x),
                static_cast<int>(pos.y) + 24,
                ringRadius,
                SDL_Color{color.r, color.g, color.b, static_cast<Uint8>(landing * 105.0f)}
            );
        }

        if (boss) {
            SDL_Texture* texture = bossTexture(enemy.element());
            if (!texture) {
                texture = enemyTexture(enemy.element());
            }

            Vec2 bodyCenter{
                pos.x + std::sin(walkAngle) * (enemy.isMoving() ? 2.8f : 0.0f) + knockbackOffset.x,
                pos.y - 4.0f - lift * 5.0f + knockbackOffset.y
            };
            float widthScale = 1.0f + landing * 0.045f - lift * 0.018f;
            float heightScale = 1.0f - landing * 0.055f + lift * 0.035f;
            double bodyAngle = enemy.isMoving() ? std::sin(walkAngle) * 3.2 : 0.0;
            if (enemy.isKnockedBack()) {
                bodyAngle -= static_cast<double>(forward.x) * 9.0;
                heightScale *= 0.92f;
                widthScale *= 1.05f;
            }

            if (texture) {
                renderer->drawTextureRotated(
                    texture,
                    rectFromCenter(
                        bodyCenter,
                        std::max(1, static_cast<int>(std::round(112.0f * widthScale))),
                        std::max(1, static_cast<int>(std::round(112.0f * heightScale)))
                    ),
                    bodyAngle
                );
            } else {
                renderer->fillCircle(
                    static_cast<int>(bodyCenter.x),
                    static_cast<int>(bodyCenter.y),
                    30,
                    color
                );
                renderer->drawCircle(
                    static_cast<int>(bodyCenter.x),
                    static_cast<int>(bodyCenter.y),
                    31,
                    rgb(20, 24, 28)
                );
            }
        } else {
            SDL_Texture* walkTexture = enemyWalkTexture(enemy.element());
            const bool useWalkSheet = isValidEnemyWalkTexture(walkTexture);
            const int row = enemyFacingRow(enemy.facing());
            int frame = enemy.isMoving()
                ? static_cast<int>(std::floor(walkCycle * 4.0f)) % 4
                : 0;
            if (enemy.isKnockedBack()) {
                frame = 3 - frame;
            }

            Vec2 bodyCenter{
                pos.x + knockbackOffset.x,
                pos.y - 3.0f - lift * 1.5f + knockbackOffset.y
            };
            const float widthScale = enemy.isKnockedBack() ? 1.08f : 1.0f;
            const float heightScale = enemy.isKnockedBack() ? 0.90f : 1.0f;
            const int bodyWidth = std::max(1, static_cast<int>(std::round(58.0f * widthScale)));
            const int bodyHeight = std::max(1, static_cast<int>(std::round(58.0f * heightScale)));

            if (useWalkSheet) {
                renderer->drawTexture(
                    walkTexture,
                    SDL_Rect{frame * 256, row * 256, 256, 256},
                    rectFromCenter(bodyCenter, bodyWidth, bodyHeight)
                );
            } else if (SDL_Texture* texture = enemyTexture(enemy.element())) {
                const double fallbackAngle = enemy.isKnockedBack()
                    ? -static_cast<double>(forward.x) * 8.0
                    : 0.0;
                renderer->drawTextureRotated(
                    texture,
                    rectFromCenter(bodyCenter, bodyWidth, bodyHeight),
                    fallbackAngle
                );
            } else {
                renderer->fillCircle(static_cast<int>(bodyCenter.x), static_cast<int>(bodyCenter.y), 14, color);
                renderer->drawCircle(static_cast<int>(bodyCenter.x), static_cast<int>(bodyCenter.y), 15, rgb(20, 24, 28));
            }
        }

        if (enemy.isCapturable()) {
            renderer->drawCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), capturableRadius, rgb(255, 255, 255));
        }

        if (i == selectedEnemyIndex) {
            renderer->drawCircle(static_cast<int>(pos.x), static_cast<int>(pos.y), selectionRadius, rgb(255, 230, 120));
        }

        if (boss) {
            drawCenteredOutlinedText(*renderer, static_cast<int>(pos.x), static_cast<int>(pos.y) - 82, "BOSS", rgb(255, 230, 120), 2);
        }

        const int barW = boss ? 104 : 44;
        const int hpW = static_cast<int>(barW * enemy.hpRatio());
        SDL_Rect bg{static_cast<int>(pos.x) - barW / 2, static_cast<int>(pos.y) - (boss ? 66 : 34), barW, boss ? 10 : 6};
        SDL_Rect hp{bg.x, bg.y, hpW, bg.h};
        renderer->fillRect(bg, rgb(42, 20, 24));
        renderer->fillRect(hp, boss ? rgb(255, 92, 82) : rgb(92, 225, 112));
    }
}

