#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "BitmapFont.h"
#include "Config.h"
#include "GameUILayout.h"
#include "GameRenderHelpers.h"
#include "GameRenderStyle.h"
#include "GameRenderWorldHelpers.h"
#include "SkinRuntime.h"
#include "TypeChart.h"

using namespace game_internal;

void Game::drawMainMenu() {
    if (uiAssets.menuBackground) {
        renderer->drawTexture(uiAssets.menuBackground, SDL_Rect{0, 0, WindowWidth, WindowHeight});
    } else {
        renderer->fillRect(SDL_Rect{0, 0, WindowWidth, WindowHeight}, rgb(22, 30, 38));
        renderer->fillRect(SDL_Rect{0, 0, WindowWidth, WindowHeight}, rgb(30, 42, 48));

        const SDL_Color pathColor = rgb(117, 98, 64);
        renderer->fillRect(SDL_Rect{0, 590, WindowWidth, 90}, pathColor);
        renderer->fillRect(SDL_Rect{0, 680, WindowWidth, 120}, rgb(43, 66, 54));

        renderer->fillCircle(170, 612, 42, elementColor(Element::Fire));
        renderer->fillCircle(292, 672, 38, elementColor(Element::Water));
        renderer->fillCircle(1000, 620, 44, elementColor(Element::Grass));
        renderer->fillCircle(1110, 688, 36, elementColor(Element::Electric));
    }

    if (uiAssets.titleLogo) {
        renderer->drawTexture(uiAssets.titleLogo, SDL_Rect{190, 66, 900, 260});
    } else {
        renderer->drawText(230, 120, "ELEMENTAL", rgb(235, 239, 244), 8);
        renderer->drawText(330, 206, "MONSTER TD", rgb(255, 230, 120), 7);
    }
    for (int i = 0; i < 3; ++i) {
        const Difficulty difficulty = difficultyFromIndex(i);
        const SDL_Rect rect = difficultyButtonRect(i);
        const bool selected = difficulty == selectedDifficulty;
        drawCodeButton(
            *renderer,
            rect,
            difficultyName(difficulty),
            selected ? rgb(255, 214, 92) : rgb(112, 142, 168)
        );
    }

    const SDL_Rect startRect = startButtonRect();
    const SDL_Rect helpRect = menuHelpButtonRect();
    const SDL_Rect codexRect = menuCodexButtonRect();
    const SDL_Rect tutorialRect = menuTutorialButtonRect();
    const SDL_Rect shopRect = menuShopButtonRect();
    const SDL_Rect settingsRect = menuSettingsButtonRect();
    const SDL_Rect quitRect = quitButtonRect();

    if (uiAssets.menuLargeButton) {
        drawTextureFitted(*renderer, uiAssets.menuLargeButton, startRect);
        drawCenteredOutlinedFittedText(
            *renderer,
            SDL_Rect{startRect.x + 54, startRect.y + 16, startRect.w - 108, startRect.h - 32},
            "START",
            rgb(255, 230, 120),
            4
        );
    } else {
        drawCodeButton(*renderer, startRect, "START", rgb(255, 230, 120));
    }

    // Endless mode button
    const SDL_Rect endlessRect = endlessButtonRect();
    {
        const bool hasSave = hasEndlessSave();
        if (uiAssets.endlessButton) {
            drawTextureFitted(*renderer, uiAssets.endlessButton, endlessRect);
            drawCenteredOutlinedFittedText(
                *renderer,
                SDL_Rect{endlessRect.x + 116, endlessRect.y + 20, 196, 22},
                "ENDLESS MODE",
                rgb(255, 230, 120),
                3
            );
            drawCenteredFittedText(
                *renderer,
                SDL_Rect{endlessRect.x + 136, endlessRect.y + 44, 156, 12},
                hasSave ? "SAVE FOUND" : "INFINITE WAVES",
                rgb(210, 226, 244),
                1
            );
        } else {
            drawCodeButton(*renderer, endlessRect, "ENDLESS MODE", rgb(255, 210, 90));
        }
    }

    drawCodeButton(*renderer, helpRect, "HELP", rgb(106, 194, 255));
    drawCodeButton(*renderer, codexRect, "CODEX", rgb(255, 214, 92));
    drawCodeButton(*renderer, tutorialRect, "TUTORIAL", rgb(104, 220, 132));
    drawCodeButton(*renderer, shopRect, "SHOP", rgb(104, 220, 132));
    drawCodeButton(*renderer, settingsRect, "SETTINGS", rgb(255, 214, 92));

    if (uiAssets.menuLargeButton) {
        drawTextureFitted(*renderer, uiAssets.menuLargeButton, quitRect);
        drawCenteredOutlinedFittedText(
            *renderer,
            SDL_Rect{quitRect.x + 54, quitRect.y + 16, quitRect.w - 108, quitRect.h - 32},
            "QUIT",
            rgb(226, 230, 236),
            4
        );
    } else {
        drawCodeButton(*renderer, quitRect, "QUIT", rgb(226, 230, 236));
    }

    for (int i = 0; i < 3; ++i) {
        const MapId id = mapFromIndex(i);
        const SDL_Rect rect = mapButtonRect(i);
        const bool selected = id == selectedMap;
        drawElementalFrame(
            *renderer,
            rect,
            selected ? SDL_Color{29, 42, 52, 246} : SDL_Color{18, 27, 36, 238},
            selected ? rgb(255, 214, 92) : rgb(106, 194, 255),
            false
        );

        const SDL_Rect thumb{rect.x + 8, rect.y + 8, 74, rect.h - 16};
        if (SDL_Texture* preview = mapTexture(id)) {
            renderer->drawTexture(preview, thumb);
            renderer->fillRect(thumb, SDL_Color{8, 14, 18, 42});
        } else {
            renderer->fillRect(thumb, id == MapId::Meadow ? SDL_Color{42, 104, 62, 255} :
                (id == MapId::Riverbend ? SDL_Color{36, 92, 112, 255} : SDL_Color{82, 78, 92, 255}));
        }
        renderer->drawRect(thumb, SDL_Color{255, 255, 255, 46});

        drawFittedText(
            *renderer,
            SDL_Rect{rect.x + 94, rect.y + 20, rect.w - 106, 18},
            mapName(id),
            selected ? rgb(255, 230, 120) : rgb(235, 239, 244),
            2
        );
    }

    if (hoveredMapIndex >= 0 && hoveredMapIndex < 3) {
        const SDL_Rect card = mapButtonRect(hoveredMapIndex);
        const int panelX = std::clamp(card.x + card.w / 2 - 150, 16, WindowWidth - 316);
        drawMapHoverPanel(
            *renderer,
            mapFromIndex(hoveredMapIndex),
            SDL_Rect{panelX, card.y - 68, 300, 64}
        );
    }

    drawCenteredFittedText(
        *renderer,
        SDL_Rect{160, 784, WindowWidth - 320, 12},
        "ENTER STARTS  T TUTORIAL  G CODEX  O SHOP  H HELP  ESC QUITS",
        rgb(231, 236, 242),
        1
    );
}

