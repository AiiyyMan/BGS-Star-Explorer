/* The inner stops: the Sun, Mercury, Venus, Earth and the Moon. */
#include "game.h"
#include "maths.h"

/* ================= The Sun: Shield up ================= */

#define SUN_SECS 36
static float s_err, s_drift, s_heat;

static void sun_start(int level)
{
    game_begin(level);
    s_err = .5f;
    s_drift = 0;
    s_heat = .2f;
}

static void sun_key(int k) { (void)k; }

static void sun_update(void)
{
    if (stars)
        return;
    if (ticks() % 40 == 0) /* a fresh gust of solar wind */
        s_drift = (rnd_f() - .5f) * .034f * (1 + (float)lvl * .4f);
    s_err += s_drift;
    if (held_left()) s_err -= .05f;
    if (held_right()) s_err += .05f;
    s_err = clampf(s_err, -1.4f, 1.4f);
    s_heat += fabsf(s_err) > .22f ? .004f + .012f * fabsf(s_err) : -.007f;
    if (s_heat < 0)
        s_heat = 0;
    if (s_heat >= 1) {
        shields--;
        s_heat = .4f;
        say("TOO HOT! A SHIELD BURNT OUT");
        if (shields <= 0)
            finish(1);
    }
    if (TT >= SUN_SECS)
        finish(shields);
}

static void sun_render(void)
{
    float a = sinf(TT * .5f) * .3f, fa = a + PI + s_err;
    int px = -60 + (int)(cosf(a) * 205), py = 85 + (int)(sinf(a) * 205);
    int sx = px + (int)(cosf(fa) * 8), sy = py + (int)(sinf(fa) * 8);
    int safe = fabsf(s_err) <= .22f;
    char buf[24];

    gfx_clear(C_SPACE);
    draw_stars(5, 0);
    gfx_circ(-60, 85, 132, RGB(90, 42, 6));
    gfx_circ(-60, 85, 124, RGB(245, 154, 35));
    gfx_circ(-60, 85, 114, C_YEL);
    for (int i = 0; i < 14; i++) {
        float q = -.8f + (float)i * .12f;
        float p = fmodf(NOW * .5f + (float)i * .3f, 1);
        gfx_rect(-60 + (int)(cosf(q) * (116 + p * 14)),
                 85 + (int)(sinf(q) * (116 + p * 14)), 2, 2,
                 RGB(255, 242, 160));
    }
    for (int i = 0; i < 40; i += 2) {
        float q = -.8f + (float)i * .04f;
        gfx_px(-60 + (int)(cosf(q) * 205), 85 + (int)(sinf(q) * 205), C_LINE);
    }
    /* the line the shield should sit on */
    for (int i = 14; i < 30; i += 3)
        gfx_px(px + (int)(cosf(a + PI) * (float)i),
               py + (int)(sinf(a + PI) * (float)i), safe ? C_GREEN : C_HOT);
    gfx_rect(px - 4, py - 4, 9, 9, RGB(170, 180, 200));
    gfx_rect(px - 2, py - 2, 5, 5, C_CYAN);
    for (int i = -8; i <= 8; i++) {
        int ox = (int)(-sinf(fa) * (float)i), oy = (int)(cosf(fa) * (float)i);
        gfx_rect(sx + ox, sy + oy, 2, 2, RGB(244, 244, 248));
        gfx_rect(sx + ox + (int)(cosf(fa) * 2), sy + oy + (int)(sinf(fa) * 2),
                 2, 2, RGB(200, 204, 216));
    }
    gfx_frame(296, 24, 12, 112, C_DIM);
    gfx_rect(298, 26 + (int)(108 * (1 - s_heat)), 8, (int)(108 * s_heat),
             s_heat > .7f ? C_RED : C_ORANGE);
    gfx_text(290, 140, "HEAT", C_DIM, 1);
    gfx_text_center(190, 24, safe ? "IN THE SHADE" : "TURN THE SHIELD!",
                    safe ? C_GREEN : C_HOT, 1);
    draw_bar(110, 148, 124, 6, TT / SUN_SECS, C_GREEN);
    if (stars)
        say(shields > 0 ? "ORBIT COMPLETE!" : "PHEW! BACK TO SAFETY");
    draw_msg(80);
    snprintf(buf, sizeof buf, "SHIELDS %s", hearts(shields));
    draw_hud("SHIELD UP", buf, "LEFT / RIGHT: TURN THE PROBE");
}

