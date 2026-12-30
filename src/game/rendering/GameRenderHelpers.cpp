#include "GameRenderHelpers.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "BitmapFont.h"
#include "Renderer.h"

SDL_Color rgb(Uint8 r, Uint8 g, Uint8 b) {
    return SDL_Color{r, g, b, 255};
}

SDL_Color withAlpha(SDL_Color color, Uint8 alpha) {
    color.a = alpha;
    return color;
}

SDL_Rect rectFromCenter(Vec2 center, int w, int h) {
    return SDL_Rect{
        static_cast<int>(center.x) - w / 2,
        static_cast<int>(center.y) - h / 2,
        w,
        h
    };
}

void drawShadowedText(Renderer& renderer, int x, int y, const char* text, SDL_Color color, int scale) {
    renderer.drawText(x + 3, y + 3, text, SDL_Color{0, 0, 0, 210}, scale);
    renderer.drawText(x, y, text, color, scale);
}

void drawCenteredShadowedText(Renderer& renderer, int centerX, int y, const char* text, SDL_Color color, int scale) {
    const int x = centerX - BitmapFont::textWidth(text, scale) / 2;
    drawShadowedText(renderer, x, y, text, color, scale);
}

int textPixelHeight(int scale) {
    return 8 * std::max(1, scale);
}

int fittedTextScale(const char* text, const SDL_Rect& rect, int preferredScale) {
    if (!text || rect.w <= 0 || rect.h <= 0) {
        return 1;
    }

    int scale = std::max(1, preferredScale);
    const int maxWidth = std::max(1, rect.w);
    const int maxHeight = std::max(1, rect.h);
    while (scale > 1 &&
        (BitmapFont::textWidth(text, scale) > maxWidth || textPixelHeight(scale) > maxHeight)) {
        --scale;
    }
    return scale;
}

std::string fitTextToWidth(const char* text, int scale, int maxWidth) {
    std::string value = text ? text : "";
    maxWidth = std::max(1, maxWidth);
    while (!value.empty() && BitmapFont::textWidth(value.c_str(), scale) > maxWidth) {
        value.pop_back();
    }
    return value;
}

void drawCenteredFittedText(Renderer& renderer, const SDL_Rect& rect, const char* text, SDL_Color color, int preferredScale) {
    if (!text || !*text || rect.w <= 0 || rect.h <= 0) {
        return;
    }

    const int scale = fittedTextScale(text, rect, preferredScale);
    const std::string value = fitTextToWidth(text, scale, rect.w - 6);
    if (value.empty()) {
        return;
    }

    const int textWidth = BitmapFont::textWidth(value.c_str(), scale);
    const int x = rect.x + (rect.w - textWidth) / 2;
    const int y = rect.y + (rect.h - textPixelHeight(scale)) / 2;
    drawShadowedText(renderer, x, y, value.c_str(), color, scale);
}

void drawDisabledIconOverlay(Renderer& renderer, const SDL_Rect& iconRect) {
    const int cx = iconRect.x + iconRect.w / 2;
    const int cy = iconRect.y + iconRect.h / 2;
    const SDL_Color shadow{0, 0, 0, 190};
    const SDL_Color red{235, 72, 76, 245};
    renderer.drawCircle(cx, cy, 16, shadow);
    renderer.drawCircle(cx, cy, 15, red);
    for (int offset = -1; offset <= 1; ++offset) {
        renderer.drawLine(cx - 11, cy + 10 + offset, cx + 11, cy - 10 + offset, shadow);
    }
    renderer.drawLine(cx - 11, cy + 10, cx + 11, cy - 10, red);
    renderer.drawLine(cx - 10, cy + 11, cx + 12, cy - 9, red);
}

void drawPixelGem(Renderer& renderer, int centerX, int centerY, int radius, SDL_Color color) {
    renderer.fillCircle(centerX + 1, centerY + 2, radius + 3, SDL_Color{0, 0, 0, 90});
    renderer.fillCircle(centerX, centerY, radius + 2, withAlpha(color, 36));
    for (int y = -radius; y <= radius; ++y) {
        const int halfWidth = radius - std::abs(y);
        renderer.fillRect(
            SDL_Rect{centerX - halfWidth, centerY + y, halfWidth * 2 + 1, 1},
            color
        );
    }
    renderer.fillRect(
        SDL_Rect{centerX - std::max(1, radius / 3), centerY - radius + 2, std::max(2, radius / 2), radius},
        SDL_Color{244, 252, 255, 138}
    );
    renderer.drawRect(
        SDL_Rect{centerX - radius, centerY - radius, radius * 2 + 1, radius * 2 + 1},
        SDL_Color{10, 18, 28, 170}
    );
}

