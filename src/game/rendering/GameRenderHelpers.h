#pragma once

#include <SDL3/SDL.h>

#include "GameTypes.h"

class Renderer;

SDL_Color rgb(Uint8 r, Uint8 g, Uint8 b);
SDL_Color withAlpha(SDL_Color color, Uint8 alpha);
SDL_Rect rectFromCenter(Vec2 center, int w, int h);

void drawShadowedText(Renderer& renderer, int x, int y, const char* text, SDL_Color color, int scale);
void drawCenteredShadowedText(Renderer& renderer, int centerX, int y, const char* text, SDL_Color color, int scale);
int textPixelHeight(int scale);
int fittedTextScale(const char* text, const SDL_Rect& rect, int preferredScale);
void drawCenteredFittedText(Renderer& renderer, const SDL_Rect& rect, const char* text, SDL_Color color, int preferredScale);
void drawDisabledIconOverlay(Renderer& renderer, const SDL_Rect& iconRect);
void drawPixelGem(Renderer& renderer, int centerX, int centerY, int radius, SDL_Color color);
void drawElementalFrame(Renderer& renderer, const SDL_Rect& rect, SDL_Color fill, SDL_Color accent, bool ornaments = true);
void drawCodeButton(Renderer& renderer, const SDL_Rect& rect, const char* text, SDL_Color border = SDL_Color{255, 230, 120, 255});
void drawOutlinedText(Renderer& renderer, int x, int y, const char* text, SDL_Color color, int scale);
void drawCenteredOutlinedText(Renderer& renderer, int centerX, int y, const char* text, SDL_Color color, int scale);
void drawCenteredOutlinedFittedText(Renderer& renderer, const SDL_Rect& rect, const char* text, SDL_Color color, int preferredScale);
void drawTextureCentered(Renderer& renderer, SDL_Texture* texture, Vec2 center, int w, int h);
void drawTextureFitted(Renderer& renderer, SDL_Texture* texture, const SDL_Rect& bounds);
void drawOrnateFrame(Renderer& renderer, SDL_Texture* texture, const SDL_Rect& rect, int cornerSize, int edgeThickness);
void drawOrnatePanel(Renderer& renderer, SDL_Texture* texture, const SDL_Rect& rect, SDL_Color fill, int cornerSize, int edgeThickness);
void drawTitlePlate(Renderer& renderer, const SDL_Rect& rect, const char* text, SDL_Color accent, int scale = 2);
void drawActionButton(Renderer& renderer, const SDL_Rect& rect, const char* text, bool enabled, SDL_Color accent);
void drawProgressBar(Renderer& renderer, const SDL_Rect& rect, float ratio, SDL_Color fill);
void drawFittedText(Renderer& renderer, const SDL_Rect& rect, const char* text, SDL_Color color, int preferredScale);
void drawStatusChip(Renderer& renderer, SDL_Texture* icon, const SDL_Rect& rect, const char* label, const char* value, SDL_Color accent);
void drawMetricBox(Renderer& renderer, const SDL_Rect& rect, const char* label, const char* value, SDL_Color accent);