const Game game_sun = { sun_start, sun_key, sun_update, sun_render, result };

/* ================= Mercury: Stay in the twilight ================= */

#define MERC_TX 70       /* where the edge of the daylight sits on screen */
#define MERC_BAND 90
#define MERC_SECS 75
static float m_term, m_rw, m_rv;
static int m_ice, m_scoop, m_taken[64];

static float crater_at(int i) { return 230 + (float)i * 210 + hashf(i) * 70; }

static void merc_start(int level)
{
    game_begin(level);
    m_term = 0;
    m_rw = 45;
    m_rv = 1;
    m_ice = m_scoop = 0;
    memset(m_taken, 0, sizeof m_taken);
}

static int crater_under(void)
{
    for (int i = 0; i < 64; i++)
        if (!m_taken[i] && fabsf(crater_at(i) - m_rw) < 11)
            return i;
    return -1;
}

static void merc_key(int k)
{
    if (stars || m_scoop || key_nav(k) != K_DOWN)
        return;
    if (crater_under() < 0)
        say("STOP ON A DARK CRATER FIRST");
    else if (m_rv > .7f)
        say("TOO FAST! BRAKE WITH SPACE");
    else {
        m_taken[crater_under()] = 1;
        m_scoop = 24;
    }
}

static void merc_update(void)
{
    float tv = 1.0f + .15f * (float)lvl, rel;

    if (stars)
        return;
    m_term += tv;
    if (m_scoop) {
        m_rv = 0;
        if (--m_scoop == 0) {
            m_ice++;
            say("ICE!");
        }
    } else {
        m_rv += held_right() ? .09f : -.05f;
        if (held_fire())
            m_rv -= .2f;
        m_rv = clampf(m_rv, 0, 2.6f);
    }
    m_rw += m_rv;
    rel = m_rw - m_term;
    if (rel < 6 || rel > MERC_BAND - 4) {
        shields--;
        say(rel < 6 ? "TOO HOT! KEEP MOVING" : "TOO COLD! SLOW DOWN");
        m_rw = m_term + 45;
        m_rv = tv;
        m_scoop = 0;
    }
    if (m_ice >= 5)
        finish(shields >= 3 ? 3 : 2);
    else if (shields <= 0)
        finish(1);
    else if (TT >= MERC_SECS)
        finish(m_ice >= 3 ? 2 : 1);
}

static void merc_render(void)
{
    int rx = MERC_TX + (int)(m_rw - m_term), ry = 109;
    float rel = (m_rw - m_term) / MERC_BAND;
    char buf[24];

    gfx_clear(C_SPACE);
    draw_stars(7, 0);
    gfx_circ(-30, 112, 74, RGB(122, 58, 8));
    gfx_circ(-30, 112, 66, C_ORANGE);
    gfx_circ(-30, 112, 58, RGB(255, 242, 160));
    gfx_rect(0, 112, SW, 48, RGB(42, 46, 68));
    gfx_rect(0, 112, MERC_TX, 48, RGB(242, 230, 192));
    gfx_rect(MERC_TX, 112, MERC_BAND, 48, RGB(128, 122, 116));
    for (int i = 0; i < 6; i++)
        gfx_rect(MERC_TX - 6 + i * 2, 112, 2, 48,
                 i % 2 ? RGB(242, 230, 192) : RGB(184, 174, 156));
    /* pebbles and craters slide by as the ground turns */
    for (int i = 0; i < 400; i++) {
        float w = (float)i * 37 + hashf(i + 900) * 20;
        int x = MERC_TX + (int)(w - m_term);
        if (x < -10)
            continue;
        if (x > SW)
            break;
        gfx_blend(x, 122 + (i * 7) % 30, 6, 2, 0, 60);
    }
    for (int i = 0; i < 64; i++) {
        int x = MERC_TX + (int)(crater_at(i) - m_term);
        if (x < -20 || x > SW + 20)
            continue;
        gfx_rect(x - 13, 116, 26, 7, RGB(18, 20, 34));
        gfx_rect(x - 10, 123, 20, 2, RGB(18, 20, 34));
        if (!m_taken[i])
            for (int k = 0; k < 4; k++)
                gfx_rect(x - 8 + k * 5, 118 + (k % 2), 2, 2,
                         sinf(NOW * 5 + (float)k) > 0 ? RGB(191, 244, 255)
                                                      : C_CYAN);
    }
    gfx_rect(rx - 9, ry - 9, 18, 7, RGB(232, 238, 245));
    gfx_rect(rx - 2, ry - 16, 2, 7, RGB(232, 238, 245));
    gfx_rect(rx - 4, ry - 18, 6, 3, C_CYAN);
    for (int i = 0; i < 3; i++)
        gfx_circ(rx - 7 + i * 7, ry, 2, RGB(22, 22, 28));
    if (m_scoop)
        gfx_rect(rx + 9, ry - 6 + (m_scoop / 4) % 3, 3, 8, C_CYAN);

    gfx_text(6, 18, "430 C", C_HOT, 1);
    gfx_text_right(314, 18, "-180 C", C_CYAN, 1);
    gfx_frame(110, 17, 100, 9, C_DIM);
    gfx_rect(112, 19, 20, 5, C_HOT);
    gfx_rect(132, 19, 56, 5, C_GREEN);
    gfx_rect(188, 19, 20, 5, C_CYAN);
    gfx_rect(112 + (int)(clampf(rel, 0, 1) * 94), 15, 2, 13, C_WHITE);
    draw_bar(110, 148, 100, 6, TT / MERC_SECS, C_DIM);
    if (stars)
        say(m_ice >= 5 ? "FIVE SCOOPS OF ICE!" : "TIME TO HEAD HOME");
    draw_msg(60);
    snprintf(buf, sizeof buf, "ICE %d/5  %s", m_ice, hearts(shields));
    draw_hud("STAY IN THE TWILIGHT", buf,
             "RIGHT: DRIVE  SPACE: BRAKE  DOWN: SCOOP");
}

