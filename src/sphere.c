/* Spinning planets: a surface picture wrapped round a shaded ball. */
#include "cs.h"

#include <stdlib.h>

#define TW 256
#define TH 128

static uint16_t *tex[T_COUNT];

static float h3(int x, int y, int z)
{
    uint32_t n = (uint32_t)x * 374761393u ^ (uint32_t)y * 668265263u ^
                 (uint32_t)z * 1274126177u;
    n = (n ^ (n >> 15)) * 2246822519u;
    n = (n ^ (n >> 13)) * 3266489917u;
    return (float)((n ^ (n >> 16)) >> 8) / 16777216.0f;
}

static float lerp(float a, float b, float t) { return a + (b - a) * t; }

static float n3(float x, float y, float z)
{
    int xi = (int)floorf(x), yi = (int)floorf(y), zi = (int)floorf(z);
    float a = x - (float)xi, b = y - (float)yi, c = z - (float)zi;
    a = a * a * (3 - 2 * a);
    b = b * b * (3 - 2 * b);
    c = c * c * (3 - 2 * c);
    return lerp(lerp(lerp(h3(xi, yi, zi), h3(xi + 1, yi, zi), a),
                     lerp(h3(xi, yi + 1, zi), h3(xi + 1, yi + 1, zi), a), b),
                lerp(lerp(h3(xi, yi, zi + 1), h3(xi + 1, yi, zi + 1), a),
                     lerp(h3(xi, yi + 1, zi + 1), h3(xi + 1, yi + 1, zi + 1),
                          a), b), c);
}

static float fbm(float x, float y, float z)
{
    return n3(x, y, z) * .6f + n3(x * 2.1f + 7, y * 2.1f, z * 2.1f) * .28f +
           n3(x * 4.3f, y * 4.3f + 3, z * 4.3f) * .12f;
}

typedef struct { float r, g, b; } Col;

static Col col(float r, float g, float b) { Col c = { r, g, b }; return c; }

static Col mix(Col a, Col b, float t)
{
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    return col(lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t));
}

/* how far round the planet from longitude l0, -pi .. pi */
static float dlon(float lon, float l0)
{
    float d = lon - l0;
    while (d > PI) d -= TAU;
    while (d < -PI) d += TAU;
    return d;
}

static Col surface(int t, float X, float Y, float Z, float lon)
{
    float n, d, e;
    Col c;

    switch (t) {
    case T_SUN:
        n = fbm(X * 3.5f, Y * 3.5f, Z * 3.5f);
        return mix(col(255, 150, 30), col(255, 235, 120), n * 1.5f - .2f);
    case T_MERCURY:
        n = fbm(X * 3, Y * 3, Z * 3);
        c = mix(col(120, 112, 104), col(176, 168, 158), n);
        if (n3(X * 8, Y * 8, Z * 8) > .74f)
            c = mix(c, col(70, 66, 62), .7f);
        return c;
    case T_VENUS:
        n = n3(X * 2 + Y * 3, Y * 5, Z * 2 - Y * 3);
        return mix(col(214, 170, 92), col(246, 226, 160), n);
    case T_EARTH:
        if (fabsf(Y) > .9f)
            return col(240, 246, 250);
        n = fbm(X * 2.1f + 5, Y * 2.1f, Z * 2.1f);
        if (n > .53f)
            c = n > .64f ? col(196, 170, 104)
                         : mix(col(40, 150, 70), col(90, 170, 80),
                               (n - .53f) * 8);
        else
            c = mix(col(20, 60, 150), col(40, 110, 200), n * 1.8f);
        if (n3(X * 3.2f + 9, Y * 5, Z * 3.2f) > .68f)
            c = mix(c, col(250, 250, 250), .8f);
        return c;
    case T_MOON:
        n = fbm(X * 2.2f, Y * 2.2f, Z * 2.2f);
        c = n < .44f ? col(112, 112, 120) : col(196, 196, 200);
        if (n3(X * 9, Y * 9, Z * 9) > .8f)
            c = mix(c, col(90, 90, 96), .6f);
        return c;
    case T_MARS:
        if (Y < -.86f)
            return col(244, 240, 236);
        n = fbm(X * 2.4f, Y * 2.4f, Z * 2.4f);
        return mix(col(206, 98, 52), col(128, 56, 34), (n - .42f) * 4);
    case T_CERES:
        n = fbm(X * 3, Y * 3, Z * 3);
        return mix(col(110, 106, 100), col(160, 154, 146), n);
    case T_JUPITER: {
        static const float pal[7][3] = {
            { 214, 178, 134 }, { 168, 112, 72 }, { 232, 208, 170 },
            { 150, 96, 64 }, { 224, 190, 150 }, { 236, 220, 190 },
            { 176, 124, 84 } };
        int i = (int)(Y * 6.5f + (n3(X * 3, Y * 10, Z * 3) - .5f) * .9f + 20) % 7;
        c = col(pal[i][0], pal[i][1], pal[i][2]);
        d = dlon(lon, 1.2f);
        e = (d / .5f) * (d / .5f) + ((Y - .3f) / .14f) * ((Y - .3f) / .14f);
        if (e < 1)
            c = e < .5f ? col(196, 70, 44) : col(214, 104, 66);
        return c;
    }
    case T_SATURN: {
        static const float pal[4][3] = { { 226, 200, 140 }, { 210, 180, 120 },
                                         { 236, 214, 160 }, { 200, 170, 112 } };
        int i = (int)(Y * 5 + (n3(X * 2, Y * 8, Z * 2) - .5f) * .5f + 20) % 4;
        return col(pal[i][0], pal[i][1], pal[i][2]);
    }
    case T_URANUS:
        return mix(col(150, 222, 226), col(118, 198, 210), fabsf(Y));
    case T_NEPTUNE:
        c = mix(col(44, 84, 210), col(30, 56, 160), fabsf(Y) * 1.1f);
        d = dlon(lon, .8f);
        e = (d / .42f) * (d / .42f) + ((Y - .25f) / .13f) * ((Y - .25f) / .13f);
        if (e < 1)
            c = col(18, 30, 96);
        if (n3(X * 2, Y * 16, Z * 2) > .8f)
            c = mix(c, col(236, 242, 255), .75f);
        return c;
    default: { /* T_PLUTO, with its heart */
        float x, y, q;
        n = fbm(X * 2.5f, Y * 2.5f, Z * 2.5f);
        c = mix(col(186, 150, 116), col(120, 84, 64), n * 1.6f - .2f);
        if (Y < -.6f)
            c = mix(c, col(84, 56, 48), .6f);
        d = dlon(lon, 1.0f);
        x = d / .62f * 1.25f;
        y = -(Y - .12f) / .52f * 1.25f + .25f;
        q = x * x + y * y - 1;
        if (q * q * q - x * x * y * y * y < 0)
            c = col(244, 230, 206);
        return c;
    }
    }
}

