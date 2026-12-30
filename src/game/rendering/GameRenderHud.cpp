#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "BitmapFont.h"
#include "Config.h"
#include "GameRenderHelpers.h"
#include "GameRenderStyle.h"
#include "GameRenderWorldHelpers.h"
#include "GameUILayout.h"
#include "SkinRuntime.h"
#include "TypeChart.h"

using namespace game_internal;
void Game::drawSelectionPanel() {
    const SDL_Rect panel = commandPanelRect();
    const SDL_Rect visualPanel{panel.x, panel.y, panel.w, panel.h + 54};
    const SDL_Rect frameRect{panel.x + 28, panel.y + 38, panel.w - 56, panel.h - 2};
    renderer->fillRect(visualPanel, SDL_Color{12, 19, 27, 246});
    drawOrnateFrame(*renderer, uiAssets.fantasyPanelFrame, frameRect, 84, 18);
    drawTitlePlate(
        *renderer,
        SDL_Rect{panel.x + 108, panel.y + 22, 240, 48},
        "COMMAND",
        rgb(255, 214, 92),
        3
    );

    char subline[96]{};
    std::snprintf(subline, sizeof(subline), "%s  %s", map.name(), map.difficultyLabel());
    drawFittedText(*renderer, SDL_Rect{panel.x + 36, panel.y + 82, panel.w - 72, 16}, subline, rgb(190, 205, 220), 1);
    renderer->fillRect(SDL_Rect{panel.x + 36, panel.y + 102, panel.w - 72, 2}, SDL_Color{214, 174, 82, 135});

    const int contentX = panel.x + 36;
    const int contentW = panel.w - 72;
    const int metricGap = 14;
    const int metricW = (contentW - metricGap * 2) / 3;
    const SDL_Rect portrait{contentX, panel.y + 116, 104, 104};
    const SDL_Rect textArea{contentX + 120, panel.y + 116, contentW - 120, 104};

    if (selectedTowerIndex >= 0 && selectedTowerIndex < static_cast<int>(towers.size()) && towers[selectedTowerIndex]) {
        const MonsterTower& tower = *towers[selectedTowerIndex];
        const TowerInfo& info = towerInfo(tower.kind());
        const SDL_Color accent = elementColor(tower.element());

        drawElementalFrame(*renderer, portrait, SDL_Color{13, 20, 28, 238}, accent, false);
        renderer->fillCircle(portrait.x + portrait.w / 2, portrait.y + portrait.h / 2 + 16, 38, SDL_Color{0, 0, 0, 85});
        renderer->fillCircle(portrait.x + portrait.w / 2, portrait.y + portrait.h / 2 + 5, 42, withAlpha(accent, 72));
        const ShopSkinId activeSkin = equippedSkinForTowerKind(tower.kind());
        const OfficialAnimationSet& officialAnimation =
            resources.textureManager().officialAnimation(tower.kind(), tower.level());
        if (isOfficialPixelSkin(activeSkin) && officialAnimation.valid()) {
            drawOfficialAnimationTexture(
                *renderer,
                officialAnimation.staticFrame,
                Vec2{
                    static_cast<float>(portrait.x + portrait.w / 2),
                    static_cast<float>(portrait.y + portrait.h / 2)
                },
                84
            );
        } else if (SDL_Texture* texture = towerTexture(tower.kind())) {
            renderer->drawTexture(texture, SDL_Rect{portrait.x + 14, portrait.y + 8, 76, 76});
        } else {
            renderer->fillCircle(portrait.x + portrait.w / 2, portrait.y + portrait.h / 2, 28, accent);
        }

        drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y, textArea.w, 28}, info.name, accent, 3);
        char line[96]{};
        std::snprintf(line, sizeof(line), "%s  LV.%d", toString(tower.element()), tower.level());
        drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y + 38, textArea.w, 18}, line, rgb(235, 239, 244), 2);
        std::snprintf(line, sizeof(line), "%s  XP %d", towerRoleText(tower.kind()), tower.experience());
        drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y + 66, textArea.w, 18}, line, rgb(168, 184, 200), 1);

        char damage[24]{};
        char range[24]{};
        char cooldown[24]{};
        std::snprintf(damage, sizeof(damage), "%.0f", tower.getDamage());
        std::snprintf(range, sizeof(range), "%.0f", tower.range());
        std::snprintf(cooldown, sizeof(cooldown), "%.2fs", tower.getCooldown());
        drawMetricBox(*renderer, SDL_Rect{contentX, panel.y + 236, metricW, 54}, "DAMAGE", damage, accent);
        drawMetricBox(*renderer, SDL_Rect{contentX + metricW + metricGap, panel.y + 236, metricW, 54}, "RANGE", range, accent);
        drawMetricBox(*renderer, SDL_Rect{contentX + (metricW + metricGap) * 2, panel.y + 236, metricW, 54}, "COOLDOWN", cooldown, accent);

        const MapTerrain terrain = map.terrainAt(tower.gridCell());
        drawElementalFrame(
            *renderer,
            SDL_Rect{contentX, panel.y + 306, contentW, 60},
            SDL_Color{12, 18, 25, 224},
            accent,
            false
        );
        drawShadowedText(*renderer, contentX + 14, panel.y + 316, "CELL EFFECT", rgb(255, 230, 120), 1);
        drawFittedText(*renderer, SDL_Rect{contentX + 14, panel.y + 338, contentW - 28, 18}, terrainBonusText(terrain), rgb(220, 230, 238), 2);

        char upgradeLabel[48]{};
        if (tower.isMaxLevel()) {
            std::snprintf(upgradeLabel, sizeof(upgradeLabel), "MAX LEVEL");
        } else {
            std::snprintf(upgradeLabel, sizeof(upgradeLabel), "EVOLVE  %d G", tower.upgradeCost());
        }
        drawActionButton(*renderer, commandActionButtonRect(0), upgradeLabel, !tower.isMaxLevel() && player.money >= tower.upgradeCost(), accent);

        char sellLabel[48]{};
        std::snprintf(sellLabel, sizeof(sellLabel), "SELL  +%d G", sellValueForTower(tower));
        drawActionButton(*renderer, commandActionButtonRect(1), sellLabel, true, rgb(126, 190, 255));
        return;
    }

    if (selectedEnemyIndex >= 0 && selectedEnemyIndex < static_cast<int>(enemies.size())) {
        const Enemy& enemy = enemies[selectedEnemyIndex];
        const SDL_Color accent = elementColor(enemy.element());

        drawElementalFrame(*renderer, portrait, SDL_Color{13, 20, 28, 238}, accent, false);
        renderer->fillCircle(portrait.x + portrait.w / 2, portrait.y + portrait.h / 2 + 18, enemy.isBoss() ? 42 : 30, SDL_Color{0, 0, 0, 88});
        if (SDL_Texture* texture = enemy.isBoss() ? bossTexture(enemy.element()) : enemyTexture(enemy.element())) {
            renderer->drawTexture(texture, SDL_Rect{portrait.x + 10, portrait.y + 8, 84, 84});
        } else {
            renderer->fillCircle(portrait.x + portrait.w / 2, portrait.y + portrait.h / 2, enemy.isBoss() ? 34 : 24, accent);
        }

        drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y, textArea.w, 28}, enemy.isBoss() ? "BOSS" : "ENEMY", accent, 3);
        char line[96]{};
        std::snprintf(line, sizeof(line), "%s  %s", toString(enemy.element()), enemy.traitName());
        drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y + 38, textArea.w, 18}, line, rgb(235, 239, 244), 2);
        std::snprintf(line, sizeof(line), "REWARD %d G  LIFE -%d", enemy.reward(), enemy.lifeDamage());
        drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y + 66, textArea.w, 18}, line, rgb(168, 184, 200), 1);

        renderer->drawText(contentX, panel.y + 236, "HP", rgb(255, 230, 120), 2);
        char hpLine[48]{};
        std::snprintf(hpLine, sizeof(hpLine), "%.0f / %.0f", enemy.hp(), enemy.maxHp());
        drawFittedText(*renderer, SDL_Rect{contentX + 52, panel.y + 236, contentW - 52, 18}, hpLine, rgb(235, 239, 244), 2);
        const SDL_Color hpColor = enemy.hpRatio() > 0.35f ? rgb(92, 225, 112) : rgb(255, 104, 88);
        drawProgressBar(*renderer, SDL_Rect{contentX, panel.y + 266, contentW, 18}, enemy.hpRatio(), hpColor);

        char speed[24]{};
        char reward[24]{};
        char damage[24]{};
        std::snprintf(speed, sizeof(speed), "%.0f", enemy.speed());
        std::snprintf(reward, sizeof(reward), "%d G", enemy.reward());
        std::snprintf(damage, sizeof(damage), "%d", enemy.lifeDamage());
        drawMetricBox(*renderer, SDL_Rect{contentX, panel.y + 306, metricW, 54}, "SPEED", speed, accent);
        drawMetricBox(*renderer, SDL_Rect{contentX + metricW + metricGap, panel.y + 306, metricW, 54}, "REWARD", reward, accent);
        drawMetricBox(*renderer, SDL_Rect{contentX + (metricW + metricGap) * 2, panel.y + 306, metricW, 54}, "LIFE HIT", damage, accent);

        const bool canCapture = enemy.isCapturable() && player.captureBalls > 0;
        drawActionButton(*renderer, commandActionButtonRect(0), "CAPTURE BALL", canCapture, rgb(255, 230, 120));
        return;
    }

    GridPos obstacleCell{};
    bool hasObstacleFocus = false;
    if (screenState == ScreenState::Playing && hasHoveredCell && map.isInside(hoveredCell) && map.hasObstacle(hoveredCell)) {
        obstacleCell = hoveredCell;
        hasObstacleFocus = true;
    } else if (hasSelectedObstacleCell && map.isInside(selectedObstacleCell) && map.hasObstacle(selectedObstacleCell)) {
        obstacleCell = selectedObstacleCell;
        hasObstacleFocus = true;
    }

    if (hasObstacleFocus) {
        const MapObstacle obstacle = map.obstacleAt(obstacleCell);
        const int cost = map.obstacleRemoveCost(obstacleCell);
        const SDL_Color accent = obstacleColor(obstacle);

        drawElementalFrame(*renderer, portrait, SDL_Color{13, 20, 28, 238}, accent, false);
        renderer->fillCircle(portrait.x + portrait.w / 2, portrait.y + portrait.h / 2 + 20, 38, SDL_Color{0, 0, 0, 88});
        if (SDL_Texture* texture = obstacleTexture(obstacle)) {
            renderer->drawTexture(texture, SDL_Rect{portrait.x + 8, portrait.y + 2, 88, 88});
        } else {
            renderer->fillCircle(portrait.x + portrait.w / 2, portrait.y + portrait.h / 2, 28, accent);
        }

        drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y, textArea.w, 28}, mapObstacleName(obstacle), accent, 3);
        char line[96]{};
        std::snprintf(line, sizeof(line), "CLEAR COST  %d G", cost);
        drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y + 38, textArea.w, 18}, line, rgb(235, 239, 244), 2);
        std::snprintf(line, sizeof(line), "CELL %d,%d  CLEAR TO BUILD", obstacleCell.x + 1, obstacleCell.y + 1);
        drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y + 66, textArea.w, 18}, line, rgb(255, 158, 126), 1);

        char costValue[24]{};
        char goldValue[24]{};
        std::snprintf(costValue, sizeof(costValue), "%d G", cost);
        std::snprintf(goldValue, sizeof(goldValue), "%d G", player.money);
        drawMetricBox(*renderer, SDL_Rect{contentX, panel.y + 236, metricW, 54}, "REMOVE", costValue, accent);
        drawMetricBox(*renderer, SDL_Rect{contentX + metricW + metricGap, panel.y + 236, metricW, 54}, "GOLD", goldValue, rgb(255, 230, 120));
        drawMetricBox(*renderer, SDL_Rect{contentX + (metricW + metricGap) * 2, panel.y + 236, metricW, 54}, "TILE", mapTerrainName(map.terrainAt(obstacleCell)), accent);

        drawElementalFrame(
            *renderer,
            SDL_Rect{contentX, panel.y + 306, contentW, 60},
            SDL_Color{12, 18, 25, 224},
            accent,
            false
        );
        drawShadowedText(*renderer, contentX + 14, panel.y + 316, "BUILD AREA", rgb(255, 230, 120), 1);
        drawFittedText(*renderer, SDL_Rect{contentX + 14, panel.y + 338, contentW - 28, 18}, "REMOVE OBSTACLE TO DEPLOY MONSTER", rgb(220, 230, 238), 2);

        char clearLabel[48]{};
        std::snprintf(clearLabel, sizeof(clearLabel), "CLEAR  %d G", cost);
        drawActionButton(*renderer, commandActionButtonRect(0), clearLabel, player.money >= cost, rgb(255, 230, 120));
        return;
    }

    const TowerInfo& selectedInfo = towerInfo(selectedBuild);
    const SDL_Color selectedAccent = elementColor(selectedInfo.element);
    drawElementalFrame(*renderer, portrait, SDL_Color{13, 20, 28, 238}, selectedAccent, false);
    renderer->fillCircle(portrait.x + portrait.w / 2, portrait.y + portrait.h / 2 + 10, 42, withAlpha(selectedAccent, 66));
    const ShopSkinId selectedSkin = equippedSkinForTowerKind(selectedBuild);
    const OfficialAnimationSet& selectedAnimation =
        resources.textureManager().officialAnimation(selectedBuild, 1);
    if (isOfficialPixelSkin(selectedSkin) && selectedAnimation.valid()) {
        drawOfficialAnimationTexture(
            *renderer,
            selectedAnimation.staticFrame,
            Vec2{
                static_cast<float>(portrait.x + portrait.w / 2),
                static_cast<float>(portrait.y + portrait.h / 2)
            },
            84
        );
    } else if (SDL_Texture* texture = towerTexture(selectedBuild)) {
        if (selectedBuild == TowerKind::Agate) {
            drawTextureFitted(*renderer, texture, SDL_Rect{portrait.x + 6, portrait.y + 17, 92, 64});
        } else {
            renderer->drawTexture(texture, SDL_Rect{portrait.x + 14, portrait.y + 8, 76, 76});
        }
    } else {
        renderer->fillCircle(portrait.x + portrait.w / 2, portrait.y + portrait.h / 2, 28, selectedAccent);
    }

    drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y, textArea.w, 28}, selectedInfo.name, selectedAccent, 3);
    char line[96]{};
    if (selectedBuild == TowerKind::Agate) {
        std::snprintf(line, sizeof(line), "ONE USE  %d G", selectedInfo.cost);
    } else {
        std::snprintf(line, sizeof(line), "%s  %d G", toString(selectedInfo.element), selectedInfo.cost);
    }
    drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y + 38, textArea.w, 18}, line, rgb(235, 239, 244), 2);
    drawFittedText(*renderer, SDL_Rect{textArea.x, textArea.y + 66, textArea.w, 18}, towerRoleText(selectedBuild), rgb(168, 184, 200), 1);

    if (screenState == ScreenState::Playing && hasHoveredCell && map.isInside(hoveredCell)) {
        const SDL_Rect scan{contentX, panel.y + 236, contentW, 130};
        drawElementalFrame(*renderer, scan, SDL_Color{12, 18, 25, 224}, selectedAccent, false);

        char cellLine[48]{};
        std::snprintf(cellLine, sizeof(cellLine), "CELL %d,%d", hoveredCell.x + 1, hoveredCell.y + 1);
        drawShadowedText(*renderer, scan.x + 14, scan.y + 14, cellLine, rgb(255, 230, 120), 2);

        if (selectedBuild == TowerKind::Agate) {
            if (!map.isPath(hoveredCell)) {
                drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 52, scan.w - 28, 18}, "AGATE REQUIRES ENEMY ROUTE", rgb(255, 132, 112), 2);
                drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 86, scan.w - 28, 18}, "SELECT A ROAD CELL", rgb(190, 205, 220), 2);
            } else if (agateRush.active()) {
                drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 52, scan.w - 28, 18}, "AGATE RUSH ALREADY ACTIVE", rgb(255, 230, 120), 2);
                drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 86, scan.w - 28, 18}, "WAIT FOR IT TO FINISH", rgb(190, 205, 220), 2);
            } else if (!std::any_of(enemies.begin(), enemies.end(), [](const Enemy& enemy) { return enemy.isAlive(); })) {
                drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 52, scan.w - 28, 18}, "NO ENEMIES TO SWEEP", rgb(255, 230, 120), 2);
                drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 86, scan.w - 28, 18}, "WAIT FOR THE WAVE", rgb(190, 205, 220), 2);
            } else {
                drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 52, scan.w - 28, 18}, "ROAD READY - EXIT TO SPAWN", rgb(112, 245, 154), 2);
                drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 86, scan.w - 28, 18}, "30% MAX HP / KNOCKBACK 2", rgb(126, 218, 255), 2);
            }
        } else if (map.hasObstacle(hoveredCell)) {
            char obstacleLine[64]{};
            std::snprintf(
                obstacleLine,
                sizeof(obstacleLine),
                "%s  CLEAR %d G",
                mapObstacleName(map.obstacleAt(hoveredCell)),
                map.obstacleRemoveCost(hoveredCell)
            );
            drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 52, scan.w - 28, 18}, obstacleLine, rgb(235, 239, 244), 2);
            drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 86, scan.w - 28, 18}, "CLEAR TO BUILD", rgb(255, 132, 112), 2);
        } else if (map.isPath(hoveredCell)) {
            drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 52, scan.w - 28, 18}, "ENEMY ROUTE - NO BUILD", rgb(255, 132, 112), 2);
        } else {
            const MapTerrain terrain = map.terrainAt(hoveredCell);
            drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 52, scan.w - 28, 18}, mapTerrainName(terrain), rgb(235, 239, 244), 2);
            drawFittedText(*renderer, SDL_Rect{scan.x + 14, scan.y + 86, scan.w - 28, 18}, terrainBonusText(terrain), canBuildAt(hoveredCell) ? rgb(112, 245, 154) : rgb(255, 132, 112), 2);
        }
    } else {
        const SDL_Rect mapInfo{contentX, panel.y + 236, contentW, 130};
        drawElementalFrame(*renderer, mapInfo, SDL_Color{12, 18, 25, 224}, selectedAccent, false);
        if (selectedBuild == TowerKind::Agate) {
            drawShadowedText(*renderer, mapInfo.x + 14, mapInfo.y + 14, "AGATE RUSH", rgb(126, 218, 255), 2);
            drawFittedText(*renderer, SDL_Rect{mapInfo.x + 14, mapInfo.y + 52, mapInfo.w - 28, 18}, "PLACE ON ROAD / STARTS AT EXIT", rgb(235, 239, 244), 2);
            drawFittedText(*renderer, SDL_Rect{mapInfo.x + 14, mapInfo.y + 84, mapInfo.w - 28, 18}, "SWEEPS BACK TO ENEMY SPAWN", rgb(168, 215, 240), 2);
        } else {
            drawShadowedText(*renderer, mapInfo.x + 14, mapInfo.y + 14, "MAP RULE", rgb(255, 230, 120), 2);
            drawFittedText(*renderer, SDL_Rect{mapInfo.x + 14, mapInfo.y + 52, mapInfo.w - 28, 18}, map.ruleLine1(), rgb(235, 239, 244), 2);
            drawFittedText(*renderer, SDL_Rect{mapInfo.x + 14, mapInfo.y + 84, mapInfo.w - 28, 18}, map.featureLine(), rgb(168, 184, 200), 1);
        }
    }
}

