/* The screens around the games: title, star map, mission briefing, fact
 * cards, quiz, results, logbook. Also the save file. */
#include "app.h"

#include <stdlib.h>
#include <time.h>

#include "cs.h"
#include "maths.h"
#include "trivia.h"

enum {
    SC_TEST, SC_TITLE, SC_MAP, SC_INTRO, SC_GAME, SC_GAMEDONE, SC_FACTS,
    SC_QUIZ, SC_RESULT, SC_LOG
};

int g_mars_next, g_record;

static int screen, running = 1, level = 1, unlock_all;
static int cur = S_EARTH, map_from, map_dir, map_t0 = -100;
static unsigned char gstars[S_COUNT], qstars[S_COUNT], seen[S_COUNT];
static int enter_t;          /* frame the current screen was entered */
static int game_stars, newly_open = -1;

/* quiz */
#define QUIZ_N 5
typedef struct {
    char q[72];
    char opt[4][24];
    int right;
} Question;
static Question quiz[QUIZ_N];
static int picked[4], card_i, quiz_i, quiz_sel, quiz_right, answered,
    answer_t;

static const char *short_name[S_COUNT] = {
    "SUN", "MERCURY", "VENUS", "EARTH", "MOON", "MARS", "BELT", "JUPITER",
    "SATURN", "URANUS", "NEPTUNE", "PLUTO", "VOYAGER", "TRAPP-1" };

/* ---- save file ---- */

static const char *save_path(void)
{
    static char path[512];
    const char *e = getenv("STAREXPLORER_SAVE");
    if (e && *e)
        return e;
    e = getenv("HOME");
    snprintf(path, sizeof path, "%s/.starexplorer_save", e ? e : ".");
    return path;
}

static void save(void)
{
    FILE *f = fopen(save_path(), "w");
    if (!f)
        return;
    fprintf(f, "CS1 %d %d %d %d\n", level, g_mars_next, g_record, cur);
    for (int i = 0; i < S_COUNT; i++)
        fprintf(f, "%d %d %d\n", gstars[i], qstars[i], seen[i]);
    fclose(f);
}

static void load(void)
{
    FILE *f = fopen(save_path(), "r");
    int lv, mn, rec, at;
    if (!f)
        return;
    if (fscanf(f, "CS1 %d %d %d %d", &lv, &mn, &rec, &at) == 4) {
        level = lv < 0 ? 0 : lv > 2 ? 2 : lv;
        g_mars_next = mn < 0 ? 0 : mn;
        g_record = rec;
        if (at >= 0 && at < S_COUNT)
            cur = at;
        for (int i = 0; i < S_COUNT; i++) {
            int g, q, s;
            if (fscanf(f, "%d %d %d", &g, &q, &s) != 3)
                break;
            gstars[i] = (unsigned char)(g < 0 ? 0 : g > 3 ? 3 : g);
            qstars[i] = (unsigned char)(q < 0 ? 0 : q > 3 ? 3 : q);
            seen[i] = (unsigned char)s;
        }
    }
    fclose(f);
}

/* ---- which stops are open ---- */

static int before(int s) /* the stop that opens s, or -1 */
{
    switch (s) {
    case S_EARTH: return -1;
    case S_VENUS: return S_MARS;
    case S_MERCURY: return S_VENUS;
    case S_SUN: return S_MERCURY;
    default: return s - 1;
    }
}

static int is_open(int s)
{
    int b = before(s);
    return unlock_all || b < 0 || gstars[b] > 0;
}

static int total_stars(void)
{
    int n = 0;
    for (int i = 0; i < S_COUNT; i++)
        n += gstars[i] + qstars[i];
    return n;
}

static void go(int sc)
{
    screen = sc;
    enter_t = g_frame;
}

/* ---- quiz set-up ---- */

static void shuffle(int *a, int n)
{
    for (int i = n - 1; i > 0; i--) {
        int j = rnd_n(i + 1), t = a[i];
        a[i] = a[j];
        a[j] = t;
    }
}

static void fact_question(Question *q, const Fact *f)
{
    int order[4] = { 0, 1, 2, 3 };
    shuffle(order, 4);
    snprintf(q->q, sizeof q->q, "%s", f->q);
    for (int i = 0; i < 4; i++) {
        snprintf(q->opt[i], sizeof q->opt[i], "%s", f->a[order[i]]);
        if (order[i] == 0)
            q->right = i;
    }
}

