#include "BitmapFont.h"

#include <cctype>
#include <cstring>

namespace {
const unsigned char kBlank[7] = {0, 0, 0, 0, 0, 0, 0};
const unsigned char kQuestion[7] = {14, 17, 1, 2, 4, 0, 4};
}

const unsigned char* BitmapFont::glyph(char c) {
    static const unsigned char A[7] = {14, 17, 17, 31, 17, 17, 17};
    static const unsigned char B[7] = {30, 17, 17, 30, 17, 17, 30};
    static const unsigned char C[7] = {14, 17, 16, 16, 16, 17, 14};
    static const unsigned char D[7] = {30, 17, 17, 17, 17, 17, 30};
    static const unsigned char E[7] = {31, 16, 16, 30, 16, 16, 31};
    static const unsigned char F[7] = {31, 16, 16, 30, 16, 16, 16};
    static const unsigned char G[7] = {14, 17, 16, 23, 17, 17, 14};
    static const unsigned char H[7] = {17, 17, 17, 31, 17, 17, 17};
    static const unsigned char I[7] = {14, 4, 4, 4, 4, 4, 14};
    static const unsigned char J[7] = {1, 1, 1, 1, 17, 17, 14};
    static const unsigned char K[7] = {17, 18, 20, 24, 20, 18, 17};
    static const unsigned char L[7] = {16, 16, 16, 16, 16, 16, 31};
    static const unsigned char M[7] = {17, 27, 21, 21, 17, 17, 17};
    static const unsigned char N[7] = {17, 25, 21, 19, 17, 17, 17};
    static const unsigned char O[7] = {14, 17, 17, 17, 17, 17, 14};
    static const unsigned char P[7] = {30, 17, 17, 30, 16, 16, 16};
    static const unsigned char Q[7] = {14, 17, 17, 17, 21, 18, 13};
    static const unsigned char R[7] = {30, 17, 17, 30, 20, 18, 17};
    static const unsigned char S[7] = {15, 16, 16, 14, 1, 1, 30};
    static const unsigned char T[7] = {31, 4, 4, 4, 4, 4, 4};
    static const unsigned char U[7] = {17, 17, 17, 17, 17, 17, 14};
    static const unsigned char V[7] = {17, 17, 17, 17, 17, 10, 4};
    static const unsigned char W[7] = {17, 17, 17, 21, 21, 21, 10};
    static const unsigned char X[7] = {17, 17, 10, 4, 10, 17, 17};
    static const unsigned char Y[7] = {17, 17, 10, 4, 4, 4, 4};
    static const unsigned char Z[7] = {31, 1, 2, 4, 8, 16, 31};
    static const unsigned char D0[7] = {14, 17, 19, 21, 25, 17, 14};
    static const unsigned char D1[7] = {4, 12, 4, 4, 4, 4, 14};
    static const unsigned char D2[7] = {14, 17, 1, 2, 4, 8, 31};
    static const unsigned char D3[7] = {30, 1, 1, 14, 1, 1, 30};
    static const unsigned char D4[7] = {2, 6, 10, 18, 31, 2, 2};
    static const unsigned char D5[7] = {31, 16, 16, 30, 1, 1, 30};
    static const unsigned char D6[7] = {14, 16, 16, 30, 17, 17, 14};
    static const unsigned char D7[7] = {31, 1, 2, 4, 8, 8, 8};
    static const unsigned char D8[7] = {14, 17, 17, 14, 17, 17, 14};
    static const unsigned char D9[7] = {14, 17, 17, 15, 1, 1, 14};
    static const unsigned char Colon[7] = {0, 4, 4, 0, 4, 4, 0};
    static const unsigned char Slash[7] = {1, 1, 2, 4, 8, 16, 16};
    static const unsigned char Dash[7] = {0, 0, 0, 31, 0, 0, 0};
    static const unsigned char Percent[7] = {24, 25, 2, 4, 8, 19, 3};
    static const unsigned char Dot[7] = {0, 0, 0, 0, 0, 12, 12};

    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    switch (c) {
    case 'A': return A;
    case 'B': return B;
    case 'C': return C;
    case 'D': return D;
    case 'E': return E;
    case 'F': return F;
    case 'G': return G;
    case 'H': return H;
    case 'I': return I;
    case 'J': return J;
    case 'K': return K;
    case 'L': return L;
    case 'M': return M;
    case 'N': return N;
    case 'O': return O;
    case 'P': return P;
    case 'Q': return Q;
    case 'R': return R;
    case 'S': return S;
    case 'T': return T;
    case 'U': return U;
    case 'V': return V;
    case 'W': return W;
    case 'X': return X;
    case 'Y': return Y;
    case 'Z': return Z;
    case '0': return D0;
    case '1': return D1;
    case '2': return D2;
    case '3': return D3;
    case '4': return D4;
    case '5': return D5;
    case '6': return D6;
    case '7': return D7;
    case '8': return D8;
    case '9': return D9;
    case ':': return Colon;
    case '/': return Slash;
    case '-': return Dash;
    case '%': return Percent;
    case '.': return Dot;
    case ' ': return kBlank;
    default: return kQuestion;
    }
}

void BitmapFont::drawText(SDL_Renderer* renderer, int x, int y, const char* text, SDL_Color color, int scale) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

    int cursorX = x;
    const int len = static_cast<int>(std::strlen(text));
    for (int i = 0; i < len; ++i) {
        const unsigned char* rows = glyph(text[i]);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if ((rows[row] & (1 << (4 - col))) != 0) {
                    SDL_FRect pixel{
                        static_cast<float>(cursorX + col * scale),
                        static_cast<float>(y + row * scale),
                        static_cast<float>(scale),
                        static_cast<float>(scale)
                    };
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }
        cursorX += 6 * scale;
    }
}

int BitmapFont::textWidth(const char* text, int scale) {
    return static_cast<int>(std::strlen(text)) * 6 * scale;
}
