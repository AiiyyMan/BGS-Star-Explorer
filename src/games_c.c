/* Beyond Pluto: Voyager's golden record and the planets of TRAPPIST-1. */
#include "app.h"
#include "game.h"

/* ================= Voyager: The golden record ================= */

#define ITEMS 8
static const char *v_item[ITEMS] = {
    "A HELLO FROM YOU", "WHALE SONG", "A MAP TO EARTH", "YOUR BEST MUSIC",
    "A PHOTO OF HOME", "RAIN AND THUNDER", "A BABY LAUGHING",
    "YOUR HEARTBEAT" };
static int v_cur, v_mask;

static int v_count(void)
{
    int n = 0;
    for (int i = 0; i < ITEMS; i++)
        n += (v_mask >> i) & 1;
    return n;
}

static void voy_start(int level)
{
    game_begin(level);
    v_cur = v_mask = 0;
}

static void voy_key(int k)
{
    int nav = key_nav(k);
    if (stars)
        return;
    if (nav == K_UP && v_cur > 0) v_cur--;
    else if (nav == K_DOWN && v_cur < ITEMS - 1) v_cur++;
    else if (k == K_ENTER) {
        if ((v_mask >> v_cur) & 1)
            v_mask &= ~(1 << v_cur);
        else if (v_count() < 5)
            v_mask |= 1 << v_cur;
        else
            say("THE RECORD IS FULL. TAKE ONE OFF FIRST");
    } else if (k == ' ') {
        if (v_count() == 5) {
            g_record = v_mask;
            say("YOUR RECORD IS ON ITS WAY TO THE STARS!");
            finish(3);
        } else {
            say("PICK FIVE THINGS FIRST");
        }
    }
}

static void voy_update(void) {}

static void voy_render(void)
{
    const int cx = 64, cy = 86;
    float a = NOW * .8f;
    char buf[40];

    gfx_clear(C_SPACE);
    draw_stars(31, 3);
    gfx_circ(cx, cy, 50, RGB(138, 106, 20));
    gfx_circ(cx, cy, 48, RGB(232, 184, 48));
    for (int r = 44; r > 14; r -= 4)
        gfx_ell(cx, cy, r, r, RGB(184, 138, 24), 0);
    gfx_circ(cx, cy, 12, RGB(248, 220, 112));
    gfx_circ(cx, cy, 3, C_SPACE);
    gfx_line(cx, cy, cx + (int)(cosf(a) * 46), cy + (int)(sinf(a) * 46),
             RGB(255, 242, 160));
    gfx_text(128, 16, "WHAT WILL YOU SEND?", C_WHITE, 1);
    for (int i = 0; i < ITEMS; i++) {
        int y = 30 + i * 14, on = (v_mask >> i) & 1;
        if (i == v_cur)
            gfx_frame(124, y - 4, 190, 14, C_YEL);
        gfx_frame(130, y - 1, 9, 9, C_DIM);
        if (on)
            gfx_rect(132, y + 1, 5, 5, C_GREEN);
        gfx_text(146, y, v_item[i], on ? C_WHITE : C_DIM, 1);
    }
    snprintf(buf, sizeof buf, "%d OF 5 CHOSEN", v_count());
    gfx_text(128, 146, buf, C_CYAN, 1);
    if (v_count() == 5 && (g_frame / 10) % 2)
        gfx_text_right(314, 146, "SPACE: LAUNCH!", C_YEL, 1);
    draw_msg(74);
    draw_hud("THE GOLDEN RECORD", "NO WRONG ANSWERS",
             "UP / DOWN: MOVE   ENTER: PICK   SPACE: LAUNCH");
}

const Game game_voyager = { voy_start, voy_key, voy_update, voy_render,
                            result };

/* ================= TRAPPIST-1: Just right ================= */

static int t_sel, t_found, t_wrong, t_mark[7]; /* 1 right, 2 wrong */