static const uint16_t *texture(int t)
{
    if (!tex[t]) {
        uint16_t *p = malloc(TW * TH * sizeof *p);
        if (!p)
            return 0;
        for (int v = 0; v < TH; v++) {
            float Y = ((float)v + .5f) / TH * 2 - 1;
            float r = sqrtf(1 - Y * Y);
            for (int u = 0; u < TW; u++) {
                float lon = ((float)u + .5f) / TW * TAU - PI;
                Col c = surface(t, r * sinf(lon), Y, r * cosf(lon), lon);
                p[v * TW + u] = RGB((int)c.r, (int)c.g, (int)c.b);
            }
        }
        tex[t] = p;
    }
    return tex[t];
}

void sphere(int cx, int cy, int R, int t, float rot, float tilt, int unlit)
{
    const uint16_t *tx = texture(t);
    float ct = cosf(tilt), st = sinf(tilt), inv = 1.0f / (float)R;
    float uoff = rot / TAU * TW;

    if (!tx || R < 1)
        return;
    for (int y = -R; y <= R; y++) {
        for (int x = -R; x <= R; x++) {
            float dx = (float)x * inv, dy = (float)y * inv;
            float d2 = dx * dx + dy * dy, nz, bx, by, lon, sh;
            int u, v;
            uint16_t p;
            if (d2 > 1)
                continue;
            nz = sqrtf(1 - d2);
            bx = dx * ct + dy * st;
            by = -dx * st + dy * ct;
            lon = atan2f(bx, nz);
            u = (int)((lon + PI) / TAU * TW + uoff) & (TW - 1);
            v = (int)((by + 1) * .5f * (TH - 1));
            p = tx[v * TW + u];
            if (!unlit) {
                int s;
                sh = -dx * .55f - dy * .35f + nz * .76f;
                if (sh < 0)
                    sh = 0;
                s = (int)((.13f + .87f * sh) * 256);
                p = (uint16_t)(((((p >> 11) * s) >> 8) << 11) |
                               (((((p >> 5) & 63) * s) >> 8) << 5) |
                               (((p & 31) * s) >> 8));
            }
            gfx_px(cx + x, cy + y, p);
        }
    }
}

void rings(int cx, int cy, int R, float sq, float tilt, int kind, int front)
{
    int half = (int)((float)R * 2.4f) + 1;
    float ct = cosf(tilt), st = sinf(tilt), inv = 1.0f / (float)R;

    for (int y = -half; y <= half; y++) {
        for (int x = -half; x <= half; x++) {
            float u = (float)x * ct + (float)y * st;
            float v = (-(float)x * st + (float)y * ct) / sq;
            float rad;
            int c;
            if ((v >= 0) != (front != 0))
                continue;
            rad = sqrtf(u * u + v * v) * inv;
            if (kind == RING_SATURN) {
                int w;
                if (rad < 1.28f || rad > 2.28f)
                    continue;
                if ((rad > 1.93f && rad < 2.0f) ||
                    (rad > 2.15f && rad < 2.17f))
                    continue;
                if (rad < 1.52f) {
                    gfx_px(cx + x, cy + y, RGB(112, 98, 74));
                    continue;
                }
                w = (int)(sinf(rad * 70) * 12);
                c = rad < 1.93f ? RGB(226 + w, 200 + w, 150 + w)
                                : RGB(196 + w, 172 + w, 128 + w);
                gfx_px(cx + x, cy + y, (uint16_t)c);
            } else {
                if (fabsf(rad - 1.62f) < .014f || fabsf(rad - 1.72f) < .014f ||
                    fabsf(rad - 1.86f) < .022f)
                    gfx_px(cx + x, cy + y, RGB(150, 170, 190));
            }
        }
    }
}

void orbiter(int cx, int cy, float rx, float ry, float tilt, float a, int r,
             uint16_t col, int front)
{
    float s = sinf(a), c = cosf(a), x = c * rx, y = s * ry;
    if ((s >= 0) != (front != 0))
        return;
    gfx_circ(cx + (int)(x * cosf(tilt) - y * sinf(tilt)),
             cy + (int)(x * sinf(tilt) + y * cosf(tilt)), r, col);
}
