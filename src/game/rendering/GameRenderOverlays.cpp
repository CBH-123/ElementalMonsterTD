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
void Game::drawPauseOverlay() {
    renderer->fillRect(SDL_Rect{0, 0, WindowWidth, WindowHeight}, SDL_Color{8, 12, 16, 170});

    const SDL_Rect panel{WindowWidth / 2 - 350, 120, 700, 610};
    drawOrnatePanel(*renderer, uiAssets.fantasyPanelFrame, panel, SDL_Color{12, 19, 27, 248}, 84, 18);
    drawTitlePlate(
        *renderer,
        SDL_Rect{WindowWidth / 2 - 180, panel.y + 30, 360, 62},
        "PAUSED",
        rgb(255, 214, 92),
        4
    );
    drawCenteredShadowedText(*renderer, WindowWidth / 2, panel.y + 108, "P OR ESC RESUME   M MENU", rgb(190, 205, 220), 2);

    const char* labels[5] = {"RESUME", "RESTART", "HELP", "SETTINGS", "MAIN MENU"};
    const SDL_Color accents[5] = {
        rgb(104, 220, 132),
        rgb(255, 184, 88),
        rgb(106, 194, 255),
        rgb(255, 226, 92),
        rgb(224, 104, 104)
    };

    for (int i = 0; i < 5; ++i) {
        drawCodeButton(*renderer, pauseButtonRect(i), labels[i], accents[i]);
    }
}

void Game::drawSettingsOverlay() {
    renderer->fillRect(SDL_Rect{0, 0, WindowWidth, WindowHeight}, SDL_Color{8, 12, 16, 188});

    const SDL_Rect panel{WindowWidth / 2 - 350, 140, 700, 520};
    drawOrnatePanel(*renderer, uiAssets.fantasyPanelFrame, panel, SDL_Color{12, 19, 27, 248}, 84, 18);
    drawTitlePlate(
        *renderer,
        SDL_Rect{WindowWidth / 2 - 200, panel.y + 32, 400, 62},
        "SETTINGS",
        rgb(106, 194, 255),
        4
    );
    drawCenteredShadowedText(*renderer, WindowWidth / 2, panel.y + 112, "M SOUND   F FULLSCREEN   ESC BACK", rgb(190, 205, 220), 2);

    const struct SliderInfo {
        const char* title;
        float value;
        bool disabled;
        SDL_Color accent;
    } sliders[3] = {
        {"SOUND", audio.isMuted() ? 0.0f : std::max(audio.musicVolume(), audio.soundVolume()), audio.isMuted(), rgb(255, 214, 92)},
        {"MUSIC", audio.musicVolume(), audio.isMuted() || audio.musicVolume() <= 0.001f, rgb(106, 194, 255)},
        {"SFX", audio.soundVolume(), audio.isMuted() || audio.soundVolume() <= 0.001f, rgb(104, 220, 132)}
    };

    for (int i = 0; i < 3; ++i) {
        const SDL_Rect sliderRect = settingsSliderRect(i);
        const SDL_Rect iconRect = settingsSliderIconRect(i);
        const SDL_Rect trackRect = settingsSliderTrackRect(i);
        const SDL_Rect valueRect = settingsSliderValueRect(i);
        const SDL_Color accent = sliders[i].accent;
        const float value = std::clamp(sliders[i].value, 0.0f, 1.0f);
        const int trackFill = std::max(0, static_cast<int>(std::round(static_cast<float>(trackRect.w - 4) * value)));
        const int knobX = std::clamp(trackRect.x + 2 + trackFill, trackRect.x + 10, trackRect.x + trackRect.w - 10);

        drawCodeButton(*renderer, sliderRect, "", accent);
        renderer->fillCircle(iconRect.x + iconRect.w / 2, iconRect.y + iconRect.h / 2, 19, withAlpha(accent, 38));
        if (uiAssets.iconVolume) {
            renderer->drawTexture(uiAssets.iconVolume, iconRect);
        }
        if (sliders[i].disabled) {
            drawDisabledIconOverlay(*renderer, iconRect);
        }

        drawShadowedText(*renderer, sliderRect.x + 58, sliderRect.y + 11, sliders[i].title, rgb(235, 239, 244), 2);
        if (i == 0) {
            drawShadowedText(*renderer, sliderRect.x + 58, sliderRect.y + 24, audio.isMuted() ? "MUTED" : "MASTER", rgb(170, 185, 200), 1);
        }

        renderer->fillRect(trackRect, SDL_Color{18, 28, 40, 230});
        renderer->drawRect(trackRect, SDL_Color{88, 116, 144, 255});
        renderer->fillRect(SDL_Rect{trackRect.x + 2, trackRect.y + 2, trackFill, trackRect.h - 4}, SDL_Color{accent.r, accent.g, accent.b, 220});
        renderer->fillCircle(knobX, trackRect.y + trackRect.h / 2, 10, SDL_Color{235, 239, 244, 255});
        renderer->drawCircle(knobX, trackRect.y + trackRect.h / 2, 10, SDL_Color{12, 19, 27, 255});

        char valueText[16]{};
        std::snprintf(valueText, sizeof(valueText), "%d%%", static_cast<int>(std::round(value * 100.0f)));
        drawCenteredFittedText(*renderer, valueRect, valueText, rgb(235, 239, 244), 2);
    }

    const char* labels[2] = {
        fullscreen ? "FULL ON" : "FULL OFF",
        "BACK"
    };
    SDL_Texture* icons[2] = {
        uiAssets.iconFullscreen,
        uiAssets.buttonBack
    };

    for (int i = 0; i < 2; ++i) {
        const SDL_Rect rect = settingsButtonRect(i);
        const SDL_Color accent = i == 0
            ? rgb(106, 194, 255)
            : rgb(224, 184, 96);
        drawCodeButton(*renderer, rect, "", accent);
        if (icons[i]) {
            renderer->fillCircle(rect.x + 52, rect.y + rect.h / 2, 19, withAlpha(accent, 38));
            renderer->drawTexture(icons[i], SDL_Rect{rect.x + 36, rect.y + 7, 32, 32});
        }
        const SDL_Rect labelRect = SDL_Rect{rect.x + 82, rect.y + 10, rect.w - 96, rect.h - 20};
        drawCenteredFittedText(*renderer, labelRect, labels[i], rgb(235, 239, 244), 3);
    }
}

