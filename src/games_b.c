/* The outer stops you fly: the asteroid belt, Jupiter, Saturn, Uranus and
 * Neptune. */
#include "game.h"
#include "maths.h"

/* ================= Asteroid belt: Answer blaster ================= */

#define BELT_ROUNDS 10
static Sum b_sum;
static int b_lane, b_round, b_score, b_gap, b_zap, b_zap_lane, b_hit;
static float b_x;

static int lane_y(int i) { return 46 + i * 28; }

static void belt_round(void)
{
    maths_sum(&b_sum, lvl);
    b_x = 330;
    b_hit = -1;
}

static void belt_start(int level)
{
    game_begin(level);
    b_lane = 1;
    b_round = b_score = b_gap = b_zap = 0;
    belt_round();
}

static void belt_key(int k)
{
    k = key_nav(k);
    if (stars)
        return;
    if (k == K_UP && b_lane > 0) b_lane--;
    else if (k == K_DOWN && b_lane < 3) b_lane++;
    else if ((k == ' ' || k == K_ENTER) && !b_gap) {
        b_zap = 10;
        b_zap_lane = b_lane;
        b_hit = b_lane;
        if (b_lane == b_sum.right) {
            b_score++;
            say("YES!");
            b_gap = 35;
        } else {
            say("NOT THAT ONE. LOOK FOR THE GREEN ROCK");
            b_gap = 70;
        }
    }
}

static void belt_update(void)
{
    if (stars)
        return;
    if (b_zap)
        b_zap--;
    if (b_gap) {
        if (--b_gap == 0) {
            if (++b_round >= BELT_ROUNDS)
                finish(b_score >= 8 ? 3 : b_score >= 5 ? 2 : 1);
            else
                belt_round();
        }
        return;
    }
    b_x -= 1.0f + .3f * (float)lvl;
    if (b_x < 62) {
        say("TOO SLOW. LOOK FOR THE GREEN ROCK");
        b_gap = 70;
    }
}

static void belt_render(void)
{
    char buf[48];
    int sy = lane_y(b_lane);

    gfx_clear(C_SPACE);
    draw_stars(13, 12);
    for (int i = 0; i < 5; i++) {
        float x = fmodf((float)i * 77 - NOW * 30, 360);
        if (x < 0)
            x += 360;
        draw_rock((int)x - 20, 34 + i * 27, 2, RGB(74, 70, 62), i + 9);
    }
    snprintf(buf, sizeof buf, "%s = ?", b_sum.text);
    gfx_text_center(160, 14, buf, C_WHITE, 2);
    for (int i = 0; i < 4; i++) {
        int x = (int)b_x + (i % 2) * 22, y = lane_y(i);
        uint16_t col = RGB(140, 132, 120);
        if (b_gap && i == b_sum.right)
            col = C_GREEN; /* show the answer once the round is over */
        if (b_hit == i && i == b_sum.right) { /* blown to bits */
            float r = (float)(35 - b_gap) * 1.2f;
            for (int k = 0; k < 8; k++)
                gfx_rect(x + (int)(cosf((float)k * .785f) * r),
                         y + (int)(sinf((float)k * .785f) * r), 3, 3,
                         k % 2 ? C_YEL : C_WHITE);
            snprintf(buf, sizeof buf, "%d!", b_sum.opt[i]);
            gfx_text_center(x, y - 6, buf, C_GREEN, 2);
            continue;
        }
        draw_rock(x, y, 13, col, i + b_round * 4);
        snprintf(buf, sizeof buf, "%d", b_sum.opt[i]);
        gfx_text_center(x + 1, y - (strlen(buf) > 2 ? 3 : 6), buf, C_SPACE,
                        strlen(buf) > 2 ? 1 : 2);
    }
    draw_ship(30, sy);
    gfx_text(46, sy - 3, ">", C_DIM, 1);
    if (b_zap) {
        int x1 = (int)b_x + (b_zap_lane % 2) * 22 - 12;
        gfx_rect(42, lane_y(b_zap_lane) - 1, x1 > 42 ? x1 - 42 : 4, 2,
                 RGB(123, 255, 176));
    }
    draw_msg(150 - 4);
    snprintf(buf, sizeof buf, "ROCK %d/%d  HITS %d",
             b_round + 1 > BELT_ROUNDS ? BELT_ROUNDS : b_round + 1,
             BELT_ROUNDS, b_score);
    draw_hud("ANSWER BLASTER", buf, "UP / DOWN: AIM   SPACE: ZAP THE ANSWER");
}