const Game game_mercury = { merc_start, merc_key, merc_update, merc_render,
                            result };

/* ================= Venus: Cloud balloon ================= */

#define VEN_SAMPLES 8
static float v_y, v_vy, v_gust, v_sx[VEN_SAMPLES], v_sy[VEN_SAMPLES];
static int v_out, v_spawned, v_caught, v_live[VEN_SAMPLES];

static void venus_start(int level)
{
    game_begin(level);
    v_y = 78;
    v_vy = v_gust = 0;
    v_out = v_spawned = v_caught = 0;
    memset(v_live, 0, sizeof v_live);
}

static void venus_key(int k) { (void)k; }

static void venus_update(void)
{
    float acc = .012f + v_gust;
    int left = 0;

    if (stars)
        return;
    if (ticks() % 45 == 0)
        v_gust = (rnd_f() - .5f) * (.07f + .02f * (float)lvl);
    if (held_up()) acc -= .07f;
    if (held_down()) acc += .07f;
    v_vy = (v_vy + acc) * .96f;
    v_y = clampf(v_y + v_vy, 20, 140);
    v_out = (v_y < 46 || v_y > 110) ? v_out + 1 : 0;
    if (v_out > 40) {
        shields--;
        say(v_y < 46 ? "TOO THIN UP HERE!" : "TOO HOT DOWN HERE!");
        v_y = 78;
        v_vy = 0;
        v_out = 0;
        if (shields <= 0)
            finish(1);
    }
    if (v_spawned < VEN_SAMPLES && ticks() % 105 == 60) {
        v_sx[v_spawned] = 330;
        v_sy[v_spawned] = 54 + (float)rnd_n(50);
        v_live[v_spawned++] = 1;
    }
    for (int i = 0; i < v_spawned; i++) {
        if (!v_live[i])
            continue;
        left++;
        v_sx[i] -= 1.7f + .25f * (float)lvl;
        if (fabsf(v_sx[i] - 120) < 11 && fabsf(v_sy[i] - v_y) < 14) {
            v_live[i] = 0;
            v_caught++;
            say("GOT A SAMPLE!");
        } else if (v_sx[i] < -10) {
            v_live[i] = 0;
        }
    }
    if (v_spawned == VEN_SAMPLES && !left)
        finish(v_caught >= 6 ? 3 : v_caught >= 4 ? 2 : 1);
}