void Game::drawHelpOverlay() {
    renderer->fillRect(SDL_Rect{0, 0, WindowWidth, WindowHeight}, SDL_Color{8, 12, 16, 188});

    const SDL_Rect panel{WindowWidth / 2 - 450, 44, 900, 700};
    drawOrnatePanel(*renderer, uiAssets.fantasyPanelFrame, panel, SDL_Color{12, 19, 27, 248}, 88, 18);
    drawTitlePlate(
        *renderer,
        SDL_Rect{WindowWidth / 2 - 160, panel.y + 24, 320, 58},
        "HELP",
        rgb(106, 194, 255),
        4
    );

    const int left = panel.x + 78;
    const int right = panel.x + 500;
    const int top = panel.y + 120;

    drawElementalFrame(*renderer, SDL_Rect{left - 20, top - 16, 370, 142}, SDL_Color{13, 20, 28, 226}, rgb(255, 184, 88), false);
    drawElementalFrame(*renderer, SDL_Rect{right - 20, top - 16, 342, 170}, SDL_Color{13, 20, 28, 226}, rgb(106, 194, 255), false);

    renderer->drawText(left, top, "GOAL", rgb(255, 230, 120), 2);
    renderer->drawText(left, top + 30, "DEFEND 10 WAVES", rgb(220, 226, 234), 2);
    renderer->drawText(left, top + 58, "DEFEAT BOSSES", rgb(220, 226, 234), 2);
    renderer->drawText(left, top + 86, "BOSS WAVES 5 AND 10", rgb(220, 226, 234), 2);

    renderer->drawText(right, top, "ELEMENTS", rgb(255, 230, 120), 2);
    renderer->drawText(right, top + 30, "FIRE FAST", rgb(230, 130, 120), 2);
    renderer->drawText(right, top + 58, "WATER TANK", rgb(90, 185, 255), 2);
    renderer->drawText(right, top + 86, "GRASS REGEN", rgb(100, 210, 128), 2);
    renderer->drawText(right, top + 114, "ELEC DODGE", rgb(255, 230, 120), 2);

    const int mid = top + 158;
    drawElementalFrame(*renderer, SDL_Rect{left - 20, mid - 16, 370, 170}, SDL_Color{13, 20, 28, 226}, rgb(104, 220, 132), false);
    drawElementalFrame(*renderer, SDL_Rect{right - 20, mid - 16, 342, 170}, SDL_Color{13, 20, 28, 226}, rgb(255, 226, 92), false);
    renderer->drawText(left, mid, "CONTROLS", rgb(255, 230, 120), 2);
    renderer->drawText(left, mid + 30, "1-5 BUILD", rgb(220, 226, 234), 2);
    renderer->drawText(left, mid + 58, "LEFT CLICK BUILD SELECT", rgb(220, 226, 234), 2);
    renderer->drawText(left, mid + 86, "RIGHT CLICK CANCEL", rgb(220, 226, 234), 2);
    renderer->drawText(left, mid + 114, "C CAPTURE LOW HP", rgb(220, 226, 234), 2);

    renderer->drawText(right, mid, "MORE KEYS", rgb(255, 230, 120), 2);
    renderer->drawText(right, mid + 30, "E EVOLVE TO LV3", rgb(220, 226, 234), 2);
    renderer->drawText(right, mid + 58, "N NEXT WAVE", rgb(220, 226, 234), 2);
    renderer->drawText(right, mid + 86, "P ESC PAUSE", rgb(220, 226, 234), 2);
    renderer->drawText(right, mid + 114, "X SELL  M SOUND", rgb(220, 226, 234), 2);

    const int bottom = top + 322;
    drawElementalFrame(*renderer, SDL_Rect{left - 20, bottom - 16, 370, 120}, SDL_Color{13, 20, 28, 226}, rgb(255, 184, 88), false);
    drawElementalFrame(*renderer, SDL_Rect{right - 20, bottom - 16, 342, 148}, SDL_Color{13, 20, 28, 226}, rgb(106, 194, 255), false);
    renderer->drawText(left, bottom, "SCORE", rgb(255, 230, 120), 2);
    renderer->drawText(left, bottom + 30, "MONEY MAX 2500", rgb(220, 226, 234), 2);
    renderer->drawText(left, bottom + 58, "TOWER COST 160", rgb(220, 226, 234), 2);

    renderer->drawText(right, bottom, "DIFFICULTY", rgb(255, 230, 120), 2);
    renderer->drawText(right, bottom + 30, "EASY SAFE START", rgb(220, 226, 234), 2);
    renderer->drawText(right, bottom + 58, "HARD MORE ENEMIES", rgb(220, 226, 234), 2);
    renderer->drawText(right, bottom + 86, "S SETTINGS", rgb(220, 226, 234), 2);

    drawCodeButton(*renderer, helpBackButtonRect(), "BACK", rgb(106, 194, 255));
}