void drawElementalFrame(
    Renderer& renderer,
    const SDL_Rect& rect,
    SDL_Color fill,
    SDL_Color accent,
    bool ornaments
) {
    const SDL_Color gold{214, 174, 82, 230};
    const SDL_Color metal{78, 94, 108, 230};
    const SDL_Color inner{222, 232, 238, 42};

    renderer.fillRect(SDL_Rect{rect.x + 7, rect.y + 8, rect.w, rect.h}, SDL_Color{0, 0, 0, 112});
    renderer.fillRect(rect, SDL_Color{9, 15, 22, 244});
    renderer.fillRect(SDL_Rect{rect.x + 3, rect.y + 3, rect.w - 6, rect.h - 6}, fill);

    renderer.fillRect(SDL_Rect{rect.x + 12, rect.y, rect.w - 24, 3}, gold);
    renderer.fillRect(SDL_Rect{rect.x + 12, rect.y + rect.h - 3, rect.w - 24, 3}, withAlpha(gold, 175));
    renderer.fillRect(SDL_Rect{rect.x, rect.y + 12, 3, rect.h - 24}, metal);
    renderer.fillRect(SDL_Rect{rect.x + rect.w - 3, rect.y + 12, 3, rect.h - 24}, metal);
    renderer.fillRect(SDL_Rect{rect.x + 6, rect.y + 6, rect.w - 12, 3}, withAlpha(accent, 112));

    renderer.drawRect(rect, SDL_Color{6, 10, 16, 255});
    renderer.drawRect(SDL_Rect{rect.x + 2, rect.y + 2, rect.w - 4, rect.h - 4}, gold);
    renderer.drawRect(SDL_Rect{rect.x + 7, rect.y + 7, rect.w - 14, rect.h - 14}, metal);
    renderer.drawRect(SDL_Rect{rect.x + 10, rect.y + 10, rect.w - 20, rect.h - 20}, inner);

    const SDL_Rect cornerCaps[] = {
        SDL_Rect{rect.x + 3, rect.y + 3, 25, 7},
        SDL_Rect{rect.x + 3, rect.y + 3, 7, 25},
        SDL_Rect{rect.x + rect.w - 28, rect.y + 3, 25, 7},
        SDL_Rect{rect.x + rect.w - 10, rect.y + 3, 7, 25},
        SDL_Rect{rect.x + 3, rect.y + rect.h - 10, 25, 7},
        SDL_Rect{rect.x + 3, rect.y + rect.h - 28, 7, 25},
        SDL_Rect{rect.x + rect.w - 28, rect.y + rect.h - 10, 25, 7},
        SDL_Rect{rect.x + rect.w - 10, rect.y + rect.h - 28, 7, 25}
    };
    for (const SDL_Rect& cap : cornerCaps) {
        renderer.fillRect(cap, SDL_Color{42, 53, 64, 245});
        renderer.drawRect(cap, withAlpha(gold, 150));
    }

    if (ornaments && rect.w >= 180 && rect.h >= 90) {
        drawPixelGem(renderer, rect.x + 17, rect.y + 17, 6, rgb(255, 96, 62));
        drawPixelGem(renderer, rect.x + rect.w - 18, rect.y + 17, 6, rgb(86, 198, 255));
        drawPixelGem(renderer, rect.x + 17, rect.y + rect.h - 18, 6, rgb(106, 218, 104));
        drawPixelGem(renderer, rect.x + rect.w - 18, rect.y + rect.h - 18, 6, rgb(255, 226, 82));
    }
}