static void venus_render(void)
{
    static const uint16_t band[9] = {
        RGB(26, 20, 48), RGB(58, 42, 58), RGB(138, 106, 58),
        RGB(216, 168, 80), RGB(236, 200, 112), RGB(232, 184, 88),
        RGB(208, 138, 58), RGB(184, 84, 30), RGB(138, 44, 16) };
    int bx = 120, by = (int)v_y;
    char buf[24];

    for (int i = 0; i < 9; i++)
        gfx_rect(0, 11 + i * 17, SW, 17, band[i]);
    for (int i = 0; i < 16; i++) {
        float x = fmodf(hashf(i) * 400 - NOW * (18 + hashf(i + 4) * 20), 400);
        int y = 50 + (int)(hashf(i + 8) * 70);
        if (x < 0)
            x += 400;
        gfx_circ_a((int)x - 40, y, 6 + (int)(hashf(i + 2) * 6),
                   RGB(255, 240, 190), 80);
        gfx_circ_a((int)x - 31, y + 2, 5, RGB(255, 240, 190), 80);
    }
    for (int i = 0; i < SW; i += 8) {
        gfx_rect(i, 46, 4, 1, C_WHITE);
        gfx_rect(i, 110, 4, 1, C_WHITE);
    }
    gfx_text(4, 36, "TOO THIN", RGB(207, 214, 255), 1);
    gfx_text(4, 114, "TOO HOT", RGB(255, 217, 192), 1);
    for (int i = 0; i < v_spawned; i++)
        if (v_live[i])
            gfx_text((int)v_sx[i] - 5, (int)v_sy[i] - 7, "*",
                     RGB(255, 255, 220), 2);
    if (!(v_out && (g_frame / 3) % 2)) {
        gfx_circ(bx, by, 13, RGB(216, 220, 232));
        gfx_circ(bx - 4, by - 4, 4, C_WHITE);
    }
    gfx_line(bx - 6, by + 12, bx - 3, by + 22, RGB(58, 42, 26));
    gfx_line(bx + 6, by + 12, bx + 3, by + 22, RGB(58, 42, 26));
    gfx_rect(bx - 4, by + 22, 9, 6, RGB(58, 66, 112));
    gfx_rect(bx - 2, by + 24, 2, 2, C_CYAN);
    if (v_gust > .012f || v_gust < -.012f) /* which way the wind shoves */
        for (int i = 0; i < 3; i++) {
            int ax = 152 + i * 14, d = v_gust > 0 ? 1 : -1;
            gfx_rect(ax, by - 4, 1, 9, C_WHITE);
            gfx_rect(ax - 1, by + d * 3, 3, 1, C_WHITE);
            gfx_rect(ax - 2, by + d * 2, 5, 1, C_WHITE);
        }
    gfx_frame(298, 20, 10, 130, RGB(26, 20, 48));
    gfx_rect(300, 48, 6, 62, C_GREEN);
    gfx_rect(296, by - 1, 14, 3, C_WHITE);
    if (stars)
        say("BALLOON RECOVERED!");
    draw_msg(22);
    snprintf(buf, sizeof buf, "SAMPLES %d/%d  %s", v_caught, VEN_SAMPLES,
             hearts(shields));
    draw_hud("CLOUD BALLOON", buf, "UP: MORE GAS   DOWN: LET GAS OUT");
}

const Game game_venus = { venus_start, venus_key, venus_update, venus_render,
                          result };

/* ================= Earth: Lift-off ================= */

static Countdown e_cd;
static int e_phase, e_round, e_sel, e_points, e_wait, e_good, e_alt;
static float e_mark;

static void earth_start(int level)
{
    game_begin(level);
    e_phase = e_round = e_sel = e_points = e_wait = e_alt = 0;
    maths_countdown(&e_cd, lvl);
}

static void earth_key(int k)
{
    k = key_nav(k);
    if (stars || e_wait)
        return;
    if (e_phase == 0) {
        if (k == K_LEFT && e_sel > 0) e_sel--;
        else if (k == K_RIGHT && e_sel < 2) e_sel++;
        else if (k == K_ENTER || k == ' ') {
            e_good = e_sel == e_cd.right;
            e_points += e_good;
            e_wait = e_good ? 25 : 60;
        }
    } else if (k == ' ' || k == K_ENTER) {
        float d = fabsf(e_mark - .5f);
        e_good = d < .13f;
        e_points += e_good;
        say(e_good ? "PERFECT!" : e_mark < .5f ? "TOO EARLY" : "TOO LATE");
        e_wait = 45;
    }
}