void Game::drawTutorialPanel() {
    if (!isTutorialMode || screenState != ScreenState::Playing) {
        return;
    }

    const SDL_Rect panel{44, 116, 326, 132};
    drawElementalFrame(*renderer, panel, SDL_Color{12, 19, 27, 232}, rgb(104, 220, 132), false);
    drawShadowedText(*renderer, panel.x + 16, panel.y + 14, "TUTORIAL", rgb(255, 230, 120), 2);

    const int wave = waves.currentWave();
    if (wave <= 0) {
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 48, panel.w - 32, 18}, "BUILD PYRO OR AQUA NEAR PATH", rgb(235, 239, 244), 2);
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 78, panel.w - 32, 18}, "CLEAR ROCKS WHEN YOU NEED SPACE", rgb(190, 205, 220), 1);
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 100, panel.w - 32, 18}, "PRESS N TO START EARLY", rgb(190, 205, 220), 1);
    } else if (wave == 1) {
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 48, panel.w - 32, 18}, "SELECT A TOWER AND PRESS E", rgb(235, 239, 244), 2);
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 78, panel.w - 32, 18}, "UPGRADES UNLOCK STRONG EFFECTS", rgb(190, 205, 220), 1);
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 100, panel.w - 32, 18}, "TRY WATER SLOW OR GRASS POISON", rgb(190, 205, 220), 1);
    } else if (wave == 2) {
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 48, panel.w - 32, 18}, "LOW HP ENEMIES CAN BE CAUGHT", rgb(235, 239, 244), 2);
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 78, panel.w - 32, 18}, "SELECT ENEMY THEN PRESS C", rgb(190, 205, 220), 1);
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 100, panel.w - 32, 18}, "G CODEX SHOWS ELEMENT RULES", rgb(190, 205, 220), 1);
    } else {
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 48, panel.w - 32, 18}, "FINAL TRAINING WAVE", rgb(235, 239, 244), 2);
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 78, panel.w - 32, 18}, "USE AGATE ON THE ROAD IF NEEDED", rgb(190, 205, 220), 1);
        drawFittedText(*renderer, SDL_Rect{panel.x + 16, panel.y + 100, panel.w - 32, 18}, "RETURN TO MENU AFTER CLEAR", rgb(190, 205, 220), 1);
    }
}

