/* Bits every screen uses: random numbers, star fields, small sprites. */
#include "cs.h"

int g_frame;

static unsigned rs = 2463534242u;

void rnd_seed(unsigned s) { rs = s ? s : 1; }

unsigned rnd(void)
{
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

int rnd_n(int n) { return n > 0 ? (int)(rnd() % (unsigned)n) : 0; }
float rnd_f(void) { return (float)(rnd() >> 8) / 16777216.0f; }

float hashf(int n)
{
    uint32_t h = (uint32_t)n;
    h = (h ^ (h >> 15)) * 2246822519u;
    h = (h ^ (h >> 13)) * 3266489917u;
    return (float)((h ^ (h >> 16)) >> 8) / 16777216.0f;
}

void draw_stars(int seed, float drift)
{
    for (int i = 0; i < 70; i++) {
        float x = hashf(seed * 977 + i * 3) * SW;
        float y = hashf(seed * 977 + i * 3 + 1) * SH;
        float b = hashf(seed * 977 + i * 3 + 2);
        if (drift != 0) {
            x = fmodf(x - NOW * drift * (.3f + b), SW);
            if (x < 0)
                x += SW;
        }
        gfx_px((int)x, (int)y,
               b > .8f ? (sinf(NOW * 2 + (float)i) > .9f ? C_WHITE
                                                         : RGB(207, 214, 255))
               : b > .4f ? RGB(111, 120, 168) : RGB(58, 66, 112));
    }
}

void draw_ship(int x, int y)
{
    int f = (g_frame / 2) % 3;
    gfx_rect(x - 6, y - 3, 12, 6, RGB(223, 230, 240));
    gfx_rect(x + 6, y - 2, 2, 4, RGB(223, 230, 240));
    gfx_rect(x + 8, y - 1, 2, 2, C_RED);
    gfx_rect(x - 8, y - 5, 5, 2, C_RED);
    gfx_rect(x - 8, y + 3, 5, 2, C_RED);
    gfx_rect(x, y - 1, 3, 2, C_CYAN);
    gfx_rect(x - 10 - f * 2, y - 1, 4 + f * 2, 2, C_ORANGE);
    gfx_rect(x - 8 - f, y - 1, 2 + f, 2, RGB(255, 242, 160));
}

void draw_rock(int x, int y, int r, uint16_t col, int seed)
{
    int k = r * 3 / 10;
    gfx_circ(x, y, r, col);
    for (int i = 0; i < 3; i++) {
        float a = hashf(seed * 31 + i) * TAU;
        int rr = r * 6 / 10;
        gfx_circ(x + (int)(cosf(a) * (float)r * .6f),
                 y + (int)(sinf(a) * (float)r * .6f), rr < 1 ? 1 : rr, col);
    }
    if (k > 0)
        gfx_blend(x - k, y - k, k, k, 0, 64);
}

void draw_nova(int x, int y, int sc)
{
    static const char *art[] = {
        "...wwwwww...", "..wwwwwwww..", ".wwvvvvvvww.", ".wvsssssshw.",
        ".wvskssksvw.", ".wvssssssvw.", ".wvssmmssvw.", ".wwvvvvvvww.",
        "..wwwwwwww..", ".oooowwoooo.", "oooooyyooooo", "ooo.oooo.ooo",
        "....oooo....", "...oo..oo..." };
    for (int r = 0; r < 14; r++)
        for (int c = 0; c < 12; c++) {
            uint16_t col;
            switch (art[r][c]) {
            case 'w': col = RGB(232, 238, 245); break;
            case 'v': col = RGB(27, 42, 74); break;
            case 's': col = RGB(192, 132, 86); break;
            case 'k': col = RGB(22, 22, 28); break;
            case 'm': col = RGB(122, 59, 42); break;
            case 'o': col = RGB(240, 138, 36); break;
            case 'y': col = C_YEL; break;
            case 'h': col = C_WHITE; break;
            default: continue;
            }
            gfx_rect(x + c * sc, y + r * sc, sc, sc, col);
        }
}

void draw_hud(const char *title, const char *right, const char *hint)
{
    gfx_rect(0, 0, SW, 11, C_NAVY);
    gfx_text(4, 2, title, C_CYAN, 1);
    if (right)
        gfx_text_right(316, 2, right, C_YEL, 1);
    gfx_rect(0, 159, SW, 11, C_NAVY);
    gfx_text_center(160, 161, hint, C_DIM, 1);
}

void draw_bar(int x, int y, int w, int h, float frac, uint16_t col)
{
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    gfx_frame(x, y, w, h, C_DIM);
    gfx_rect(x + 2, y + 2, (int)((float)(w - 4) * frac), h - 4, col);
}

const char *hearts(int n)
{
    static const char *h[] = { "", "^", "^^", "^^^" };
    return h[n < 0 ? 0 : n > 3 ? 3 : n];
}

int key_nav(int k)
{
    switch (k) {
    case 'F': return K_UP;
    case 'X': return K_DOWN;
    case 'Z': return K_LEFT;
    case 'C': return K_RIGHT;
    default: return k;
    }
}

int held_up(void) { return plat_held(K_UP) || plat_held('F'); }
int held_down(void) { return plat_held(K_DOWN) || plat_held('X'); }
int held_left(void) { return plat_held(K_LEFT) || plat_held('Z'); }
int held_right(void) { return plat_held(K_RIGHT) || plat_held('C'); }
int held_fire(void) { return plat_held(' '); }
