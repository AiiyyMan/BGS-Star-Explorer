/* Shared by the game files: every game ends the same way and can flash a
 * short message. Only one game runs at a time, so they share this state. */
#ifndef GAME_H
#define GAME_H

#include "cs.h"

static int lvl, stars, fin_t, t0, shields, msg_t;
static const char *msg;

static void game_begin(int level)
{
    lvl = level;
    stars = 0;
    shields = 3;
    msg = 0;
    t0 = g_frame;
}

static void say(const char *m)
{
    msg = m;
    msg_t = g_frame;
}

static void finish(int s)
{
    if (stars)
        return;
    stars = s < 1 ? 1 : s > 3 ? 3 : s;
    fin_t = g_frame;
}

/* stars once the ending has been on screen for a moment */
static int result(void) { return stars && g_frame - fin_t > 55 ? stars : 0; }

static inline int ticks(void) { return g_frame - t0; }  /* frames played */
#define TT ((float)ticks() / 30.0f)              /* seconds played */

/* the flashed message, in a box so it reads over anything */
static void draw_msg(int y)
{
    int w;
    if (!msg || g_frame - msg_t > 50)
        return;
    w = gfx_textw(msg, 1) + 12;
    gfx_rect(160 - w / 2, y - 4, w, 15, C_NAVY);
    gfx_frame(160 - w / 2, y - 4, w, 15, C_YEL);
    gfx_text_center(160, y, msg, C_WHITE, 1);
}

static inline float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

#endif