static void start_facts(void)
{
    int order[FACTS_PER_STOP], n = 0, maths_at = 2 + rnd_n(3), k = 0;
    Sum s;

    /* facts not seen yet come first */
    for (int pass = 0; pass < 2; pass++) {
        int from = n;
        for (int i = 0; i < FACTS_PER_STOP; i++)
            if (((seen[cur] >> i) & 1) == pass)
                order[n++] = i;
        shuffle(order + from, n - from);
    }
    for (int i = 0; i < 4; i++)
        picked[i] = order[i];
    shuffle(order, 4); /* ask in a different order from the cards */
    for (int i = 0; i < QUIZ_N; i++) {
        if (i == maths_at) {
            maths_sum(&s, level);
            snprintf(quiz[i].q, sizeof quiz[i].q, "QUICK SUM: %s = ?", s.text);
            for (int j = 0; j < 4; j++)
                snprintf(quiz[i].opt[j], sizeof quiz[i].opt[j], "%d",
                         s.opt[j]);
            quiz[i].right = s.right;
        } else {
            fact_question(&quiz[i], &g_facts[cur][order[k++]]);
        }
    }
    card_i = quiz_i = quiz_sel = quiz_right = answered = 0;
    go(SC_FACTS);
}

static void finish_visit(void)
{
    int q = quiz_right >= 5 ? 3 : quiz_right >= 3 ? 2 : 1;

    if (q > qstars[cur])
        qstars[cur] = (unsigned char)q;
    for (int i = 0; i < 4; i++)
        seen[cur] |= (unsigned char)(1 << picked[i]);
    save();
    go(SC_RESULT);
}

/* ---- keys ---- */

void app_init(int test_screen)
{
    const char *e = getenv("STAREXPLORER_UNLOCK_ALL");
    unlock_all = e && *e == '1';
    e = getenv("STAREXPLORER_SEED");
    rnd_seed(e ? (unsigned)atoi(e) : (unsigned)time(NULL));
    load();
    go(test_screen ? SC_TEST : SC_TITLE);
}

int app_running(void) { return running; }

static void map_move(int d)
{
    int n = cur + d;
    if (n < 0 || n >= S_COUNT)
        return;
    map_from = cur;
    map_dir = d;
    map_t0 = g_frame;
    cur = n;
}

void app_key(int key)
{
    int k;

    if (key == K_QUIT) {
        running = 0;
        return;
    }
    if (screen == SC_GAME) {
        if (key == K_ESC)
            go(SC_MAP);
        else
            g_stops[cur].g->key(key);
        return;
    }
    k = key_nav(key);
    switch (screen) {
    case SC_TEST:
        running = 0;
        break;
    case SC_TITLE:
        if (k == K_LEFT && level > 0) level--;
        else if (k == K_RIGHT && level < 2) level++;
        else if (k == K_ENTER || k == ' ') { save(); go(SC_MAP); }
        else if (k == K_ESC) running = 0;
        break;
    case SC_MAP:
        if (k == K_LEFT) map_move(-1);
        else if (k == K_RIGHT) map_move(1);
        else if (key == 'L') go(SC_LOG);
        else if (k == K_ESC) go(SC_TITLE);
        else if ((k == K_ENTER || k == ' ') && is_open(cur)) go(SC_INTRO);
        break;
    case SC_INTRO:
        if (k == K_ESC) go(SC_MAP);
        else if (k == K_ENTER || k == ' ') {
            g_stops[cur].g->start(level);
            go(SC_GAME);
        }
        break;
    case SC_GAMEDONE:
        if (k == K_ENTER && g_frame - enter_t > 15)
            start_facts();
        else if (k == K_ESC) go(SC_MAP);
        break;
    case SC_FACTS:
        if (k == K_ESC) go(SC_MAP);
        else if (k == K_LEFT && card_i > 0) card_i--;
        else if (k == K_ENTER || k == K_RIGHT || k == ' ') {
            if (++card_i >= 4)
                go(SC_QUIZ);
        }
        break;
    case SC_QUIZ:
        if (k == K_ESC) { go(SC_MAP); break; }
        if (answered) {
            if ((k == K_ENTER || k == ' ') && g_frame - answer_t > 8)
                answer_t = -1000; /* move on now */
            break;
        }
        if (k == K_LEFT || k == K_RIGHT) quiz_sel ^= 1;
        else if (k == K_UP || k == K_DOWN) quiz_sel ^= 2;
        else if (k == K_ENTER || k == ' ') {
            answered = 1;
            answer_t = g_frame;
            if (quiz_sel == quiz[quiz_i].right)
                quiz_right++;
        }
        break;
    case SC_RESULT:
        if (k == K_ENTER || k == K_ESC || k == ' ') go(SC_MAP);
        break;
    case SC_LOG:
        go(SC_MAP);
        break;
    }
}