const Game game_belt = { belt_start, belt_key, belt_update, belt_render,
                         result };

/* ================= Jupiter: Moon hop ================= */

#define JCX 20
#define JCY 88
#define GATE .12f
static const struct {
    const char *name, *fact;
    float r, speed;
    int size;
    uint16_t col;
} jm[4] = {
    { "IO", "MORE VOLCANOES THAN ANYWHERE ELSE", 92, 1.5f, 3,
      RGB(232, 208, 96) },
    { "EUROPA", "AN OCEAN HIDES UNDER ITS ICE", 138, 1.2f, 3,
      RGB(230, 230, 238) },
    { "GANYMEDE", "THE BIGGEST MOON OF ALL", 190, 1.0f, 5,
      RGB(168, 152, 128) },
    { "CALLISTO", "COVERED IN VERY OLD CRATERS", 244, .85f, 4,
      RGB(110, 102, 92) },
};
static int j_target, j_miss, j_jump, j_ok, j_card;

static void moon_pos(int i, float *x, float *y)
{
    float a = TT * jm[i].speed * (.8f + .15f * (float)lvl) + (float)i * 1.9f;
    *x = JCX + cosf(a) * jm[i].r;
    *y = JCY + sinf(a) * jm[i].r * .3f;
}

static void gate_pos(int i, float *x, float *y)
{
    float r = i < 0 ? 70 : jm[i].r;
    *x = JCX + cosf(GATE) * r;
    *y = JCY + sinf(GATE) * r * .3f;
}

static void jup_start(int level)
{
    game_begin(level);
    j_target = j_miss = j_jump = j_card = 0;
}

static void jup_key(int k)
{
    float mx, my, gx, gy;
    if (stars || j_jump || j_card || (k != ' ' && k != K_ENTER))
        return;
    moon_pos(j_target, &mx, &my);
    gate_pos(j_target, &gx, &gy);
    j_ok = fabsf(mx - gx) < 13 - 2 * (float)lvl && fabsf(my - gy) < 9;
    j_jump = 12;
}

static void jup_update(void)
{
    if (stars)
        return;
    if (j_jump && --j_jump == 0) {
        if (j_ok) {
            j_card = 85;
        } else {
            j_miss++;
            say("MISSED! WAIT FOR IT TO COME ROUND");
        }
    }
    if (j_card && --j_card == 0 && ++j_target >= 4) {
        j_target = 3;
        finish(j_miss <= 1 ? 3 : j_miss <= 4 ? 2 : 1);
    }
}