void Game::drawHud() {
    const SDL_Rect top{8, 7, WindowWidth - 16, 92};
    drawElementalFrame(*renderer, top, SDL_Color{9, 15, 22, 250}, rgb(255, 214, 92), false);
    renderer->fillRect(SDL_Rect{468, 18, 2, 68}, SDL_Color{214, 174, 82, 110});

    drawShadowedText(*renderer, 38, 18, "ELEMENTAL MONSTER TD", rgb(245, 238, 210), 3);

    char mapLine[96]{};
    std::snprintf(mapLine, sizeof(mapLine), "%s  %s", map.name(), difficultyName(selectedDifficulty));
    drawFittedText(*renderer, SDL_Rect{40, 60, 420, 16}, mapLine, rgb(166, 186, 202), 1);

    char value[32]{};
    std::snprintf(value, sizeof(value), "%d", player.money);
    drawStatusChip(*renderer, uiAssets.iconCoin, SDL_Rect{488, 22, 116, 48}, "GOLD", value, rgb(255, 210, 80));
    std::snprintf(value, sizeof(value), "%d", player.lives);
    drawStatusChip(*renderer, uiAssets.iconHeart, SDL_Rect{616, 22, 116, 48}, "LIFE", value, rgb(255, 92, 104));
    std::snprintf(value, sizeof(value), "%d", player.captureBalls);
    drawStatusChip(*renderer, uiAssets.iconCaptureBall, SDL_Rect{744, 22, 116, 48}, "BALL", value, rgb(126, 215, 255));

    char waveText[48]{};
    if (isEndlessMode) {
        std::snprintf(waveText, sizeof(waveText), "%d  ENDLESS", waves.currentWave());
    } else {
        std::snprintf(waveText, sizeof(waveText), "%d/%d", waves.currentWave(), waves.maxWaves());
    }
    drawStatusChip(*renderer, uiAssets.iconWave, SDL_Rect{872, 22, 142, 48}, "WAVE", waveText, rgb(255, 230, 120));

    const SDL_Rect notice{1028, 22, 220, 48};
    drawElementalFrame(*renderer, notice, SDL_Color{20, 29, 39, 242}, rgb(255, 214, 92), false);
    const char* noticeText = messageTimer > 0.0f ? message : "READY";
    drawCenteredFittedText(
        *renderer,
        SDL_Rect{notice.x + 16, notice.y + 14, notice.w - 32, 18},
        noticeText,
        messageTimer > 0.0f ? rgb(255, 230, 120) : rgb(168, 184, 200),
        2
    );

    if (const Enemy* boss = findBossEnemy()) {
        char bossLine[96]{};
        std::snprintf(
            bossLine,
            sizeof(bossLine),
            "BOSS %s",
            toString(boss->element())
        );
        drawFittedText(*renderer, SDL_Rect{488, 78, 120, 16}, bossLine, rgb(255, 230, 120), 1);
        drawProgressBar(*renderer, SDL_Rect{612, 80, 636, 12}, boss->hpRatio(), rgb(255, 92, 82));
    } else if (messageTimer <= 0.0f && !waves.isSpawning() && (isEndlessMode || waves.currentWave() < waves.maxWaves())) {
        char nextWave[96]{};
        if (enemies.empty()) {
            const int seconds = std::max(0, static_cast<int>(std::ceil(waves.nextWaveTimer())));
            std::snprintf(nextWave, sizeof(nextWave), "%s WAVE %d IN %d", waves.nextWaveIsBoss() ? "BOSS" : "NEXT", waves.nextWaveNumber(), seconds);
        } else {
            std::snprintf(nextWave, sizeof(nextWave), "NEXT WAVE %d READY", waves.nextWaveNumber());
        }
        drawFittedText(*renderer, SDL_Rect{488, 80, 760, 16}, nextWave, rgb(255, 230, 120), 1);
    }
}