void app_update(void)
{
    g_frame++;
    if (screen == SC_GAME) {
        const Game *g = g_stops[cur].g;
        g->update();
        game_stars = g->result();
        if (game_stars > 0) {
            /* finishing the game is what opens the next stop, so it is
             * saved now, even if the quiz is skipped */
            newly_open = -1;
            for (int s = 0; s < S_COUNT; s++)
                if (before(s) == cur && gstars[cur] == 0)
                    newly_open = s;
            if (game_stars > gstars[cur])
                gstars[cur] = (unsigned char)game_stars;
            save();
            go(SC_GAMEDONE);
        }
    } else if (screen == SC_QUIZ && answered &&
               g_frame - answer_t > (quiz_sel == quiz[quiz_i].right ? 30 : 75)) {
        answered = 0;
        quiz_sel = 0;
        if (++quiz_i >= QUIZ_N)
            finish_visit();
    }
}

/* ---- drawing ---- */

static void star_row(int cx, int y, int n, int of, int scale)
{
    int w = of * 8 * scale, x = cx - w / 2;
    for (int i = 0; i < of; i++)
        gfx_text(x + i * 8 * scale, y, "*", i < n ? C_YEL : C_LINE, scale);
}

static void draw_title(void)
{
    static const char *lv[] = { "CADET", "PILOT", "COMMANDER" };
    static const char *age[] = { "ABOUT AGE 7", "ABOUT AGE 8 TO 9",
                                 "ABOUT AGE 10" };
    int x = 80;

    gfx_clear(C_SPACE);
    draw_stars(41, 6);
    rings(262, 56, 30, .3f, -.38f, RING_SATURN, 0);
    sphere(262, 56, 30, T_SATURN, NOW * .6f, -.38f, 0);
    rings(262, 56, 30, .3f, -.38f, RING_SATURN, 1);
    gfx_text_center(124, 16, "STAR", C_WHITE, 4);
    gfx_text_center(124, 52, "EXPLORER", C_YEL, 3);
    draw_nova(22, 92, 4);
    gfx_text(80, 94, "HI! I'M NOVA.", C_WHITE, 1);
    gfx_text(80, 105, "PICK A LEVEL:", C_DIM, 1);
    for (int i = 0; i < 3; i++) {
        int w = gfx_textw(lv[i], 1) + 10;
        if (i == level) {
            gfx_rect(x, 118, w, 13, C_YEL);
            gfx_text(x + 5, 121, lv[i], C_SPACE, 1);
        } else {
            gfx_frame(x, 118, w, 13, C_LINE);
            gfx_text(x + 5, 121, lv[i], C_DIM, 1);
        }
        x += w + 6;
    }
    gfx_text(80, 136, age[level], C_DIM, 1);
    if ((g_frame / 15) % 4 != 3)
        gfx_text_center(160, 154, "LEFT / RIGHT: LEVEL   ENTER: FLY", C_CYAN,
                        1);
}