static void jup_render(void)
{
    float gx, gy, sx, sy;
    char buf[40];

    gfx_clear(C_SPACE);
    draw_stars(17, 0);
    for (int i = 0; i < 4; i++)
        gfx_ell(JCX, JCY, (int)jm[i].r, (int)(jm[i].r * .3f), C_LINE, 1);
    sphere(JCX, JCY, 62, T_JUPITER, NOW * .7f, .05f, 0);
    for (int i = 0; i < 4; i++) {
        float x, y;
        moon_pos(i, &x, &y);
        if (x < JCX + 20 && fabsf(y - JCY) < 20 && x > JCX - 62)
            continue; /* behind the planet */
        gfx_circ((int)x, (int)y, jm[i].size, jm[i].col);
        if (i == j_target && x > 70 && x < 250)
            gfx_text((int)x + jm[i].size + 3, (int)y - 3, jm[i].name, C_WHITE,
                     1);
        if (i == 0 && (g_frame / 6) % 2) /* Io's volcano */
            gfx_rect((int)x, (int)y - jm[i].size - 3, 1, 3, C_ORANGE);
    }
    gate_pos(j_target, &gx, &gy);
    gfx_frame((int)gx - 10, (int)gy - 10, 21, 21, C_GREEN);
    gate_pos(j_target - 1, &sx, &sy);
    if (j_jump) {
        float p = 1 - (float)j_jump / 12;
        sx += (gx - sx) * p;
        sy += (gy - sy) * p;
    } else if (j_card) {
        sx = gx;
        sy = gy;
    } else {
        for (int i = 1; i < 6; i++)
            gfx_px((int)(sx + (gx - sx) * (float)i / 6),
                   (int)(sy + (gy - sy) * (float)i / 6) - 8, C_GREEN);
    }
    draw_ship((int)sx, (int)sy - 9);
    snprintf(buf, sizeof buf, "JUMP WHEN %s", jm[j_target].name);
    gfx_text_center(214, 20, buf, C_WHITE, 1);
    gfx_text_center(214, 30, "IS IN THE GREEN BOX", C_WHITE, 1);
    if (j_card) { /* a close look at the moon just reached */
        const char *n = jm[j_target].name;
        gfx_rect(70, 44, 230, 84, C_NAVY);
        gfx_frame(70, 44, 230, 84, C_YEL);
        gfx_circ(110, 86, 28, jm[j_target].col);
        for (int i = 0; i < 9; i++) {
            float a = hashf(i + j_target * 20) * TAU;
            float r = hashf(i + j_target * 20 + 7) * 20;
            int x = 110 + (int)(cosf(a) * r), y = 86 + (int)(sinf(a) * r);
            if (j_target == 0)
                gfx_circ(x, y, 2, i % 2 ? C_RED : C_ORANGE);
            else if (j_target == 1)
                gfx_line(x - 6, y - 3, x + 7, y + 4, RGB(170, 140, 120));
            else
                gfx_circ_a(x, y, 3, 0, 70);
        }
        gfx_text(150, 56, n, C_YEL, 2);
        gfx_text_wrap(150, 80, 144, jm[j_target].fact, C_WHITE, 1, 0, 1);
    }
    if (stars)
        say("ALL FOUR MOONS VISITED!");
    draw_msg(140);
    snprintf(buf, sizeof buf, "MOON %d/4", j_target + 1);
    draw_hud("MOON HOP", buf, "SPACE: JUMP TO THE NEXT MOON");
}

const Game game_jupiter = { jup_start, jup_key, jup_update, jup_render,
                            result };

/* ================= Saturn: Ring dive ================= */

#define SAT_SECS 34
#define SAT_ICE 14
static float r_y;
static struct { float x, y, v; int r, live; } ice[SAT_ICE];
static int r_inv, r_next;

static void sat_start(int level)
{
    game_begin(level);
    r_y = 88;
    r_inv = 0;
    r_next = 30;
    memset(ice, 0, sizeof ice);
}

static void sat_key(int k) { (void)k; }

static void sat_hit(const char *why)
{
    if (r_inv)
        return;
    if (shields > 0)
        shields--;
    r_inv = 40;
    say(why);
}

static void sat_update(void)
{
    float prog = TT / SAT_SECS;

    if (stars)
        return;
    if (held_up()) r_y -= 2.4f;
    if (held_down()) r_y += 2.4f;
    r_y = clampf(r_y, 44, 130);
    if (r_inv)
        r_inv--;
    if (r_y < 53)
        sat_hit("TOO CLOSE TO THE RINGS!");
    if (r_y > 121)
        sat_hit("TOO CLOSE TO THE CLOUDS!");
    if (--r_next <= 0) {
        r_next = 17 - 2 * lvl - (int)(prog * 5);
        for (int i = 0; i < SAT_ICE; i++)
            if (!ice[i].live) {
                ice[i].live = 1;
                ice[i].x = 334;
                ice[i].y = 56 + (float)rnd_n(62);
                ice[i].r = 3 + rnd_n(5);
                ice[i].v = 2.6f + .4f * (float)lvl + prog + rnd_f();
                break;
            }
    }
    for (int i = 0; i < SAT_ICE; i++) {
        if (!ice[i].live)
            continue;
        ice[i].x -= ice[i].v;
        if (ice[i].x < -12)
            ice[i].live = 0;
        else if (fabsf(ice[i].x - 62) < (float)ice[i].r + 7 &&
                 fabsf(ice[i].y - r_y) < (float)ice[i].r + 3)
            sat_hit("OUCH! ICE!");
    }
    if (prog >= 1)
        finish(shields >= 3 ? 3 : shields >= 1 ? 2 : 1);
}