void Game::drawBuildBar() {
    const SDL_Rect first = buildCardRect(1);
    const SDL_Rect last = buildCardRect(5);
    const SDL_Rect tray{
        first.x - 12,
        first.y - 10,
        last.x + last.w - first.x + 24,
        first.h + 16
    };
    drawElementalFrame(*renderer, tray, SDL_Color{10, 17, 24, 246}, rgb(255, 214, 92), false);
    drawTitlePlate(
        *renderer,
        SDL_Rect{tray.x + tray.w / 2 - 120, tray.y - 34, 240, 38},
        "MONSTER DECK",
        rgb(255, 214, 92),
        2
    );

    for (int slot = 1; slot <= 5; ++slot) {
        const TowerKind kind = towerKindFromSlot(slot);
        const TowerInfo& info = towerInfo(kind);
        const SDL_Color element = elementColor(info.element);
        const SDL_Rect card = buildCardRect(slot);
        const bool selected = selectedBuild == kind;
        const bool canAfford = player.money >= info.cost;

        drawElementalFrame(
            *renderer,
            card,
            selected ? SDL_Color{34, 47, 61, 246} : SDL_Color{18, 27, 37, 238},
            selected ? rgb(255, 232, 126) : withAlpha(element, 150),
            false
        );

        if (selected) {
            renderer->drawRect(SDL_Rect{card.x - 3, card.y - 3, card.w + 6, card.h + 6}, withAlpha(element, 160));
        }

        const SDL_Rect keyBadge{card.x + 7, card.y + 8, 20, 20};
        renderer->fillRect(keyBadge, selected ? rgb(255, 230, 120) : SDL_Color{255, 255, 255, 35});
        renderer->drawRect(keyBadge, SDL_Color{0, 0, 0, 150});
        char keyText[4]{};
        std::snprintf(keyText, sizeof(keyText), "%d", slot);
        renderer->drawText(keyBadge.x + 5, keyBadge.y + 2, keyText, selected ? rgb(20, 24, 28) : rgb(230, 235, 240), 2);

        const ShopSkinId activeSkin = equippedSkinForTowerKind(kind);
        const OfficialAnimationSet& officialAnimation =
            resources.textureManager().officialAnimation(kind, 1);
        if (isOfficialPixelSkin(activeSkin) && officialAnimation.valid()) {
            renderer->fillCircle(card.x + 45, card.y + 42, 24, withAlpha(element, 54));
            drawOfficialAnimationTexture(
                *renderer,
                officialAnimation.staticFrame,
                Vec2{static_cast<float>(card.x + 46), static_cast<float>(card.y + 39)} + officialBuildBarPreviewOffset(kind),
                officialBuildBarPreviewSize(kind)
            );
        } else if (SDL_Texture* texture = towerTexture(kind)) {
            renderer->fillCircle(card.x + 45, card.y + 42, 24, withAlpha(element, 54));
            if (kind == TowerKind::Agate) {
                drawTextureFitted(*renderer, texture, SDL_Rect{card.x + 17, card.y + 14, 58, 48});
            } else {
                renderer->drawTexture(texture, SDL_Rect{card.x + 22, card.y + 14, 48, 48});
            }
        } else {
            renderer->fillCircle(card.x + 46, card.y + 40, 21, element);
        }

        drawFittedText(*renderer, SDL_Rect{card.x + 74, card.y + 12, card.w - 82, 16}, info.name, withAlpha(element, 255), 2);
        char costText[24]{};
        std::snprintf(costText, sizeof(costText), "%d G", info.cost);
        drawFittedText(*renderer, SDL_Rect{card.x + 74, card.y + 38, card.w - 82, 16}, costText, canAfford ? rgb(255, 230, 120) : rgb(190, 104, 104), 2);

        if (!canAfford) {
            renderer->fillRect(card, SDL_Color{0, 0, 0, 96});
            drawCenteredShadowedText(*renderer, card.x + card.w / 2, card.y + 25, "LOCKED", rgb(230, 210, 210), 2);
        }
    }
}