static int in_zone(int i) { return i >= 3 && i <= 5; } /* planets e, f, g */

static void trap_start(int level)
{
    game_begin(level);
    t_sel = 3;
    t_found = t_wrong = 0;
    memset(t_mark, 0, sizeof t_mark);
    t_sel = 0;
}

static void trap_key(int k)
{
    k = key_nav(k);
    if (stars)
        return;
    if (k == K_LEFT && t_sel > 0) t_sel--;
    else if (k == K_RIGHT && t_sel < 6) t_sel++;
    else if ((k == K_ENTER || k == ' ') && !t_mark[t_sel]) {
        if (in_zone(t_sel)) {
            t_mark[t_sel] = 1;
            say("JUST RIGHT! WATER COULD BE LIQUID");
            if (++t_found >= 3)
                finish(t_wrong == 0 ? 3 : t_wrong <= 2 ? 2 : 1);
        } else {
            t_mark[t_sel] = 2;
            t_wrong++;
            say(t_sel < 3 ? "TOO HOT: WATER BOILS AWAY"
                          : "TOO COLD: WATER FREEZES");
        }
    }
}

static void trap_update(void) {}

static void trap_render(void)
{
    static const uint16_t col[7] = {
        RGB(216, 100, 44), RGB(224, 138, 60), RGB(184, 160, 112),
        RGB(58, 138, 208), RGB(74, 168, 160), RGB(138, 176, 200),
        RGB(220, 232, 244) };
    static const int size[7] = { 7, 7, 5, 6, 7, 7, 5 };
    char buf[24];

    gfx_clear(C_SPACE);
    draw_stars(37, 0);
    if (stars) { /* show the zone once it has been found */
        gfx_rect(160, 44, 116, 74, RGB(14, 58, 38));
        gfx_frame(160, 44, 116, 74, RGB(47, 158, 74));
        gfx_text_center(218, 34, "JUST RIGHT", C_GREEN, 1);
    }
    gfx_text(46, 22, "HOT", C_HOT, 1);
    gfx_text_right(314, 22, "COLD", C_CYAN, 1);
    for (int i = 0; i < 30; i++) /* hot to cold, left to right */
        gfx_rect(70 + i * 7, 25, 5, 1, RGB(255 - i * 6, 122, 90 + i * 5));
    gfx_circ(-6, 84, 44, RGB(90, 20, 8));
    gfx_circ(-6, 84, 38, RGB(216, 58, 28));
    gfx_circ(-6, 84, 30, RGB(255, 122, 74));
    for (int i = 0; i < 7; i++) {
        int x = 62 + i * 39, y = 80 + (int)(sinf(NOW * 1.2f + (float)i) * 3);
        char s[2] = { (char)('B' + i), 0 };
        gfx_circ(x, y, size[i], col[i]);
        gfx_blend(x - size[i] / 2, y - size[i] / 2, 2, 2, C_WHITE, 128);
        gfx_text_center(x + 1, 100, s, C_DIM, 1);
        if (t_mark[i] == 1)
            gfx_text_center(x + 1, 110, "YES", C_GREEN, 1);
        else if (t_mark[i] == 2)
            gfx_text_center(x + 1, 110, i < 3 ? "HOT" : "COLD", C_HOT, 1);
        if (i == t_sel && !stars) {
            gfx_frame(x - 12, y - 12, 25, 25, C_YEL);
            gfx_text(x - 2, 58, "*", C_YEL, 1);
        }
    }
    gfx_text_center(160, 128, "WHERE COULD WATER BE LIQUID?", C_WHITE, 1);
    if (stars)
        say("YOU FOUND ALL THREE!");
    draw_msg(142);
    snprintf(buf, sizeof buf, "FOUND %d/3", t_found);
    draw_hud("JUST RIGHT", buf, "LEFT / RIGHT: MOVE   ENTER: CHOOSE");
}

const Game game_trappist = { trap_start, trap_key, trap_update, trap_render,
                             result };
