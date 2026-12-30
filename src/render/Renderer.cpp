#include "Renderer.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <cmath>
#include <string>

#include "BitmapFont.h"

#ifdef _MSC_VER
#pragma comment(lib, "Gdiplus.lib")
#endif

namespace {
SDL_Texture* textureFromGdiplusBitmap(SDL_Renderer* renderer, Gdiplus::Bitmap& bitmap) {
    const int width = static_cast<int>(bitmap.GetWidth());
    const int height = static_cast<int>(bitmap.GetHeight());
    if (width <= 0 || height <= 0) {
        return nullptr;
    }

    Gdiplus::Rect lockRect(0, 0, width, height);
    Gdiplus::BitmapData data{};
    if (bitmap.LockBits(&lockRect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
        return nullptr;
    }

    SDL_Texture* texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_BGRA32,
        SDL_TEXTUREACCESS_STATIC,
        width,
        height
    );

    if (texture && (!SDL_UpdateTexture(texture, nullptr, data.Scan0, data.Stride) ||
                    !SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND))) {
        SDL_DestroyTexture(texture);
        texture = nullptr;
    }

    bitmap.UnlockBits(&data);
    return texture;
}
}

Renderer::Renderer(SDL_Renderer* renderer)
    : sdlRenderer(renderer) {
    Gdiplus::GdiplusStartupInput input{};
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok) {
        gdiplusToken = static_cast<unsigned long long>(token);
    }
}

Renderer::~Renderer() {
    if (gdiplusToken != 0) {
        Gdiplus::GdiplusShutdown(static_cast<ULONG_PTR>(gdiplusToken));
        gdiplusToken = 0;
    }
}

void Renderer::clear(SDL_Color color) {
    SDL_SetRenderDrawColor(sdlRenderer, color.r, color.g, color.b, color.a);
    SDL_RenderClear(sdlRenderer);
}

void Renderer::present() {
    SDL_RenderPresent(sdlRenderer);
}

void Renderer::fillRect(const SDL_Rect& rect, SDL_Color color) {
    SDL_SetRenderDrawColor(sdlRenderer, color.r, color.g, color.b, color.a);
    const SDL_FRect frect{
        static_cast<float>(rect.x),
        static_cast<float>(rect.y),
        static_cast<float>(rect.w),
        static_cast<float>(rect.h)
    };
    SDL_RenderFillRect(sdlRenderer, &frect);
}

void Renderer::drawRect(const SDL_Rect& rect, SDL_Color color) {
    SDL_SetRenderDrawColor(sdlRenderer, color.r, color.g, color.b, color.a);
    const SDL_FRect frect{
        static_cast<float>(rect.x),
        static_cast<float>(rect.y),
        static_cast<float>(rect.w),
        static_cast<float>(rect.h)
    };
    SDL_RenderRect(sdlRenderer, &frect);
}

void Renderer::drawLine(int x1, int y1, int x2, int y2, SDL_Color color) {
    SDL_SetRenderDrawColor(sdlRenderer, color.r, color.g, color.b, color.a);
    SDL_RenderLine(
        sdlRenderer,
        static_cast<float>(x1),
        static_cast<float>(y1),
        static_cast<float>(x2),
        static_cast<float>(y2)
    );
}

void Renderer::drawCircle(int centerX, int centerY, int radius, SDL_Color color) {
    SDL_SetRenderDrawColor(sdlRenderer, color.r, color.g, color.b, color.a);
    int previousX = centerX + radius;
    int previousY = centerY;
    for (int i = 1; i <= 64; ++i) {
        const double angle = static_cast<double>(i) * 6.283185307179586 / 64.0;
        const int x = centerX + static_cast<int>(std::cos(angle) * radius);
        const int y = centerY + static_cast<int>(std::sin(angle) * radius);
        SDL_RenderLine(
            sdlRenderer,
            static_cast<float>(previousX),
            static_cast<float>(previousY),
            static_cast<float>(x),
            static_cast<float>(y)
        );
        previousX = x;
        previousY = y;
    }
}

void Renderer::fillCircle(int centerX, int centerY, int radius, SDL_Color color) {
    SDL_SetRenderDrawColor(sdlRenderer, color.r, color.g, color.b, color.a);
    for (int dy = -radius; dy <= radius; ++dy) {
        const int dx = static_cast<int>(std::sqrt(static_cast<double>(radius * radius - dy * dy)));
        SDL_RenderLine(
            sdlRenderer,
            static_cast<float>(centerX - dx),
            static_cast<float>(centerY + dy),
            static_cast<float>(centerX + dx),
            static_cast<float>(centerY + dy)
        );
    }
}

void Renderer::drawText(int x, int y, const char* text, SDL_Color color, int scale) {
    BitmapFont::drawText(sdlRenderer, x, y, text, color, scale);
}

SDL_Texture* Renderer::loadTexture(const char* path) {
    if (!path || gdiplusToken == 0) {
        return nullptr;
    }

    const std::string narrowPath(path);
    const std::wstring widePath(narrowPath.begin(), narrowPath.end());
    Gdiplus::Bitmap bitmap(widePath.c_str());
    if (bitmap.GetLastStatus() != Gdiplus::Ok) {
        return nullptr;
    }

    return textureFromGdiplusBitmap(sdlRenderer, bitmap);
}

void Renderer::destroyTexture(SDL_Texture* texture) {
    if (texture) {
        SDL_DestroyTexture(texture);
    }
}

void Renderer::drawTexture(SDL_Texture* texture, const SDL_Rect& dest) {
    if (!texture) {
        return;
    }

    const SDL_FRect frect{
        static_cast<float>(dest.x),
        static_cast<float>(dest.y),
        static_cast<float>(dest.w),
        static_cast<float>(dest.h)
    };
    SDL_RenderTexture(sdlRenderer, texture, nullptr, &frect);
}

void Renderer::drawTexture(SDL_Texture* texture, const SDL_Rect& source, const SDL_Rect& dest) {
    if (!texture) {
        return;
    }

    const SDL_FRect sourceRect{
        static_cast<float>(source.x),
        static_cast<float>(source.y),
        static_cast<float>(source.w),
        static_cast<float>(source.h)
    };
    const SDL_FRect destRect{
        static_cast<float>(dest.x),
        static_cast<float>(dest.y),
        static_cast<float>(dest.w),
        static_cast<float>(dest.h)
    };
    SDL_RenderTexture(sdlRenderer, texture, &sourceRect, &destRect);
}

void Renderer::drawTextureRotated(SDL_Texture* texture, const SDL_Rect& dest, double angleDegrees) {
    drawTextureRotated(texture, dest, angleDegrees, SDL_FLIP_NONE);
}

void Renderer::drawTextureRotated(SDL_Texture* texture, const SDL_Rect& dest, double angleDegrees, SDL_FlipMode flip) {
    if (!texture) {
        return;
    }

    const SDL_FRect destRect{
        static_cast<float>(dest.x),
        static_cast<float>(dest.y),
        static_cast<float>(dest.w),
        static_cast<float>(dest.h)
    };
    SDL_RenderTextureRotated(
        sdlRenderer,
        texture,
        nullptr,
        &destRect,
        angleDegrees,
        nullptr,
        flip
    );
}