static void draw_map(void)
{
    const Stop *s = &g_stops[cur];
    float e = (float)(g_frame - map_t0) / 18.0f;
    char buf[40];
    int b;

    gfx_clear(C_SPACE);
    if (e > 1)
        e = 1;
    e = 1 - (1 - e) * (1 - e) * (1 - e);
    draw_stars(3, 0);
    gfx_clip(0, 11, SW, 132);
    if (e < 1)
        body_draw(map_from, 160 - (int)((float)map_dir * e * 330), 70, NOW);
    body_draw(cur, 160 + (int)((float)map_dir * (1 - e) * 330), 70,
              NOW + (1 - e) * 3);
    gfx_noclip();
    if (!is_open(cur) && e >= 1)
        gfx_blend(0, 11, SW, 121, 0, 150);

    for (int i = 0; i < S_COUNT; i++) {
        uint16_t c = i == cur ? C_YEL : gstars[i] ? C_CYAN : C_LINE;
        int big = i == cur;
        gfx_rect(107 + i * 8 - big, 5 - big, 3 + big * 2, 3 + big * 2, c);
    }
    snprintf(buf, sizeof buf, "* %d", total_stars());
    gfx_text(4, 3, buf, C_YEL, 1);
    gfx_text_right(316, 3, "L: LOG", C_DIM, 1);
    if (cur > 0)
        gfx_text(5, 64, "<", C_DIM, 2);
    if (cur < S_COUNT - 1)
        gfx_text(305, 64, ">", C_DIM, 2);

    gfx_text_center(160, 134, s->name, C_WHITE, 2);
    b = before(cur);
    if (!is_open(cur)) {
        gfx_text_center(160, 60, "LOCKED", C_WHITE, 2);
        snprintf(buf, sizeof buf, "VISIT %s FIRST", short_name[b]);
        gfx_text_center(160, 154, buf, C_HOT, 1);
    } else if (gstars[cur]) {
        star_row(160, 153, gstars[cur] + qstars[cur], 6, 1);
    } else if ((g_frame / 15) % 4 != 3) {
        gfx_text_center(160, 154, "ENTER: VISIT", C_CYAN, 1);
    }
    gfx_text_center(160, 123, s->tag, C_DIM, 1);
}

static void draw_intro(void)
{
    const Stop *s = &g_stops[cur];
    int y;

    gfx_clear(C_NAVY);
    gfx_rect(0, 0, SW, 26, C_LINE);
    gfx_text(8, 3, s->name, C_DIM, 1);
    gfx_text(8, 13, s->game, C_YEL, 1);
    gfx_text_right(312, 8, "MISSION", C_CYAN, 1);
    gfx_text(8, 32, "THE REAL MISSION", C_CYAN, 1);
    y = 43 + 9 * gfx_text_wrap(8, 43, 306, s->based, C_WHITE, 1, 0, 1);
    gfx_text(8, y + 2, "YOUR MISSION", C_CYAN, 1);
    gfx_text_wrap(8, y + 13, 306, s->how, C_WHITE, 1, 0, 1);
    if ((g_frame / 15) % 4 != 3)
        gfx_text_center(160, 158, "ENTER: START", C_YEL, 1);
}

static void small_body(int x, int y)
{
    int t = g_stops[cur].g == &game_voyager ? -1
          : g_stops[cur].g == &game_trappist ? -2
          : cur == S_BELT ? T_CERES : cur;
    if (t == -1) {
        gfx_circ(x, y, 22, RGB(232, 184, 48));
        for (int r = 18; r > 6; r -= 4)
            gfx_ell(x, y, r, r, RGB(184, 138, 24), 0);
        gfx_circ(x, y, 3, C_SPACE);
    } else if (t == -2) {
        gfx_circ(x, y, 22, RGB(216, 58, 28));
        gfx_circ(x, y, 16, RGB(255, 122, 74));
    } else {
        if (cur == S_SATURN)
            rings(x, y, 16, .3f, -.38f, RING_SATURN, 0);
        sphere(x, y, cur == S_SATURN ? 16 : 22, t, NOW * .6f,
               cur == S_SATURN ? -.38f : cur == S_URANUS ? 1.42f : .2f,
               cur == S_SUN);
        if (cur == S_SATURN)
            rings(x, y, 16, .3f, -.38f, RING_SATURN, 1);
    }
}

static void draw_facts(void)
{
    char buf[40];

    gfx_clear(C_NAVY);
    gfx_rect(0, 0, SW, 16, C_LINE);
    gfx_text(8, 5, "DID YOU KNOW?", C_YEL, 1);
    snprintf(buf, sizeof buf, "%s  %d/4", short_name[cur], card_i + 1);
    gfx_text_right(312, 5, buf, C_DIM, 1);
    gfx_rect(8, 24, 64, 76, C_SPACE);
    gfx_clip(8, 24, 72, 100);
    small_body(40, 62);
    gfx_noclip();
    draw_nova(28, 108, 2);
    gfx_text_wrap(82, 28, 232, g_facts[cur][picked[card_i]].card, C_WHITE, 2,
                  0, 1);
    gfx_text(8, 158, card_i ? "LEFT: BACK" : "READ THESE FOR THE QUIZ", C_DIM,
             1);
    gfx_text_right(312, 158, card_i < 3 ? "ENTER: NEXT" : "ENTER: QUIZ",
                   C_CYAN, 1);
}

