/* The two coding games: the Mars rover and the Pluto flyby. The rules are
 * in sim.c; this is the editor and the drawing. */
#include "app.h"
#include "game.h"
#include "sim.h"

/* ================= Mars: Rover code ================= */

#define STEP 9 /* frames per rover move */
static RProg prog;
static RRun run;
static const RPuzzle *pz;
static int m_idx, m_played, m_sum, m_running, m_step, m_after;
static int m_px, m_py; /* where the rover was before this step */

static void mars_load(void)
{
    m_idx = g_mars_next % ROVER_PUZZLES;
    pz = &rover_puzzles[m_idx];
    rprog_clear(&prog);
    rover_reset(&run, pz);
    m_running = m_after = 0;
}

static void mars_start(int level)
{
    game_begin(level);
    m_played = m_sum = 0;
    mars_load();
}

static void mars_add(int op)
{
    if (!rprog_add(&prog, op, pz->max))
        say(pz->max < 8 ? "NO ROOM! TRY X: REPEAT" : "NO ROOM FOR MORE LINES");
}

static void mars_key(int k)
{
    if (stars || m_running || m_after)
        return;
    switch (k) {
    case 'F': mars_add(R_FWD); break;
    case 'L': mars_add(R_LEFT); break;
    case 'R': mars_add(R_RIGHT); break;
    case 'G': mars_add(R_GRAB); break;
    case 'X': mars_add(R_REPEAT); break;
    case ' ': rprog_close(&prog); break;
    case K_BACK: rprog_del(&prog); break;
    case K_ENTER:
        if (!prog.n) {
            say("ADD SOME COMMANDS FIRST");
            break;
        }
        rprog_close(&prog);
        rover_reset(&run, pz);
        m_px = run.x;
        m_py = run.y;
        m_running = 1;
        m_step = 0;
        break;
    default:
        if (k >= '2' && k <= '9')
            rprog_count(&prog, k - '0');
        break;
    }
}

static void mars_update(void)
{
    if (stars)
        return;
    if (m_after) {
        if (--m_after)
            return;
        if (run.state == RS_WIN) {
            m_sum += rover_stars(pz, &prog);
            g_mars_next = (m_idx + 1) % ROVER_PUZZLES;
            if (++m_played >= 2)
                finish((m_sum + 1) / 2);
            else
                mars_load();
        } else {
            rover_reset(&run, pz); /* back to the editor, program kept */
            m_running = 0;
        }
        return;
    }
    if (!m_running || ++m_step < STEP)
        return;
    m_step = 0;
    m_px = run.x;
    m_py = run.y;
    switch (rover_step(&run, pz, &prog)) {
    case RS_WIN:
        say("SAMPLE COLLECTED!");
        m_after = 50;
        break;
    case RS_BUMP:
        say("BUMP! SOMETHING IS IN THE WAY");
        m_after = 50;
        break;
    case RS_END:
        say(run.missed_grab ? "NOTHING TO GRAB THERE"
                            : "DRIVE ONTO THE BLUE ROCK AND GRAB");
        m_after = 55;
        break;
    default: break;
    }
}

static const char *op_name(const RLine *l, char *buf, size_t n)
{
    static const char *names[] = { "FORWARD", "LEFT", "RIGHT", "GRAB" };
    if (l->op != R_REPEAT)
        return names[l->op];
    snprintf(buf, n, "REPEAT %d", l->n);
    return buf;
}