void Game::drawWavePreviewPanel() {
    if (screenState != ScreenState::Playing || (!isEndlessMode && waves.currentWave() >= waves.maxWaves()) || waves.isSpawning()) {
        return;
    }

    const WaveManager::WavePreview preview = waves.previewNextWave();
    const SDL_Rect panel{kCommandPanelX + 36, kCommandPanelY + 484, kCommandPanelW - 72, 104};
    drawElementalFrame(
        *renderer,
        panel,
        SDL_Color{14, 22, 30, 236},
        preview.bossWave ? rgb(255, 230, 120) : rgb(106, 194, 255),
        false
    );

    if (uiAssets.iconWave) {
        renderer->drawTexture(uiAssets.iconWave, SDL_Rect{panel.x + 16, panel.y + 21, 58, 58});
    }

    char line[128]{};
    if (isEndlessMode) {
        std::snprintf(line, sizeof(line), "NEXT WAVE %d (ENDLESS)", preview.waveNumber);
    } else {
        std::snprintf(line, sizeof(line), "NEXT WAVE %d/%d", preview.waveNumber, waves.maxWaves());
    }
    drawFittedText(*renderer, SDL_Rect{panel.x + 90, panel.y + 20, panel.w - 108, 18}, line, rgb(255, 230, 120), 2);

    std::snprintf(line, sizeof(line), "COUNT:%d   TYPE:%s %s", preview.enemyCount, toString(preview.primaryElement), toString(preview.secondaryElement));
    drawFittedText(*renderer, SDL_Rect{panel.x + 90, panel.y + 48, panel.w - 108, 16}, line, rgb(220, 226, 234), 1);

    if (preview.bossWave) {
        drawFittedText(*renderer, SDL_Rect{panel.x + 90, panel.y + 72, panel.w - 108, 16}, "BOSS  RESISTS BALLS", rgb(255, 132, 112), 1);
    } else {
        std::snprintf(line, sizeof(line), "SPAWN:%.2FS   N STARTS EARLY", preview.spawnInterval);
        drawFittedText(*renderer, SDL_Rect{panel.x + 90, panel.y + 72, panel.w - 108, 16}, line, rgb(191, 202, 215), 1);
    }
}