static void draw_quiz(void)
{
    const Question *q = &quiz[quiz_i];
    char buf[40];

    gfx_clear(C_NAVY);
    gfx_rect(0, 0, SW, 16, C_LINE);
    gfx_text(8, 5, "MISSION QUIZ", C_CYAN, 1);
    snprintf(buf, sizeof buf, "%d OF %d", quiz_i + 1, QUIZ_N);
    gfx_text_right(312, 5, buf, C_YEL, 1);
    gfx_text_wrap(10, gfx_text_wrap(10, 0, 300, q->q, 0, 2, 1, 0) > 1 ? 24 : 33,
                  300, q->q, C_WHITE, 2, 1, 1);
    for (int i = 0; i < 4; i++) {
        int x = 10 + (i % 2) * 154, y = 70 + (i / 2) * 36;
        int big = strlen(q->opt[i]) <= 11;
        uint16_t edge = i == quiz_sel ? C_YEL : C_LINE;
        uint16_t fill = i == quiz_sel ? C_LINE : C_PANEL;
        if (answered && i == q->right) {
            fill = RGB(30, 110, 60);
            edge = C_GREEN;
        } else if (answered && i == quiz_sel) {
            fill = RGB(120, 40, 36);
            edge = C_RED;
        }
        gfx_rect(x, y, 146, 30, fill);
        gfx_frame(x, y, 146, 30, edge);
        if (i == quiz_sel && !answered)
            gfx_frame(x + 1, y + 1, 144, 28, edge);
        gfx_text_center(x + 73, y + (big ? 8 : 11), q->opt[i], C_WHITE,
                        big ? 2 : 1);
    }
    if (!answered)
        gfx_text_center(160, 152, "ARROWS: MOVE   ENTER: ANSWER", C_DIM, 1);
    else if (quiz_sel == q->right)
        gfx_text_center(160, 148, "RIGHT!", C_GREEN, 2);
    else
        gfx_text_center(160, 152, "THE GREEN ONE IS RIGHT. ENTER: GO ON",
                        C_DIM, 1);
}

static void draw_gamedone(void)
{
    g_stops[cur].g->render();
    gfx_blend(0, 0, SW, SH, 0, 120);
    gfx_rect(60, 42, 200, 86, C_NAVY);
    gfx_frame(60, 42, 200, 86, C_YEL);
    gfx_text_center(160, 52, "MISSION DONE!", C_WHITE, 2);
    star_row(160, 76, game_stars, 3, 3);
    if (g_frame - enter_t > 15 && (g_frame / 15) % 4 != 3)
        gfx_text_center(160, 112, "ENTER: MISSION QUIZ", C_CYAN, 1);
}

static void draw_result(void)
{
    char buf[48];

    gfx_clear(C_SPACE);
    draw_stars(9, 4);
    gfx_text_center(160, 10, g_stops[cur].name, C_WHITE, 2);
    gfx_text(70, 42, "GAME", C_DIM, 2);
    star_row(210, 42, game_stars, 3, 2);
    gfx_text(70, 66, "QUIZ", C_DIM, 2);
    star_row(210, 66, quiz_right >= 5 ? 3 : quiz_right >= 3 ? 2 : 1, 3, 2);
    snprintf(buf, sizeof buf, "%d OF %d RIGHT", quiz_right, QUIZ_N);
    gfx_text_center(160, 90, buf, C_DIM, 1);
    if (newly_open >= 0) {
        snprintf(buf, sizeof buf, "NEW STOP: %s", short_name[newly_open]);
        gfx_text_center(160, 108, buf, C_GREEN, 2);
    } else {
        snprintf(buf, sizeof buf, "BEST HERE: %d OF 6",
                 gstars[cur] + qstars[cur]);
        gfx_text_center(160, 110, buf, C_CYAN, 1);
    }
    draw_nova(8, 126, 3);
    snprintf(buf, sizeof buf, "* %d STARS IN ALL", total_stars());
    gfx_text_center(170, 136, buf, C_YEL, 1);
    gfx_text_center(170, 154, "ENTER: STAR MAP", C_CYAN, 1);
}