static void sat_render(void)
{
    char buf[32];

    gfx_clear(RGB(6, 6, 15));
    draw_stars(19, 20);
    for (int y = 11; y < 46; y++) {
        int v = (int)(sinf((float)y * 1.7f) * 14);
        gfx_rect(0, y, SW, 1, RGB(200 + v, 176 + v, 128 + v));
    }
    gfx_rect(0, 24, SW, 2, RGB(6, 6, 15));
    gfx_rect(0, 38, SW, 1, RGB(6, 6, 15));
    for (int i = 0; i < 50; i++) {
        float x = fmodf(hashf(i) * 340 - NOW * (60 + hashf(i + 1) * 40), 340);
        if (x < 0)
            x += 340;
        gfx_rect((int)x - 10, 12 + (int)(hashf(i + 2) * 38), 2, 1,
                 RGB(255, 248, 224));
    }
    for (int y = 0; y < 34; y++)
        gfx_rect(0, 126 + y, SW, 1,
                 RGB(226 - y * 2, 200 - y * 2 - y / 3, 140 - y * 2));
    for (int i = 0; i < 9; i++) {
        float x = fmodf((float)i * 47 - NOW * 24, 380);
        if (x < 0)
            x += 380;
        gfx_blend((int)x - 30, 130 + (i % 4) * 7, 30, 2, RGB(255, 240, 200),
                  80);
    }
    for (int i = 0; i < SAT_ICE; i++)
        if (ice[i].live) {
            draw_rock((int)ice[i].x, (int)ice[i].y, ice[i].r,
                      RGB(216, 236, 244), i + 60);
            gfx_rect((int)ice[i].x - 1, (int)ice[i].y - 1, 2, 2, C_WHITE);
        }
    if (!(r_inv && (g_frame / 3) % 2))
        draw_ship(62, (int)r_y);
    draw_bar(98, 150, 124, 6, TT / SAT_SECS, C_GREEN);
    if (stars)
        say("THROUGH THE GAP!");
    draw_msg(60);
    snprintf(buf, sizeof buf, "SHIELDS %s", hearts(shields));
    draw_hud("RING DIVE", buf, "UP / DOWN: DODGE THE ICE");
}

const Game game_saturn = { sat_start, sat_key, sat_update, sat_render,
                           result };

/* ================= Uranus: One-pass camera ================= */

#define UCX 122
#define UCY 86
#define URA_SECS 45
static const struct { const char *name; float r, speed; int size; } um[5] = {
    { "MIRANDA", 38, 1.2f, 2 }, { "ARIEL", 48, .9f, 3 },
    { "UMBRIEL", 58, .7f, 3 },  { "TITANIA", 68, .5f, 4 },
    { "OBERON", 78, .4f, 4 },
};
static float u_x, u_y;
static int u_shots, u_slot[5], u_got[5], u_flash;

static void ura_pos(int i, float *x, float *y)
{
    float a = TT * um[i].speed * (.5f + .12f * (float)lvl) + (float)i * 1.9f;
    *x = UCX + cosf(a) * um[i].r;
    *y = UCY + sinf(a) * um[i].r * .92f;
}

static void ura_start(int level)
{
    game_begin(level);
    u_x = 200;
    u_y = 50;
    u_shots = u_flash = 0;
    for (int i = 0; i < 5; i++) {
        u_slot[i] = -2;
        u_got[i] = 0;
    }
}

static int ura_count(void)
{
    int n = 0;
    for (int i = 0; i < 5; i++)
        n += u_got[i];
    return n;
}