void Game::drawWaveCountdown() {
    if (screenState != ScreenState::Playing || waves.isSpawning() || (!isEndlessMode && waves.currentWave() >= waves.maxWaves())) {
        return;
    }
    if (missionCompleteTimer > 0.0f) {
        return;
    }

    if (!enemies.empty() && waves.nextWaveTimer() > 0.0f) {
        return;
    }

    const int nextWave = waves.nextWaveNumber();
    const bool bossWave = waves.nextWaveIsBoss();
    const SDL_Rect box{WindowWidth / 2 - 250, 142, 500, 126};

    if (bossWave && uiAssets.bossWarningBanner) {
        const SDL_Rect banner{92, 150, 610, 128};
        renderer->fillRect(SDL_Rect{banner.x + 6, banner.y + 7, banner.w, banner.h}, SDL_Color{0, 0, 0, 135});
        renderer->drawTexture(uiAssets.bossWarningBanner, banner);

        char countdown[64]{};
        if (enemies.empty()) {
            const int seconds = std::max(0, static_cast<int>(std::ceil(waves.nextWaveTimer())));
            std::snprintf(countdown, sizeof(countdown), "WAVE %d STARTS IN %d", nextWave, seconds);
        } else {
            std::snprintf(countdown, sizeof(countdown), "PRESS N TO STACK");
        }
        drawCenteredOutlinedText(*renderer, banner.x + banner.w / 2, banner.y + 86, countdown, rgb(255, 255, 255), 2);
        return;
    }

    drawOrnatePanel(*renderer, uiAssets.fantasyPanelFrame, box, SDL_Color{11, 18, 26, 246}, 56, 14);

    char title[64]{};
    std::snprintf(title, sizeof(title), bossWave ? "BOSS WAVE %d" : "WAVE %d", nextWave);
    drawTitlePlate(
        *renderer,
        SDL_Rect{box.x + 82, box.y + 16, box.w - 164, 48},
        title,
        bossWave ? rgb(255, 214, 92) : rgb(106, 194, 255),
        3
    );

    char countdown[64]{};
    if (enemies.empty()) {
        const int seconds = std::max(0, static_cast<int>(std::ceil(waves.nextWaveTimer())));
        std::snprintf(countdown, sizeof(countdown), "STARTS IN %d", seconds);
    } else {
        std::snprintf(countdown, sizeof(countdown), "PRESS N TO STACK");
    }
    drawCenteredShadowedText(*renderer, WindowWidth / 2, box.y + 84, countdown, rgb(235, 239, 244), 3);
}