static void draw_log(void)
{
    static const uint16_t tint[S_COUNT] = {
        RGB(255, 210, 63), RGB(168, 160, 152), RGB(232, 200, 112),
        RGB(58, 138, 208), RGB(196, 196, 200), RGB(206, 98, 52),
        RGB(140, 132, 120), RGB(214, 178, 134), RGB(226, 200, 140),
        RGB(150, 222, 226), RGB(44, 84, 210), RGB(186, 150, 116),
        RGB(232, 184, 48), RGB(216, 58, 28) };
    static const char *item[] = { "HELLO", "WHALES", "MAP", "MUSIC", "PHOTO",
                                  "RAIN", "LAUGH", "HEART" };
    char buf[64];

    gfx_clear(C_SPACE);
    gfx_rect(0, 0, SW, 16, C_LINE);
    gfx_text(8, 5, "LOGBOOK", C_CYAN, 1);
    gfx_text(64, 5, "ANY KEY: BACK", C_DIM, 1);
    snprintf(buf, sizeof buf, "* %d OF %d", total_stars(), S_COUNT * 6);
    gfx_text_right(312, 5, buf, C_YEL, 1);
    for (int i = 0; i < S_COUNT; i++) {
        int x = 8 + (i % 5) * 61, y = 20 + (i / 5) * 45, done = gstars[i] > 0;
        gfx_frame(x, y, 59, 43, i == cur ? C_YEL : C_LINE);
        if (done) {
            gfx_circ(x + 29, y + 11, 8, tint[i]);
            gfx_blend(x + 24, y + 6, 3, 3, C_WHITE, 110);
            if (i == S_SATURN)
                gfx_ell(x + 29, y + 11, 14, 3, RGB(184, 160, 112), 0);
        } else {
            gfx_circ(x + 29, y + 11, 8, RGB(22, 26, 44));
            gfx_text_center(x + 30, y + 8, is_open(i) ? "!" : "?",
                            is_open(i) ? C_CYAN : RGB(58, 66, 112), 1);
        }
        gfx_text_center(x + 30, y + 23, short_name[i],
                        done ? C_WHITE : is_open(i) ? C_DIM : RGB(58, 66, 112),
                        1);
        snprintf(buf, sizeof buf, "*%d/6", gstars[i] + qstars[i]);
        gfx_text_center(x + 30, y + 33, buf, done ? C_YEL : C_LINE, 1);
    }
    if (g_record) {
        int n = snprintf(buf, sizeof buf, "RECORD:");
        for (int i = 0; i < 8; i++)
            if (g_record & (1 << i))
                n += snprintf(buf + n, sizeof buf - (size_t)n, " %s", item[i]);
        gfx_text_center(160, 159, buf, C_DIM, 1);
    }
}

static void draw_test(void)
{
    static const uint16_t bars[] = { RGB(255, 0, 0), RGB(0, 255, 0),
                                     RGB(0, 0, 255), RGB(255, 255, 255),
                                     RGB(255, 255, 0), RGB(0, 255, 255) };
    static const char *name[] = { "RED", "GREEN", "BLUE", "WHITE", "YELLOW",
                                  "CYAN" };
    gfx_clear(0);
    for (int i = 0; i < 6; i++) {
        gfx_rect(i * 53 + 1, 30, 52, 80, bars[i]);
        gfx_text_center(i * 53 + 27, 116, name[i], C_WHITE, 1);
    }
    gfx_text_center(160, 8, "SCREEN TEST", C_WHITE, 2);
    gfx_text_center(160, 136, plat_info(), C_WHITE, 1);
    gfx_text_center(160, 154, "ANY KEY: QUIT", C_DIM, 1);
}

void app_render(void)
{
    switch (screen) {
    case SC_TEST: draw_test(); break;
    case SC_TITLE: draw_title(); break;
    case SC_MAP: draw_map(); break;
    case SC_INTRO: draw_intro(); break;
    case SC_GAME: g_stops[cur].g->render(); break;
    case SC_GAMEDONE: draw_gamedone(); break;
    case SC_FACTS: draw_facts(); break;
    case SC_QUIZ: draw_quiz(); break;
    case SC_RESULT: draw_result(); break;
    default: draw_log(); break;
    }
}