static void earth_update(void)
{
    if (stars)
        return;
    if (e_phase == 1) {
        float sp = .022f + .008f * (float)e_round + .005f * (float)lvl;
        float p = fmodf((float)ticks() * sp, 2);
        e_alt++;
        if (!e_wait)
            e_mark = p < 1 ? p : 2 - p;
    }
    if (e_wait && --e_wait == 0) {
        if (++e_round >= 3) {
            if (e_phase == 0) {
                e_phase = 1;
                e_round = 0;
                say("LIFT-OFF!");
            } else {
                finish(e_points >= 5 ? 3 : e_points >= 3 ? 2 : 1);
            }
        } else if (e_phase == 0) {
            maths_countdown(&e_cd, lvl);
            e_sel = 0;
        }
    }
}

static void rocket(int rx, int ry, int stage, int flame)
{
    gfx_rect(rx - 5, ry - 18, 10, stage < 2 ? 40 : 22, RGB(244, 244, 248));
    gfx_rect(rx - 3, ry - 24, 6, 6, C_RED);
    gfx_rect(rx - 1, ry - 27, 2, 3, C_RED);
    gfx_rect(rx - 2, ry - 10, 4, 4, C_CYAN);
    if (stage < 2)
        gfx_rect(rx - 5, ry + 4, 10, 2, C_RED);
    if (stage < 1) {
        gfx_rect(rx - 11, ry - 4, 5, 26, RGB(170, 180, 200));
        gfx_rect(rx + 6, ry - 4, 5, 26, RGB(170, 180, 200));
        gfx_rect(rx - 11, ry - 7, 5, 3, C_RED);
        gfx_rect(rx + 6, ry - 7, 5, 3, C_RED);
    }
    if (flame) {
        int f = (g_frame / 2) % 3, by = ry + (stage < 2 ? 22 : 4);
        gfx_rect(rx - 2, by, 4, 10 + f * 3, C_ORANGE);
        gfx_rect(rx - 1, by, 2, 5 + f * 2, RGB(255, 242, 160));
        if (stage < 1) {
            gfx_rect(rx - 10, by, 3, 8 + f * 3, C_ORANGE);
            gfx_rect(rx + 7, by, 3, 8 + f * 3, C_ORANGE);
        }
    }
}