static void ura_key(int k)
{
    int hit = -1;
    if (stars || u_shots >= 5 || (k != ' ' && k != K_ENTER))
        return;
    for (int i = 0; i < 5; i++) {
        float x, y;
        ura_pos(i, &x, &y);
        if (fabsf(x - u_x) < 15 && fabsf(y - u_y) < 12)
            hit = i;
    }
    u_flash = 8;
    if (hit < 0) {
        say("NOTHING IN THE FRAME");
        u_slot[u_shots++] = -1;
    } else if (u_got[hit]) {
        say("YOU HAVE THAT MOON ALREADY");
        u_slot[u_shots++] = -1;
    } else {
        u_got[hit] = 1;
        u_slot[u_shots++] = hit;
        say(um[hit].name);
    }
}

static void ura_update(void)
{
    if (stars)
        return;
    if (u_flash)
        u_flash--;
    if (held_left()) u_x -= 2.5f;
    if (held_right()) u_x += 2.5f;
    if (held_up()) u_y -= 2.5f;
    if (held_down()) u_y += 2.5f;
    u_x = clampf(u_x, 18, 228);
    u_y = clampf(u_y, 26, 146);
    if ((u_shots >= 5 && !u_flash) || TT >= URA_SECS)
        finish(ura_count() >= 4 ? 3 : ura_count() >= 2 ? 2 : 1);
}

static void ura_render(void)
{
    static const int corner[4][4] = { { 0, 0, 1, 1 }, { 1, 0, -1, 1 },
                                      { 0, 1, 1, -1 }, { 1, 1, -1, -1 } };
    char buf[32];
    int fx = (int)u_x, fy = (int)u_y;

    gfx_clear(C_SPACE);
    draw_stars(23, 0);
    gfx_clip(0, 11, 244, 159);
    gfx_ell(UCX, UCY, 28, 26, RGB(106, 122, 144), 0);
    gfx_ell(UCX, UCY, 31, 29, RGB(106, 122, 144), 0);
    gfx_ell(UCX, UCY, 34, 32, RGB(106, 122, 144), 0);
    for (int i = 0; i < 5; i++)
        gfx_ell(UCX, UCY, (int)um[i].r, (int)(um[i].r * .92f), RGB(28, 36, 68),
                1);
    sphere(UCX, UCY, 22, T_URANUS, NOW * .4f, 1.4f, 0);
    for (int i = 0; i < 5; i++) {
        float x, y;
        ura_pos(i, &x, &y);
        gfx_circ((int)x, (int)y, um[i].size,
                 u_got[i] ? RGB(90, 100, 116)
                 : i % 2 ? RGB(138, 148, 164) : RGB(196, 204, 216));
    }
    if (u_flash > 5)
        gfx_rect(fx - 15, fy - 12, 30, 24, C_WHITE);
    for (int i = 0; i < 4; i++) {
        int x = fx - 15 + corner[i][0] * 30, y = fy - 12 + corner[i][1] * 24;
        gfx_rect(corner[i][2] > 0 ? x : x - 6, y, 7, 1, C_YEL);
        gfx_rect(x, corner[i][3] > 0 ? y : y - 6, 1, 7, C_YEL);
    }
    gfx_rect(fx - 2, fy, 5, 1, C_YEL);
    gfx_rect(fx, fy - 2, 1, 5, C_YEL);
    gfx_noclip();
    gfx_rect(244, 11, 76, 148, C_NAVY);
    gfx_text(250, 16, "PHOTOS", C_DIM, 1);
    for (int i = 0; i < 5; i++) {
        int y = 27 + i * 24;
        gfx_frame(250, y, 64, 21, C_LINE);
        if (u_slot[i] >= 0) {
            gfx_rect(251, y + 1, 62, 19, C_SPACE);
            gfx_circ(261, y + 10, um[u_slot[i]].size + 2, RGB(196, 204, 216));
            gfx_text(270, y + 7, um[u_slot[i]].name, C_WHITE, 1);
        } else {
            gfx_text_center(282, y + 7, u_slot[i] == -1 ? "MISSED" : "EMPTY",
                            u_slot[i] == -1 ? C_HOT : RGB(58, 66, 112), 1);
        }
    }
    draw_bar(60, 150, 124, 6, TT / URA_SECS, C_DIM);
    if (stars)
        say("THE FLYBY IS OVER");
    draw_msg(18);
    snprintf(buf, sizeof buf, "%d SHOTS LEFT", 5 - u_shots);
    draw_hud("ONE-PASS CAMERA", buf, "ARROWS: AIM   SPACE: TAKE THE PHOTO");
}