void Game::drawCodexOverlay() {
    renderer->fillRect(SDL_Rect{0, 0, WindowWidth, WindowHeight}, SDL_Color{8, 12, 16, 190});

    const SDL_Rect panel{86, 62, WindowWidth - 172, WindowHeight - 112};
    drawOrnatePanel(*renderer, uiAssets.fantasyPanelFrame, panel, SDL_Color{12, 19, 27, 248}, 88, 18);
    drawTitlePlate(
        *renderer,
        SDL_Rect{WindowWidth / 2 - 170, panel.y + 22, 340, 58},
        "CODEX",
        rgb(255, 214, 92),
        4
    );

    const char* tabLabels[3] = {"TOWERS", "MONSTERS", "ELEMENTS"};
    const SDL_Color tabAccents[3] = {
        rgb(104, 220, 132),
        rgb(106, 194, 255),
        rgb(255, 214, 92)
    };
    for (int i = 0; i < 3; ++i) {
        const SDL_Rect tab = codexTabButtonRect(i);
        drawCodeButton(*renderer, tab, tabLabels[i], i == codexTab ? tabAccents[i] : rgb(120, 138, 154));
    }

    const SDL_Rect content{panel.x + 64, panel.y + 142, panel.w - 128, 456};
    drawElementalFrame(*renderer, content, SDL_Color{13, 20, 28, 226}, tabAccents[std::clamp(codexTab, 0, 2)], false);

    if (codexTab == 0) {
        const TowerKind kinds[5] = {
            TowerKind::Fire,
            TowerKind::Water,
            TowerKind::Grass,
            TowerKind::Electric,
            TowerKind::Agate
        };
        for (int i = 0; i < 5; ++i) {
            const TowerInfo& info = towerInfo(kinds[i]);
            const SDL_Color accent = elementColor(info.element);
            const int col = i % 2;
            const int row = i / 2;
            const SDL_Rect card{content.x + 28 + col * 470, content.y + 28 + row * 148, 430, 118};
            drawElementalFrame(*renderer, card, SDL_Color{16, 24, 34, 238}, accent, false);
            if (SDL_Texture* texture = towerTexture(kinds[i])) {
                renderer->fillCircle(card.x + 62, card.y + 64, 36, withAlpha(accent, 52));
                if (kinds[i] == TowerKind::Agate) {
                    drawTextureFitted(*renderer, texture, SDL_Rect{card.x + 24, card.y + 28, 76, 64});
                } else {
                    renderer->drawTexture(texture, SDL_Rect{card.x + 30, card.y + 22, 72, 72});
                }
            }
            drawShadowedText(*renderer, card.x + 124, card.y + 18, info.name, accent, 3);
            char line[96]{};
            std::snprintf(line, sizeof(line), "%s  COST %d  DMG %.0f", toString(info.element), info.cost, info.damage);
            drawFittedText(*renderer, SDL_Rect{card.x + 124, card.y + 52, card.w - 142, 18}, line, rgb(235, 239, 244), 2);
            drawFittedText(*renderer, SDL_Rect{card.x + 124, card.y + 82, card.w - 142, 18}, towerSpecialText(kinds[i]), rgb(190, 205, 220), 1);
        }
    } else if (codexTab == 1) {
        const Element elements[4] = {Element::Fire, Element::Water, Element::Grass, Element::Electric};
        const EnemyTrait traits[4] = {EnemyTrait::Fast, EnemyTrait::Tank, EnemyTrait::Regen, EnemyTrait::Dodge};
        const char* names[4] = {"FIRE ENEMY", "WATER ENEMY", "GRASS ENEMY", "ELECTRIC ENEMY"};
        for (int i = 0; i < 4; ++i) {
            const SDL_Color accent = elementColor(elements[i]);
            const int col = i % 2;
            const int row = i / 2;
            const SDL_Rect card{content.x + 42 + col * 470, content.y + 44 + row * 186, 410, 142};
            drawElementalFrame(*renderer, card, SDL_Color{16, 24, 34, 238}, accent, false);
            if (SDL_Texture* texture = enemyTexture(elements[i])) {
                renderer->fillCircle(card.x + 66, card.y + 76, 36, withAlpha(accent, 52));
                renderer->drawTexture(texture, SDL_Rect{card.x + 30, card.y + 34, 74, 74});
            }
            if (SDL_Texture* icon = traitIconTexture(traits[i])) {
                renderer->drawTexture(icon, SDL_Rect{card.x + 108, card.y + 22, 34, 34});
            }
            drawShadowedText(*renderer, card.x + 154, card.y + 24, names[i], accent, 2);
            drawFittedText(*renderer, SDL_Rect{card.x + 154, card.y + 58, card.w - 174, 18}, enemyTraitRuleText(traits[i]), rgb(235, 239, 244), 2);
            drawFittedText(*renderer, SDL_Rect{card.x + 154, card.y + 92, card.w - 174, 18}, elementCounterText(elements[i]), rgb(190, 205, 220), 1);
        }
    } else {
        const Element attacks[4] = {Element::Fire, Element::Water, Element::Grass, Element::Electric};
        const Element defenses[4] = {Element::Fire, Element::Water, Element::Grass, Element::Electric};
        drawShadowedText(*renderer, content.x + 46, content.y + 30, "ATTACKER", rgb(255, 230, 120), 2);
        drawShadowedText(*renderer, content.x + 258, content.y + 30, "DEFENDER MULTIPLIER", rgb(255, 230, 120), 2);
        for (int d = 0; d < 4; ++d) {
            const SDL_Rect head{content.x + 266 + d * 148, content.y + 74, 126, 38};
            drawElementalFrame(*renderer, head, SDL_Color{20, 29, 39, 238}, elementColor(defenses[d]), false);
            drawCenteredShadowedText(*renderer, head.x + head.w / 2, head.y + 12, toString(defenses[d]), rgb(235, 239, 244), 1);
        }
        for (int a = 0; a < 4; ++a) {
            const SDL_Rect rowHead{content.x + 46, content.y + 126 + a * 74, 166, 44};
            drawElementalFrame(*renderer, rowHead, SDL_Color{20, 29, 39, 238}, elementColor(attacks[a]), false);
            drawCenteredShadowedText(*renderer, rowHead.x + rowHead.w / 2, rowHead.y + 14, toString(attacks[a]), rgb(235, 239, 244), 2);
            for (int d = 0; d < 4; ++d) {
                const float multiplier = TypeChart::multiplier(attacks[a], defenses[d]);
                const SDL_Color accent = multiplier > 1.01f
                    ? rgb(104, 220, 132)
                    : (multiplier < 0.99f ? rgb(224, 104, 104) : rgb(154, 166, 179));
                const SDL_Rect cell{content.x + 266 + d * 148, content.y + 126 + a * 74, 126, 44};
                drawElementalFrame(*renderer, cell, SDL_Color{16, 24, 34, 238}, accent, false);
                char value[16]{};
                std::snprintf(value, sizeof(value), "x%.2f", multiplier);
                drawCenteredShadowedText(*renderer, cell.x + cell.w / 2, cell.y + 13, value, accent, 2);
            }
        }

        drawFittedText(*renderer, SDL_Rect{content.x + 46, content.y + 438, content.w - 92, 18}, "GREEN IS ADVANTAGE  RED IS RESISTED  GRAY IS NEUTRAL", rgb(190, 205, 220), 2);
    }

    drawCodeButton(*renderer, codexBackButtonRect(), "BACK", rgb(106, 194, 255));
    drawCenteredShadowedText(*renderer, WindowWidth / 2, codexBackButtonRect().y + 70, "1-3 CHANGE TAB   ESC BACK", rgb(190, 205, 220), 2);
}