void Game::drawShopOverlay() {
    renderer->fillRect(SDL_Rect{0, 0, WindowWidth, WindowHeight}, SDL_Color{8, 12, 16, 188});

    const SDL_Rect panel{94, 92, WindowWidth - 188, WindowHeight - 164};
    drawOrnatePanel(*renderer, uiAssets.fantasyPanelFrame, panel, SDL_Color{12, 19, 27, 248}, 92, 20);
    drawTitlePlate(
        *renderer,
        SDL_Rect{WindowWidth / 2 - 180, panel.y + 22, 360, 62},
        "SKIN SHOP",
        rgb(104, 220, 132),
        4
    );

    char coinLine[96]{};
    std::snprintf(coinLine, sizeof(coinLine), "SHOP COINS %d", Config::instance().metaCoins());
    drawCenteredShadowedText(*renderer, WindowWidth / 2, panel.y + 102, coinLine, rgb(255, 230, 120), 2);
    drawCenteredShadowedText(*renderer, WindowWidth / 2, panel.y + 126, "CLEAR WAVES TO EARN MORE", rgb(190, 205, 220), 2);

    Config& config = Config::instance();
    for (int i = 0; i < static_cast<int>(kShopSkinCount); ++i) {
        const ShopSkinId skinId = static_cast<ShopSkinId>(i);
        const TowerKind kind = shopSkinTowerKind(skinId);
        const TowerInfo& info = towerInfo(kind);
        const SDL_Color accent = elementColor(info.element);
        const SDL_Rect card = shopCardRect(i);
        const SDL_Rect preview{card.x + 14, card.y + 14, 92, 92};
        const SDL_Rect action = shopActionButtonRect(i);
        const bool owned = config.skinOwned(skinId);
        const bool equipped = config.skinEquipped(skinId);

        drawElementalFrame(
            *renderer,
            card,
            SDL_Color{17, 24, 34, 244},
            owned ? rgb(255, 214, 92) : withAlpha(accent, 180),
            false
        );

        drawElementalFrame(*renderer, preview, SDL_Color{11, 18, 26, 236}, accent, false);
        renderer->fillCircle(preview.x + preview.w / 2, preview.y + preview.h / 2 + 6, 32, withAlpha(accent, 54));
        const OfficialAnimationSet& officialAnimation =
            resources.textureManager().officialAnimation(skinId, officialShopPreviewLevel(skinId));
        const bool previewCast =
            i == hoveredShopSkinIndex &&
            isOfficialPixelSkin(skinId) &&
            officialAnimation.valid();
        if (previewCast) {
            const float previewProgress = std::clamp(shopPreviewTimer / 0.64f, 0.0f, 1.0f);
            const int frame = officialCastFrame(previewProgress);
            SDL_SetRenderClipRect(sdlRenderer, &preview);
            drawOfficialAnimationTexture(
                *renderer,
                officialAnimation.frames[static_cast<std::size_t>(frame)],
                Vec2{
                    static_cast<float>(preview.x + preview.w / 2),
                    static_cast<float>(preview.y + preview.h / 2 + 2)
                },
                officialShopPreviewSize()
            );
            drawOfficialCastEffect(
                *renderer,
                skinId,
                Vec2{
                    static_cast<float>(preview.x + preview.w / 2 + 13),
                    static_cast<float>(preview.y + preview.h / 2)
                },
                Vec2{1.0f, 0.0f},
                animationPulse(previewProgress, 0.18f, 0.72f),
                true
            );
            SDL_SetRenderClipRect(sdlRenderer, nullptr);
        } else if (isOfficialPixelSkin(skinId) && officialAnimation.valid()) {
            SDL_SetRenderClipRect(sdlRenderer, &preview);
            drawOfficialAnimationTexture(
                *renderer,
                officialAnimation.staticFrame,
                Vec2{
                    static_cast<float>(preview.x + preview.w / 2),
                    static_cast<float>(preview.y + preview.h / 2 + 2)
                },
                officialShopPreviewSize()
            );
            SDL_SetRenderClipRect(sdlRenderer, nullptr);
        } else if (SDL_Texture* texture = shopSkinTexture(skinId)) {
            renderer->drawTexture(texture, SDL_Rect{preview.x + 10, preview.y + 8, preview.w - 20, preview.h - 20});
        } else if (SDL_Texture* fallback = towerTexture(kind)) {
            renderer->drawTexture(fallback, SDL_Rect{preview.x + 10, preview.y + 8, preview.w - 20, preview.h - 20});
        }

        drawFittedText(*renderer, SDL_Rect{card.x + 118, card.y + 20, card.w - 132, 18}, shopSkinDisplayName(skinId), accent, 2);
        drawFittedText(*renderer, SDL_Rect{card.x + 118, card.y + 50, card.w - 132, 18}, shopSkinSubtitle(skinId), rgb(235, 239, 244), 2);
        char line[80]{};
        std::snprintf(line, sizeof(line), "%d SHOP COINS", shopSkinPrice(skinId));
        drawFittedText(*renderer, SDL_Rect{card.x + 118, card.y + 78, card.w - 132, 18}, line, rgb(255, 230, 120), 2);
        drawFittedText(*renderer, SDL_Rect{card.x + 14, card.y + 116, card.w - 28, 18}, owned ? (equipped ? "STATUS: EQUIPPED" : "STATUS: OWNED") : "STATUS: LOCKED", owned ? rgb(104, 220, 132) : rgb(224, 120, 120), 2);

        const char* actionLabel = owned ? (equipped ? "USE DEFAULT" : "EQUIP SKIN") : "BUY SKIN";
        if (!owned && config.metaCoins() < shopSkinPrice(skinId)) {
            std::snprintf(line, sizeof(line), "NEED %d MORE", shopSkinPrice(skinId) - config.metaCoins());
            actionLabel = line;
        }
        drawCodeButton(*renderer, action, actionLabel, owned ? rgb(104, 220, 132) : rgb(255, 214, 92));
    }

    drawCodeButton(*renderer, shopBackButtonRect(), "BACK", rgb(106, 194, 255));
    drawCenteredFittedText(*renderer, SDL_Rect{WindowWidth / 2 - 180, shopBackButtonRect().y + 66, 360, 18}, "ESC BACK TO MENU", rgb(190, 205, 220), 2);
}