const Game game_uranus = { ura_start, ura_key, ura_update, ura_render,
                           result };

/* ================= Neptune: Wind rider ================= */

static const int n_per[5] = { 150, 190, 120, 170, 210 };
static const int n_off[5] = { 0, 95, 60, 130, 20 };
static int n_lane, n_limit;
static float n_prog;

static int wind(int lane, int t)
{
    return ((t + n_off[lane]) / n_per[lane]) % 2 ? -1 : 1;
}

static int changing(int lane) /* about to turn round */
{
    return n_per[lane] - (ticks() + n_off[lane]) % n_per[lane] < 30;
}

static void nep_start(int level)
{
    game_begin(level);
    n_lane = 2;
    n_prog = 0;
    n_limit = 48 - 4 * level;
}

static void nep_key(int k)
{
    k = key_nav(k);
    if (stars)
        return;
    if (k == K_UP && n_lane > 0) n_lane--;
    if (k == K_DOWN && n_lane < 4) n_lane++;
}

static void nep_update(void)
{
    if (stars)
        return;
    n_prog += .04f + (float)wind(n_lane, ticks()) * .08f;
    if (n_prog < 0)
        n_prog = 0;
    if (n_prog >= 100)
        finish(n_limit - TT >= 10 ? 3 : 2);
    else if (TT >= (float)n_limit)
        finish(1);
}

static void nep_render(void)
{
    static const uint16_t tail = RGB(34, 56, 160), head = RGB(18, 28, 90);
    char buf[32];
    int sy = 12 + n_lane * 29 + 15, spot = 110 + (int)((100 - n_prog) * 9);

    for (int i = 0; i < 5; i++) {
        int y = 12 + i * 29, w = wind(i, ticks());
        int blink = changing(i) && (g_frame / 4) % 2;
        gfx_rect(0, y, SW, i == 4 ? 31 : 29, w > 0 ? tail : head);
        for (int k = 0; k < 7; k++) {
            float x = fmodf(hashf(i * 20 + k) * 380 +
                                (float)w * NOW * (60 + (float)i * 12), 380);
            if (x < 0)
                x += 380;
            gfx_rect((int)x - 30, y + 5 + (int)(hashf(i * 20 + k + 7) * 20),
                     18 + (int)(hashf(k) * 20), 1,
                     w > 0 ? RGB(188, 208, 255) : RGB(74, 90, 168));
        }
        if (!blink)
            gfx_text(w > 0 ? 296 : 6, y + 11, w > 0 ? ">>>" : "<<<",
                     w > 0 ? C_GREEN : C_HOT, 1);
        if (changing(i) && !blink)
            gfx_text(w > 0 ? 250 : 30, y + 11, "TURNING", C_WHITE, 1);
    }
    if (spot < 340) {
        for (int r = 14; r > 0; r -= 2)
            gfx_ell(spot, 86, r * 2, r, RGB(10, 16, 64), 0);
        gfx_circ(spot, 86, 8, RGB(10, 16, 64));
        gfx_text_center(spot, 108, "DARK SPOT", RGB(207, 214, 255), 1);
    }
    draw_ship(110, sy);
    draw_bar(98, 150, 124, 6, n_prog / 100, C_GREEN);
    if (stars)
        say(n_prog >= 100 ? "YOU REACHED THE DARK SPOT!"
                          : "OUT OF TIME. SO CLOSE!");
    draw_msg(70);
    snprintf(buf, sizeof buf, "TIME %d", n_limit - (int)TT < 0 ? 0
                                                              : n_limit - (int)TT);
    draw_hud("WIND RIDER", buf, "UP / DOWN: HOP TO A GREEN WIND BAND");
}

const Game game_neptune = { nep_start, nep_key, nep_update, nep_render,
                            result };