void Game::drawEndOverlay() {
    SDL_Rect overlay{0, 0, WindowWidth, WindowHeight};
    renderer->fillRect(overlay, SDL_Color{10, 14, 18, 180});

    SDL_Texture* banner = victory ? uiAssets.victoryBanner : uiAssets.defeatBanner;
    const SDL_Rect bannerRect{WindowWidth / 2 - 430, WindowHeight / 2 - 180, 860, 260};
    const SDL_Rect bannerFrame{bannerRect.x - 16, bannerRect.y - 16, bannerRect.w + 32, bannerRect.h + 32};
    renderer->fillRect(SDL_Rect{bannerFrame.x + 26, bannerFrame.y + 26, bannerFrame.w - 52, bannerFrame.h - 52}, SDL_Color{12, 19, 27, 248});
    if (banner) {
        renderer->drawTexture(banner, bannerRect);
    } else {
        drawCenteredOutlinedText(
            *renderer,
            WindowWidth / 2,
            bannerRect.y + 96,
            victory ? "VICTORY" : "DEFEAT",
            victory ? rgb(255, 230, 120) : rgb(255, 126, 112),
            5
        );
    }
    drawOrnateFrame(*renderer, uiAssets.fantasyPanelFrame, bannerFrame, 76, 16);

    drawActionButton(
        *renderer,
        SDL_Rect{WindowWidth / 2 - 220, bannerRect.y + bannerRect.h + 16, 205, 42},
        "R  RESTART",
        true,
        rgb(104, 220, 132)
    );
    drawActionButton(
        *renderer,
        SDL_Rect{WindowWidth / 2 + 15, bannerRect.y + bannerRect.h + 16, 205, 42},
        "ESC  MENU",
        true,
        rgb(224, 104, 104)
    );

    const int capturedCount = std::accumulate(
        player.capturedByElement.begin(),
        player.capturedByElement.end(),
        0
    );
    const SDL_Rect scorePanel{WindowWidth / 2 - 350, bannerRect.y + bannerRect.h + 72, 700, 210};
    drawOrnatePanel(*renderer, uiAssets.fantasyPanelFrame, scorePanel, SDL_Color{12, 19, 27, 248}, 64, 14);

    if (SDL_Texture* rank = rankTexture(finalRank)) {
        renderer->drawTexture(rank, SDL_Rect{scorePanel.x + 26, scorePanel.y + 34, 86, 86});
    } else {
        char rankText[16]{};
        std::snprintf(rankText, sizeof(rankText), "RANK %c", finalRank);
        drawShadowedText(*renderer, scorePanel.x + 24, scorePanel.y + 62, rankText, rgb(255, 230, 120), 3);
    }

    if (uiAssets.iconScore) {
        renderer->drawTexture(uiAssets.iconScore, SDL_Rect{scorePanel.x + 136, scorePanel.y + 24, 34, 34});
    }

    char line[128]{};
    std::snprintf(line, sizeof(line), "FINAL SCORE:%d  RANK:%c", finalScore, finalRank);
    drawShadowedText(*renderer, scorePanel.x + 180, scorePanel.y + 28, line, rgb(255, 230, 120), 3);
    std::snprintf(line, sizeof(line), "BASE %d   MONEY %d   LIFE %d", scoreBase, scoreMoneyBonus, scoreLifeBonus);
    renderer->drawText(scorePanel.x + 140, scorePanel.y + 78, line, rgb(220, 226, 234), 2);
    std::snprintf(line, sizeof(line), "BOSS %d   TOWER -%d", scoreBossBonus, scoreTowerPenalty);
    renderer->drawText(scorePanel.x + 140, scorePanel.y + 106, line, rgb(220, 226, 234), 2);
    std::snprintf(line, sizeof(line), "WAVES:%d/%d   KILLS:%d   CAPTURES:%d", wavesCleared, waves.maxWaves(), enemiesDefeated, capturedCount);
    renderer->drawText(scorePanel.x + 140, scorePanel.y + 134, line, rgb(170, 180, 195), 2);
    std::snprintf(line, sizeof(line), "TOWERS:%d   BOSSES:%d   FINAL GOLD:%d", towersBuilt, bossesDefeated, player.money);
    renderer->drawText(scorePanel.x + 140, scorePanel.y + 162, line, rgb(170, 180, 195), 2);
    std::snprintf(line, sizeof(line), "DIFF:%s   MAP:%s   SHOP +%d", difficultyName(selectedDifficulty), mapName(selectedMap), shopCoinsEarned);
    renderer->drawText(scorePanel.x + 140, scorePanel.y + 190, line, rgb(170, 180, 195), 2);
}