void drawCodeButton(Renderer& renderer, const SDL_Rect& rect, const char* text, SDL_Color border) {
    renderer.fillRect(SDL_Rect{rect.x + 5, rect.y + 6, rect.w, rect.h}, SDL_Color{0, 0, 0, 105});
    renderer.fillRect(rect, SDL_Color{18, 27, 37, 246});
    renderer.fillRect(SDL_Rect{rect.x + 8, rect.y + 6, rect.w - 16, 4}, withAlpha(border, 126));
    renderer.fillRect(SDL_Rect{rect.x + 8, rect.y + rect.h - 9, rect.w - 16, 3}, SDL_Color{74, 88, 100, 150});
    renderer.drawRect(rect, SDL_Color{8, 12, 18, 255});
    renderer.drawRect(SDL_Rect{rect.x + 2, rect.y + 2, rect.w - 4, rect.h - 4}, withAlpha(border, 210));
    renderer.drawRect(SDL_Rect{rect.x + 6, rect.y + 6, rect.w - 12, rect.h - 12}, SDL_Color{220, 230, 238, 34});
    drawPixelGem(renderer, rect.x + 18, rect.y + rect.h / 2, 5, border);
    drawPixelGem(renderer, rect.x + rect.w - 19, rect.y + rect.h / 2, 5, border);
    const int horizontalPad = rect.w >= 180 ? 34 : 24;
    drawCenteredFittedText(
        renderer,
        SDL_Rect{rect.x + horizontalPad, rect.y + 8, rect.w - horizontalPad * 2, rect.h - 16},
        text,
        rgb(235, 239, 244),
        3
    );
}

void drawOutlinedText(Renderer& renderer, int x, int y, const char* text, SDL_Color color, int scale) {
    const SDL_Color outline{0, 0, 0, static_cast<Uint8>(std::min<int>(230, color.a))};
    renderer.drawText(x - 3, y, text, outline, scale);
    renderer.drawText(x + 3, y, text, outline, scale);
    renderer.drawText(x, y - 3, text, outline, scale);
    renderer.drawText(x, y + 3, text, outline, scale);
    renderer.drawText(x + 3, y + 3, text, SDL_Color{0, 0, 0, static_cast<Uint8>(std::min<int>(190, color.a))}, scale);
    renderer.drawText(x, y, text, color, scale);
}

void drawCenteredOutlinedText(Renderer& renderer, int centerX, int y, const char* text, SDL_Color color, int scale) {
    const int x = centerX - BitmapFont::textWidth(text, scale) / 2;
    drawOutlinedText(renderer, x, y, text, color, scale);
}

void drawCenteredOutlinedFittedText(Renderer& renderer, const SDL_Rect& rect, const char* text, SDL_Color color, int preferredScale) {
    if (!text || !*text || rect.w <= 0 || rect.h <= 0) {
        return;
    }

    const int scale = fittedTextScale(text, rect, preferredScale);
    const std::string value = fitTextToWidth(text, scale, rect.w - 8);
    if (value.empty()) {
        return;
    }

    const int x = rect.x + (rect.w - BitmapFont::textWidth(value.c_str(), scale)) / 2;
    const int y = rect.y + (rect.h - textPixelHeight(scale)) / 2;
    drawOutlinedText(renderer, x, y, value.c_str(), color, scale);
}

void drawTextureCentered(Renderer& renderer, SDL_Texture* texture, Vec2 center, int w, int h) {
    renderer.drawTexture(texture, rectFromCenter(center, w, h));
}

void drawTextureFitted(Renderer& renderer, SDL_Texture* texture, const SDL_Rect& bounds) {
    if (!texture) {
        return;
    }

    float textureWidth = 0.0f;
    float textureHeight = 0.0f;
    if (!SDL_GetTextureSize(texture, &textureWidth, &textureHeight) || textureWidth <= 0.0f || textureHeight <= 0.0f) {
        renderer.drawTexture(texture, bounds);
        return;
    }

    const float scale = std::min(
        static_cast<float>(bounds.w) / textureWidth,
        static_cast<float>(bounds.h) / textureHeight
    );
    const int width = static_cast<int>(std::round(textureWidth * scale));
    const int height = static_cast<int>(std::round(textureHeight * scale));
    renderer.drawTexture(texture, SDL_Rect{
        bounds.x + (bounds.w - width) / 2,
        bounds.y + (bounds.h - height) / 2,
        width,
        height
    });
}