static void mars_render(void)
{
    static const int dx[] = { 1, 0, -1, 0 }, dy[] = { 0, 1, 0, -1 };
    const int ox = 8, oy = 14, cs = 26;
    float f = m_running && !m_after ? (float)m_step / STEP : 1;
    int rx, ry, top;
    char buf[40];

    gfx_rect(0, 11, 198, 148, RGB(184, 90, 48));
    for (int i = 0; i < 60; i++)
        gfx_rect((int)(hashf(i) * 196), 12 + (int)(hashf(i + 70) * 146), 2, 1,
                 hashf(i + 9) > .5f ? RGB(154, 72, 38) : RGB(204, 112, 68));
    for (int i = 0; i <= R_COLS; i++)
        gfx_blend(ox + i * cs, oy, 1, cs * R_ROWS, 0, 50);
    for (int i = 0; i <= R_ROWS; i++)
        gfx_blend(ox, oy + i * cs, cs * R_COLS, 1, 0, 50);
    for (int y = 0; y < R_ROWS; y++)
        for (int x = 0; x < R_COLS; x++) {
            int cx = ox + x * cs + 13, cy = oy + y * cs + 13;
            if (pz->map[y][x] == '#') {
                draw_rock(cx, cy, 8, RGB(92, 44, 28), x * 7 + y);
            } else if (pz->map[y][x] == 'S' && run.state != RS_WIN) {
                gfx_rect(cx - 3, cy - 5, 6, 10, C_CYAN);
                gfx_rect(cx - 5, cy - 3, 10, 6, C_CYAN);
                gfx_rect(cx - 1, cy - 3, 2, 2, C_WHITE);
            }
        }
    rx = ox + 13 + (int)(((float)m_px + (float)(run.x - m_px) * f) * (float)cs);
    ry = oy + 13 + (int)(((float)m_py + (float)(run.y - m_py) * f) * (float)cs);
    if (!m_running) {
        rx = ox + 13 + run.x * cs;
        ry = oy + 13 + run.y * cs;
    }
    gfx_rect(rx - 9, ry - 9, 18, 18, RGB(22, 22, 28));
    gfx_rect(rx - 7, ry - 7, 14, 14, RGB(232, 238, 245));
    gfx_rect(rx - 3, ry - 3, 6, 6,
             run.state == RS_WIN ? C_CYAN : RGB(170, 180, 200));
    gfx_rect(rx + dx[run.d] * 7 - 2, ry + dy[run.d] * 7 - 2, 4, 4, C_YEL);

    gfx_rect(198, 11, 122, 148, C_NAVY);
    gfx_text(204, 16, "PROGRAM", C_DIM, 1);
    snprintf(buf, sizeof buf, "%d/%d", prog.n, pz->max);
    gfx_text_right(316, 16, buf, prog.n >= pz->max ? C_HOT : C_DIM, 1);
    top = prog.n > 12 ? prog.n - 12 : 0;
    if (m_running && run.cur >= 0 && run.cur < top)
        top = run.cur;
    for (int i = 0; i < 12 && top + i < prog.n; i++) {
        const RLine *l = &prog.line[top + i];
        int y = 28 + i * 10;
        if (m_running && top + i == run.cur)
            gfx_rect(200, y - 2, 118, 10, C_LINE);
        if (l->in)
            gfx_rect(206, y - 2, 2, 10, C_YEL);
        else if (l->op == R_REPEAT) {
            gfx_rect(206, y + 3, 2, 5, C_YEL);
            gfx_rect(206, y + 3, 5, 2, C_YEL);
        }
        gfx_text(l->in ? 214 : 212, y, op_name(l, buf, sizeof buf),
                 l->op == R_REPEAT ? C_YEL : l->op == R_GRAB ? C_CYAN
                                                             : C_WHITE, 1);
    }
    if (!m_running && prog.n < pz->max && (g_frame / 10) % 2) {
        int y = 28 + (prog.n - top) * 10;
        gfx_rect(prog.open ? 214 : 212, y, 5, 7, C_DIM); /* the cursor */
    }
    if (!prog.n)
        gfx_text_wrap(204, 60, 112, "PRESS F TO ADD FORWARD", C_DIM, 1, 0, 1);
    draw_msg(72);
    snprintf(buf, sizeof buf, "%d/2", m_played + 1 > 2 ? 2 : m_played + 1);
    draw_hud(pz->tip, buf,
             prog.open && !m_running
                 ? "2-9: HOW MANY TIMES   SPACE: END REPEAT"
                 : "F L R G: ADD  X: REPEAT  DEL  ENTER: RUN");
}