static void earth_render(void)
{
    static const uint16_t sky[9] = {
        RGB(5, 8, 22), RGB(10, 18, 48), RGB(18, 32, 80), RGB(28, 58, 122),
        RGB(42, 90, 168), RGB(74, 134, 208), RGB(122, 180, 236),
        RGB(168, 212, 248), RGB(200, 230, 252) };
    char buf[32];

    if (e_phase == 0) {
        gfx_clear(RGB(122, 180, 236));
        gfx_rect(0, 132, SW, 28, RGB(70, 140, 80));
        gfx_rect(40, 60, 6, 72, RGB(120, 130, 150)); /* the tower */
        gfx_rect(40, 80, 16, 3, RGB(120, 130, 150));
        rocket(66, 110, 0, 0);
        gfx_text(112, 20, "FINISH THE COUNTDOWN", C_NAVY, 1);
        snprintf(buf, sizeof buf, "%d %d %d %d ?", e_cd.seq[0], e_cd.seq[1],
                 e_cd.seq[2], e_cd.seq[3]);
        gfx_text_center(206, strlen(buf) > 11 ? 42 : 38, buf, C_NAVY,
                        strlen(buf) > 11 ? 2 : 3);
        for (int i = 0; i < 3; i++) {
            int x = 112 + i * 66;
            uint16_t fill = i == e_sel ? C_YEL : C_WHITE;
            if (e_wait && i == e_cd.right) fill = C_GREEN;
            else if (e_wait && i == e_sel) fill = C_HOT;
            gfx_rect(x, 78, 58, 34, fill);
            gfx_frame(x, 78, 58, 34, C_NAVY);
            snprintf(buf, sizeof buf, "%d", e_cd.opt[i]);
            gfx_text_center(x + 29, 88, buf, C_NAVY, 2);
        }
        if (e_wait)
            gfx_text_center(206, 120, e_good ? "YES!" : "THE GREEN ONE",
                            C_NAVY, 1);
        snprintf(buf, sizeof buf, "COUNTDOWN %d/3", e_round + 1);
        draw_hud("LIFT-OFF", buf, "LEFT / RIGHT: PICK   ENTER: CHOOSE");
        return;
    }
    {
        int top = e_alt / 60, stage = e_round + (e_wait && e_good ? 1 : 0);
        if (stage > 2) stage = 2;
        for (int i = 0; i < 9; i++) {
            int k = i + 3 - top;
            gfx_rect(0, 11 + i * 17, 200, 17, sky[k < 0 ? 0 : k > 8 ? 8 : k]);
        }
        for (int i = 0; i < 5 && top < 7; i++) {
            int y = (int)fmodf(hashf(i) * 200 + (float)e_alt * 1.6f, 200);
            int x = (int)(hashf(i + 5) * 170);
            gfx_blend(x, y, 34, 6, C_WHITE, 180);
            gfx_blend(x + 6, y - 3, 20, 4, C_WHITE, 180);
        }
        if (top >= 8) {
            gfx_clip(0, 11, 200, 159);
            draw_stars(12, 0);
        }
        gfx_clip(0, 11, 200, 159);
        if (e_wait && e_good) { /* the dropped stage falls away */
            int d = (45 - e_wait) * 3;
            gfx_rect(89 - d / 3, 80 + d, 5, 26, RGB(170, 180, 200));
            gfx_rect(106 + d / 3, 80 + d, 5, 26, RGB(170, 180, 200));
        }
        rocket(100 + (g_frame / 2) % 2, 78, stage, 1);
        gfx_noclip();
        gfx_rect(200, 11, 120, 148, C_NAVY);
        gfx_text(208, 20, "HEIGHT", C_DIM, 1);
        snprintf(buf, sizeof buf, "%d KM", e_alt / 2);
        gfx_text(208, 31, buf, C_WHITE, 2);
        snprintf(buf, sizeof buf, "STAGE %d OF 3", e_round > 2 ? 3 : e_round + 1);
        gfx_text(208, 56, buf, C_DIM, 1);
        gfx_text(208, 74, "DROP THE", C_WHITE, 1);
        gfx_text(208, 84, e_round == 0 ? "BOOSTERS!" : "EMPTY STAGE!", C_YEL,
                 1);
        gfx_frame(208, 102, 104, 14, C_DIM);
        gfx_rect(210 + 37, 104, 26, 10, RGB(47, 158, 74));
        gfx_rect(210 + (int)(e_mark * 98), 100, 3, 18, C_WHITE);
        gfx_text(208, 124, "PRESS SPACE", C_DIM, 1);
        gfx_text(208, 134, "ON THE GREEN", C_DIM, 1);
        if (stars)
            say("YOU ARE IN ORBIT!");
        draw_msg(142);
        draw_hud("LIFT-OFF", "", "SPACE: DROP A STAGE");
    }
}

const Game game_earth = { earth_start, earth_key, earth_update, earth_render,
                          result };

/* ================= The Moon: Touchdown ================= */

static float l_x, l_y, l_vx, l_vy, l_fuel;
static int l_tries, l_crash, l_burn;

static float moon_ground(float x)
{
    if (x > 186 && x < 236)
        return 132;
    return 126 + sinf(x * .05f) * 10 + sinf(x * .17f) * 4;
}

static void lander_reset(void)
{
    l_x = 110;
    l_y = 40;
    l_vx = .5f;
    l_vy = 0;
    l_fuel = 100;
    l_crash = 0;
}

static void moon_start(int level)
{
    game_begin(level);
    l_tries = 0;
    lander_reset();
}

static void moon_key(int k) { (void)k; }

static void moon_update(void)
{
    if (stars)
        return;
    if (l_crash) {
        if (--l_crash == 0)
            lander_reset();
        return;
    }
    l_burn = (held_fire() || held_up()) && l_fuel > 0;
    if (l_burn) {
        l_vy -= .05f;
        l_fuel -= .45f;
    }
    if (l_fuel > 0 && held_left()) { l_vx -= .025f; l_fuel -= .1f; }
    if (l_fuel > 0 && held_right()) { l_vx += .025f; l_fuel -= .1f; }
    l_vy += .016f + .002f * (float)lvl;
    l_x += l_vx;
    l_y += l_vy;
    if (l_x < 10 || l_x > 310) {
        l_x = clampf(l_x, 10, 310);
        l_vx = 0;
    }
    if (l_y < 38) {
        l_y = 38;
        l_vy = 0;
    }
    if (l_y + 10 >= moon_ground(l_x)) {
        int on_pad = l_x > 192 && l_x < 230;
        if (on_pad && l_vy < 1.0f && fabsf(l_vx) < .6f) {
            l_y = 122;
            say("TOUCHDOWN! WELL FLOWN");
            finish(l_tries == 0 ? 3 : l_tries == 1 ? 2 : 1);
        } else if (++l_tries >= 3) {
            say("MISSION CONTROL LANDS IT FOR YOU");
            l_x = 211;
            l_y = 122;
            finish(1);
        } else {
            say(!on_pad ? "MISSED THE PAD. TRY AGAIN"
                        : "TOO FAST! TRY AGAIN");
            l_crash = 50;
        }
    }
}