void drawOrnateFrame(
    Renderer& renderer,
    SDL_Texture* texture,
    const SDL_Rect& rect,
    int cornerSize,
    int edgeThickness
) {
    if (!texture || rect.w <= cornerSize || rect.h <= cornerSize) {
        drawElementalFrame(renderer, rect, SDL_Color{12, 19, 27, 246}, rgb(255, 214, 92), true);
        return;
    }

    float textureWidth = 0.0f;
    float textureHeight = 0.0f;
    if (!SDL_GetTextureSize(texture, &textureWidth, &textureHeight) ||
        textureWidth <= 0.0f || textureHeight <= 0.0f) {
        renderer.drawTexture(texture, rect);
        return;
    }

    const int sourceW = static_cast<int>(std::round(textureWidth));
    const int sourceH = static_cast<int>(std::round(textureHeight));
    constexpr int cornerSource = 300;
    constexpr int edgeSource = 128;
    const int halfCorner = cornerSize / 2;
    const int halfEdge = edgeThickness / 2;

    const SDL_Rect cornerSources[4] = {
        SDL_Rect{0, 0, cornerSource, cornerSource},
        SDL_Rect{sourceW - cornerSource, 0, cornerSource, cornerSource},
        SDL_Rect{0, sourceH - cornerSource, cornerSource, cornerSource},
        SDL_Rect{sourceW - cornerSource, sourceH - cornerSource, cornerSource, cornerSource}
    };
    const SDL_Rect cornerTargets[4] = {
        SDL_Rect{rect.x - halfCorner, rect.y - halfCorner, cornerSize, cornerSize},
        SDL_Rect{rect.x + rect.w - halfCorner, rect.y - halfCorner, cornerSize, cornerSize},
        SDL_Rect{rect.x - halfCorner, rect.y + rect.h - halfCorner, cornerSize, cornerSize},
        SDL_Rect{rect.x + rect.w - halfCorner, rect.y + rect.h - halfCorner, cornerSize, cornerSize}
    };

    const int horizontalLength = std::max(1, rect.w - cornerSize);
    const int verticalLength = std::max(1, rect.h - cornerSize);
    const SDL_Rect edgeSources[4] = {
        SDL_Rect{cornerSource, 48, sourceW - cornerSource * 2, edgeSource},
        SDL_Rect{cornerSource, sourceH - 176, sourceW - cornerSource * 2, edgeSource},
        SDL_Rect{42, cornerSource, edgeSource, sourceH - cornerSource * 2},
        SDL_Rect{sourceW - 170, cornerSource, edgeSource, sourceH - cornerSource * 2}
    };
    const SDL_Rect edgeTargets[4] = {
        SDL_Rect{rect.x + halfCorner, rect.y - halfEdge, horizontalLength, edgeThickness},
        SDL_Rect{rect.x + halfCorner, rect.y + rect.h - halfEdge, horizontalLength, edgeThickness},
        SDL_Rect{rect.x - halfEdge, rect.y + halfCorner, edgeThickness, verticalLength},
        SDL_Rect{rect.x + rect.w - halfEdge, rect.y + halfCorner, edgeThickness, verticalLength}
    };

    for (int i = 0; i < 4; ++i) {
        renderer.drawTexture(texture, edgeSources[i], edgeTargets[i]);
    }
    for (int i = 0; i < 4; ++i) {
        renderer.drawTexture(texture, cornerSources[i], cornerTargets[i]);
    }
}

void drawOrnatePanel(
    Renderer& renderer,
    SDL_Texture* texture,
    const SDL_Rect& rect,
    SDL_Color fill,
    int cornerSize,
    int edgeThickness
) {
    renderer.fillRect(rect, fill);
    drawOrnateFrame(renderer, texture, rect, cornerSize, edgeThickness);
}

void drawTitlePlate(Renderer& renderer, const SDL_Rect& rect, const char* text, SDL_Color accent, int scale) {
    renderer.fillRect(SDL_Rect{rect.x + 3, rect.y + 4, rect.w, rect.h}, SDL_Color{0, 0, 0, 95});
    renderer.fillRect(rect, SDL_Color{28, 38, 49, 246});
    renderer.fillRect(SDL_Rect{rect.x + 8, rect.y + 5, rect.w - 16, 3}, withAlpha(accent, 125));
    renderer.drawRect(rect, SDL_Color{214, 174, 82, 220});
    renderer.drawRect(SDL_Rect{rect.x + 3, rect.y + 3, rect.w - 6, rect.h - 6}, SDL_Color{92, 108, 120, 150});
    drawCenteredFittedText(
        renderer,
        SDL_Rect{rect.x + 16, rect.y + 8, rect.w - 32, rect.h - 16},
        text,
        rgb(244, 236, 202),
        scale
    );
}