const Game game_mars = { mars_start, mars_key, mars_update, mars_render,
                         result };

/* ================= Pluto: Program the flyby ================= */

#define TICK 20 /* frames per tick of the clock */
static unsigned char plan[F_TICKS];
static const FPuzzle *fz;
static int p_n, p_idx, p_running, p_frame, p_tries, p_after, p_got[F_MAXWIN],
    p_count;

static void pluto_load(int i)
{
    p_idx = i;
    fz = &flyby_puzzles[i];
    p_n = p_running = p_after = 0;
    memset(p_got, 0, sizeof p_got);
}

static void pluto_start(int level)
{
    game_begin(level);
    p_tries = 0;
    pluto_load(0);
}

static void pluto_add(int op)
{
    if (p_n < F_TICKS)
        plan[p_n++] = (unsigned char)op;
    else
        say("THE CLOCK ONLY HAS 6 TICKS");
}

static void pluto_key(int k)
{
    if (stars || p_running || p_after)
        return;
    switch (k) {
    case 'W': pluto_add(F_WAIT); break;
    case 'P': pluto_add(F_PLUTO); break;
    case 'C': pluto_add(F_CHARON); break;
    case 'S': pluto_add(F_SNAP); break;
    case K_BACK:
        if (p_n)
            p_n--;
        break;
    case K_ENTER:
        if (!p_n) {
            say("ADD SOME COMMANDS FIRST");
            break;
        }
        p_running = 1;
        p_frame = 0;
        p_tries++;
        memset(p_got, 0, sizeof p_got);
        break;
    default: break;
    }
}

static void pluto_update(void)
{
    if (stars)
        return;
    if (p_after) {
        if (--p_after)
            return;
        if (p_count == fz->nw) {
            if (p_idx + 1 >= FLYBY_PUZZLES)
                finish(p_tries <= 4 ? 3 : p_tries <= 7 ? 2 : 1);
            else
                pluto_load(p_idx + 1);
        } else {
            p_running = 0;
        }
        return;
    }
    if (!p_running)
        return;
    if (++p_frame >= F_TICKS * TICK) {
        p_count = flyby_run(fz, plan, p_n, p_got);
        say(p_count == fz->nw ? "ALL PHOTOS ON THEIR WAY HOME!"
                              : "MISSED ONE. CHANGE THE PLAN");
        p_after = 60;
    }
}

static int in_view(int target, int t)
{
    for (int i = 0; i < fz->nw; i++)
        if (fz->w[i].target == target && t >= fz->w[i].lo && t <= fz->w[i].hi)
            return 1;
    return 0;
}

