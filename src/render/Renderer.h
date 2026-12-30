#pragma once

#include <SDL3/SDL.h>

/**
 * @brief Thin drawing wrapper around SDL_Renderer.
 *
 * Renderer centralizes primitive drawing, bitmap-font text, PNG texture loading
 * through Windows GDI+, and texture lifetime helpers. Keeping these operations
 * behind one class makes the rest of the game code independent from low-level
 * SDL calls except where clipping or texture modifiers are required.
 */
class Renderer {
public:
    explicit Renderer(SDL_Renderer* renderer);
    ~Renderer();

    // Frame and primitive drawing.
    void clear(SDL_Color color);
    void present();
    void fillRect(const SDL_Rect& rect, SDL_Color color);
    void drawRect(const SDL_Rect& rect, SDL_Color color);
    void drawLine(int x1, int y1, int x2, int y2, SDL_Color color);
    void drawCircle(int centerX, int centerY, int radius, SDL_Color color);
    void fillCircle(int centerX, int centerY, int radius, SDL_Color color);
    void drawText(int x, int y, const char* text, SDL_Color color, int scale = 2);

    // Texture loading and rendering. Functions accept nullptr safely where possible.
    SDL_Texture* loadTexture(const char* path);
    void destroyTexture(SDL_Texture* texture);
    void drawTexture(SDL_Texture* texture, const SDL_Rect& dest);
    void drawTexture(SDL_Texture* texture, const SDL_Rect& source, const SDL_Rect& dest);
    void drawTextureRotated(SDL_Texture* texture, const SDL_Rect& dest, double angleDegrees);
    void drawTextureRotated(SDL_Texture* texture, const SDL_Rect& dest, double angleDegrees, SDL_FlipMode flip);

private:
    SDL_Renderer* sdlRenderer = nullptr;
    unsigned long long gdiplusToken = 0;
};