void drawActionButton(Renderer& renderer, const SDL_Rect& rect, const char* text, bool enabled, SDL_Color accent) {
    renderer.fillRect(SDL_Rect{rect.x + 3, rect.y + 4, rect.w, rect.h}, SDL_Color{0, 0, 0, 95});
    renderer.fillRect(rect, enabled ? SDL_Color{28, 43, 58, 245} : SDL_Color{31, 36, 42, 220});
    renderer.fillRect(SDL_Rect{rect.x + 8, rect.y + 5, rect.w - 16, 3}, enabled ? withAlpha(accent, 138) : SDL_Color{110, 116, 122, 58});
    renderer.drawRect(rect, SDL_Color{8, 12, 18, 255});
    renderer.drawRect(SDL_Rect{rect.x + 2, rect.y + 2, rect.w - 4, rect.h - 4}, enabled ? SDL_Color{214, 174, 82, 205} : SDL_Color{104, 110, 118, 88});
    renderer.drawRect(SDL_Rect{rect.x + 5, rect.y + 5, rect.w - 10, rect.h - 10}, enabled ? withAlpha(accent, 100) : SDL_Color{255, 255, 255, 18});
    drawCenteredFittedText(
        renderer,
        SDL_Rect{rect.x + 12, rect.y + 8, rect.w - 24, rect.h - 16},
        text,
        enabled ? rgb(235, 239, 244) : rgb(145, 151, 160),
        2
    );
}

void drawProgressBar(Renderer& renderer, const SDL_Rect& rect, float ratio, SDL_Color fill) {
    const float clamped = std::clamp(ratio, 0.0f, 1.0f);
    renderer.fillRect(SDL_Rect{rect.x + 2, rect.y + 3, rect.w, rect.h}, SDL_Color{0, 0, 0, 90});
    renderer.fillRect(rect, SDL_Color{8, 12, 17, 238});
    renderer.fillRect(SDL_Rect{rect.x + 2, rect.y + 2, static_cast<int>((rect.w - 4) * clamped), rect.h - 4}, fill);
    renderer.fillRect(SDL_Rect{rect.x + 3, rect.y + 3, static_cast<int>((rect.w - 6) * clamped), 3}, SDL_Color{255, 255, 255, 72});
    renderer.drawRect(rect, SDL_Color{214, 174, 82, 150});
}

void drawFittedText(Renderer& renderer, const SDL_Rect& rect, const char* text, SDL_Color color, int preferredScale) {
    if (!text || !*text || rect.w <= 0 || rect.h <= 0) {
        return;
    }
    const int scale = fittedTextScale(text, rect, preferredScale);
    const std::string value = fitTextToWidth(text, scale, rect.w);
    if (!value.empty()) {
        renderer.drawText(rect.x, rect.y, value.c_str(), color, scale);
    }
}

void drawStatusChip(Renderer& renderer, SDL_Texture* icon, const SDL_Rect& rect, const char* label, const char* value, SDL_Color accent) {
    drawElementalFrame(renderer, rect, SDL_Color{20, 29, 39, 242}, accent, false);
    renderer.fillRect(SDL_Rect{rect.x + 9, rect.y + 6, 3, rect.h - 12}, withAlpha(accent, 155));
    if (icon) {
        renderer.fillCircle(rect.x + 28, rect.y + rect.h / 2, 18, SDL_Color{0, 0, 0, 88});
        renderer.fillCircle(rect.x + 28, rect.y + rect.h / 2, 16, withAlpha(accent, 42));
        renderer.drawTexture(icon, SDL_Rect{rect.x + 9, rect.y + 8, 30, 30});
    }
    renderer.drawText(rect.x + 48, rect.y + 8, label, withAlpha(accent, 230), 1);
    drawFittedText(renderer, SDL_Rect{rect.x + 48, rect.y + 23, rect.w - 56, 18}, value, rgb(235, 239, 244), 2);
}

void drawMetricBox(Renderer& renderer, const SDL_Rect& rect, const char* label, const char* value, SDL_Color accent) {
    renderer.fillRect(SDL_Rect{rect.x + 2, rect.y + 3, rect.w, rect.h}, SDL_Color{0, 0, 0, 78});
    renderer.fillRect(rect, SDL_Color{14, 21, 29, 232});
    renderer.fillRect(SDL_Rect{rect.x + 6, rect.y + 5, rect.w - 12, 3}, withAlpha(accent, 138));
    renderer.drawRect(rect, SDL_Color{214, 174, 82, 115});
    renderer.drawRect(SDL_Rect{rect.x + 3, rect.y + 3, rect.w - 6, rect.h - 6}, withAlpha(accent, 58));
    renderer.drawText(rect.x + 8, rect.y + 7, label, rgb(154, 166, 179), 1);
    drawFittedText(renderer, SDL_Rect{rect.x + 8, rect.y + 24, rect.w - 16, 16}, value, rgb(235, 239, 244), 2);
}