static void pluto_render(void)
{
    static const char *names[] = { "WAIT", "TURN PLUTO", "TURN CHARON",
                                   "SNAP" };
    static const char letter[] = "WPCS";
    const int tx0 = 16, tw = 29;
    float p = p_running ? (float)p_frame / (F_TICKS * TICK) : 0;
    int t = p_running ? p_frame / TICK : -1;
    int sx = 8 + (int)(p * 184), sy = 118 - (int)(p * 14);
    int facing = t >= 0 ? flyby_facing(plan, p_n, t > 5 ? 5 : t) : -1;
    char buf[40];

    if (t > 5)
        t = 5;
    gfx_clear(C_SPACE);
    draw_stars(29, 0);
    sphere(112, 54, 24, T_PLUTO, NOW * .25f + .2f, -.3f, 0);
    sphere(164, 34, 10, T_MOON, NOW * .3f, 0, 0);
    gfx_text(96, 84, "PLUTO", C_DIM, 1);
    gfx_text(146, 50, "CHARON", C_DIM, 1);
    if (t >= 0 && in_view(F_PLUTO, t))
        gfx_ell(112, 54, 29, 29, C_GREEN, 1);
    if (t >= 0 && in_view(F_CHARON, t))
        gfx_ell(164, 34, 15, 15, C_GREEN, 1);
    for (int i = 0; i < 24; i++)
        gfx_rect(8 + i * 8, 118 - i * 6 / 10, 3, 1, C_LINE);
    gfx_rect(sx - 5, sy - 3, 10, 6, RGB(232, 216, 144));
    gfx_circ(sx, sy - 5, 4, RGB(216, 220, 232));
    gfx_rect(sx - 9, sy - 1, 4, 2, RGB(170, 180, 200));
    if (facing >= 0) {
        int ax = facing == F_PLUTO ? 112 : 164, ay = facing == F_PLUTO ? 54 : 34;
        int snap = t < p_n && plan[t] == F_SNAP && p_frame % TICK < 12;
        float a = atan2f((float)(ay - sy), (float)(ax - sx));
        for (int i = 0; i < 5; i++)
            gfx_px(sx + (int)(cosf(a) * (float)(8 + i * 5)),
                   sy + (int)(sinf(a) * (float)(8 + i * 5)),
                   snap ? C_WHITE : C_CYAN);
        if (snap) {
            int half = facing == F_PLUTO ? 30 : 15, ok = in_view(facing, t);
            gfx_frame(ax - half, ay - half + 2, half * 2, half * 2 - 4,
                      ok ? C_WHITE : C_HOT);
            gfx_text_center(112, 98, ok ? "CLICK!" : "NOT IN VIEW YET!",
                            ok ? C_WHITE : C_HOT, 1);
        }
    }
    /* the clock: when each world is in view, and the plan under it */
    gfx_rect(0, 126, 198, 33, C_NAVY);
    gfx_text(3, 128, "P", RGB(186, 150, 116), 1);
    gfx_text(3, 137, "C", C_DIM, 1);
    for (int i = 0; i < fz->nw; i++) {
        int y = fz->w[i].target == F_PLUTO ? 129 : 138;
        gfx_rect(tx0 + fz->w[i].lo * tw + 1, y,
                 (fz->w[i].hi - fz->w[i].lo + 1) * tw - 2, 5,
                 p_got[i] ? C_GREEN
                 : fz->w[i].target == F_PLUTO ? RGB(186, 150, 116) : C_DIM);
    }
    for (int i = 0; i <= F_TICKS; i++)
        gfx_rect(tx0 + i * tw, 128, 1, 17, C_LINE);
    for (int i = 0; i < p_n; i++) {
        char s[2] = { letter[plan[i]], 0 };
        gfx_text(tx0 + i * tw + 12, 149, s,
                 plan[i] == F_SNAP ? C_YEL : C_WHITE, 1);
    }
    if (p_running)
        gfx_rect(tx0 + (int)(p * F_TICKS * (float)tw), 127, 2, 30, C_YEL);

    gfx_rect(198, 11, 122, 148, C_NAVY);
    gfx_text(204, 16, "FLYBY PLAN", C_DIM, 1);
    snprintf(buf, sizeof buf, "%d/%d", p_n, F_TICKS);
    gfx_text_right(316, 16, buf, C_DIM, 1);
    for (int i = 0; i < p_n; i++) {
        int y = 30 + i * 12;
        if (p_running && i == t)
            gfx_rect(200, y - 2, 118, 11, C_LINE);
        snprintf(buf, sizeof buf, "%d %s", i + 1, names[plan[i]]);
        gfx_text(206, y, buf, plan[i] == F_SNAP ? C_YEL : C_WHITE, 1);
    }
    if (!p_running && p_n < F_TICKS && (g_frame / 10) % 2)
        gfx_rect(206, 30 + p_n * 12, 5, 7, C_DIM);
    gfx_text_wrap(204, 108, 114, fz->tip, C_CYAN, 1, 0, 1);
    draw_msg(74);
    snprintf(buf, sizeof buf, "PLAN %d/%d", p_idx + 1, FLYBY_PUZZLES);
    draw_hud("PROGRAM THE FLYBY", buf,
             "W WAIT  P PLUTO  C CHARON  S SNAP  ENTER: RUN");
}

const Game game_pluto = { pluto_start, pluto_key, pluto_update, pluto_render,
                          result };