static void moon_render(void)
{
    int lx = (int)l_x, ly = (int)l_y;
    char buf[32];

    gfx_clear(C_SPACE);
    draw_stars(11, 0);
    sphere(276, 34, 11, T_EARTH, NOW * .5f, .4f, 0);
    for (int x = 0; x < SW; x += 2) {
        int h = (int)moon_ground((float)x);
        gfx_rect(x, h, 2, 160 - h, RGB(138, 138, 146));
        gfx_rect(x, h, 2, 2, RGB(200, 200, 208));
    }
    gfx_rect(188, 131, 48, 2, C_YEL);
    gfx_rect(188, 133, 2, 5, C_YEL);
    gfx_rect(234, 133, 2, 5, C_YEL);
    {
        static const int rk[6][2] = { { 40, 5 }, { 78, 3 }, { 130, 6 },
                                      { 156, 4 }, { 262, 5 }, { 298, 3 } };
        for (int i = 0; i < 6; i++)
            draw_rock(rk[i][0], (int)moon_ground((float)rk[i][0]) - rk[i][1] + 2,
                      rk[i][1], RGB(106, 106, 114), i);
    }
    if (l_crash) { /* a puff of dust where it came down */
        for (int i = 0; i < 8; i++) {
            float a = (float)i * .785f, r = (float)(50 - l_crash) * .5f;
            gfx_rect(lx + (int)(cosf(a) * r), ly + 6 - (int)(fabsf(sinf(a)) * r),
                     3, 3, RGB(200, 200, 208));
        }
    } else {
        gfx_rect(lx - 7, ly - 6, 14, 9, RGB(232, 216, 144));
        gfx_rect(lx - 4, ly - 10, 8, 5, RGB(216, 220, 232));
        gfx_rect(lx - 2, ly - 8, 3, 2, C_CYAN);
        gfx_line(lx - 7, ly + 3, lx - 11, ly + 9, RGB(216, 220, 232));
        gfx_line(lx + 6, ly + 3, lx + 10, ly + 9, RGB(216, 220, 232));
        gfx_rect(lx - 13, ly + 9, 5, 1, RGB(216, 220, 232));
        gfx_rect(lx + 8, ly + 9, 5, 1, RGB(216, 220, 232));
        if (l_burn && !stars) {
            int f = (g_frame / 2) % 3;
            gfx_rect(lx - 2, ly + 3, 4, 7 + f * 2, C_ORANGE);
            gfx_rect(lx - 1, ly + 3, 2, 4 + f, RGB(255, 242, 160));
        }
    }
    gfx_text(6, 18, "FUEL", C_DIM, 1);
    gfx_frame(34, 17, 62, 9, C_DIM);
    gfx_rect(36, 19, (int)(58 * clampf(l_fuel / 100, 0, 1)), 5,
             l_fuel < 30 ? C_RED : C_GREEN);
    snprintf(buf, sizeof buf, "SPEED %d %s", l_vy > 0 ? (int)(l_vy * 10) : 0,
             l_vy < 1.0f ? "OK TO LAND" : "TOO FAST!");
    gfx_text(104, 18, buf, l_vy < 1.0f ? C_GREEN : C_HOT, 1);
    draw_msg(70);
    snprintf(buf, sizeof buf, "TRY %d OF 3", l_tries + 1 > 3 ? 3 : l_tries + 1);
    draw_hud("TOUCHDOWN", buf, "SPACE: ENGINE   LEFT / RIGHT: STEER");
}

const Game game_moon = { moon_start, moon_key, moon_update, moon_render,
                         result };
