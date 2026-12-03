/* Checks the parts of the game that have right and wrong answers: the
 * coding puzzles, the maths questions and the fact bank. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/cs.h"
#include "../src/maths.h"
#include "../src/sim.h"
#include "../src/trivia.h"

/* the test build has no screen or keyboard */
int plat_held(int key) { (void)key; return 0; }

static int fails;

#define CHECK(cond, ...) \
    do { \
        if (!(cond)) { \
            fails++; \
            printf("FAIL: "); \
            printf(__VA_ARGS__); \
            printf("\n"); \
        } \
    } while (0)

/* Build a program from a string: F L R G, x2..x9 opens a REPEAT, ';' closes
 * it. Returns 0 if it did not fit. */
static int build(RProg *p, const char *s, int max)
{
    rprog_clear(p);
    for (; *s; s++) {
        int ok = 1;
        switch (*s) {
        case 'F': ok = rprog_add(p, R_FWD, max); break;
        case 'L': ok = rprog_add(p, R_LEFT, max); break;
        case 'R': ok = rprog_add(p, R_RIGHT, max); break;
        case 'G': ok = rprog_add(p, R_GRAB, max); break;
        case 'x':
            ok = rprog_add(p, R_REPEAT, max);
            rprog_count(p, *++s - '0');
            break;
        case ';': rprog_close(p); break;
        }
        if (!ok)
            return 0;
    }
    rprog_close(p);
    return 1;
}

static int play(const RPuzzle *z, const RProg *p)
{
    RRun r;
    rover_reset(&r, z);
    for (int i = 0; i < 500 && r.state == RS_RUN; i++)
        rover_step(&r, z, p);
    return r.state;
}

static void test_rover(void)
{
    static const char *solution[ROVER_PUZZLES] = {
        "FFFG", "FFFLFFG", "x6F;G", "x4F;Lx4F;G", "x4FLFR;G",
        "x2FFFLFFR;G" };
    RProg p;

    for (int i = 0; i < ROVER_PUZZLES; i++) {
        const RPuzzle *z = &rover_puzzles[i];
        int samples = 0, starts = 0;
        for (int y = 0; y < R_ROWS; y++) {
            CHECK(strlen(z->map[y]) == R_COLS, "puzzle %d row %d width", i, y);
            for (int x = 0; x < R_COLS; x++) {
                samples += z->map[y][x] == 'S';
                starts += strchr(">v<^", z->map[y][x]) != NULL;
            }
        }
        CHECK(samples == 1 && starts == 1, "puzzle %d needs one start, one "
              "sample", i);
        CHECK(build(&p, solution[i], z->max), "puzzle %d: solution too long",
              i);
        CHECK(play(z, &p) == RS_WIN, "puzzle %d: solution does not win", i);
        CHECK(p.n == z->par && rover_stars(z, &p) == 3,
              "puzzle %d: solution is %d lines, par %d", i, p.n, z->par);
        CHECK(strlen(z->tip) <= 44, "puzzle %d: tip too long", i);
        build(&p, "", z->max);
        CHECK(play(z, &p) == RS_END, "puzzle %d: empty program", i);
        build(&p, "G", z->max);
        CHECK(play(z, &p) == RS_END, "puzzle %d: grab at the start", i);
    }
    /* driving off the map or into a rock stops the run */
    build(&p, "LF", 9);
    CHECK(play(&rover_puzzles[0], &p) == RS_RUN ||
          play(&rover_puzzles[0], &p) == RS_END, "one step north is fine");
    build(&p, "RRF", 9);
    CHECK(play(&rover_puzzles[0], &p) == RS_BUMP, "off the west edge");
    build(&p, "FLFFF", 9);
    CHECK(play(&rover_puzzles[1], &p) == RS_BUMP, "into a rock");
    /* puzzle 3 cannot be done without REPEAT */
    CHECK(!build(&p, "FFFFFFG", rover_puzzles[2].max),
          "puzzle 2 should not fit without REPEAT");
    /* a REPEAT with nothing in it does nothing */
    build(&p, "x3;FFFG", 9);
    CHECK(play(&rover_puzzles[0], &p) == RS_WIN, "empty REPEAT");
    /* deleting the last line of a block reopens it */
    build(&p, "x2F;", 9);
    rprog_add(&p, R_LEFT, 9);
    CHECK(!p.line[2].in, "line after a closed block is outside it");
    rprog_del(&p);
    CHECK(p.open, "block reopens after deleting back into it");
}

static void test_flyby(void)
{
    static const unsigned char sol[FLYBY_PUZZLES][F_TICKS] = {
        { F_PLUTO, F_WAIT, F_SNAP, F_CHARON, F_SNAP, F_WAIT },
        { F_CHARON, F_SNAP, F_PLUTO, F_SNAP, F_WAIT, F_WAIT },
        { F_PLUTO, F_SNAP, F_CHARON, F_SNAP, F_PLUTO, F_SNAP } };
    static const unsigned char bad[F_TICKS] = { F_SNAP, F_SNAP, F_SNAP,
                                                F_SNAP, F_SNAP, F_SNAP };
    int got[F_MAXWIN];

    for (int i = 0; i < FLYBY_PUZZLES; i++) {
        const FPuzzle *z = &flyby_puzzles[i];
        CHECK(flyby_run(z, sol[i], F_TICKS, got) == z->nw,
              "flyby %d: solution misses a photo", i);
        CHECK(flyby_run(z, bad, F_TICKS, got) == 0,
              "flyby %d: snapping without turning should get nothing", i);
        CHECK(flyby_run(z, sol[i], 1, got) == 0, "flyby %d: one command", i);
        for (int k = 0; k < z->nw; k++)
            CHECK(z->w[k].lo >= 1 && z->w[k].hi < F_TICKS &&
                  z->w[k].lo <= z->w[k].hi, "flyby %d: window %d", i, k);
    }
}

static int eval(const char *text)
{
    int a, b;
    char op;
    if (sscanf(text, "%d %c %d", &a, &op, &b) != 3)
        return -99999;
    return op == '+' ? a + b : op == '-' ? a - b : op == 'X' ? a * b : a / b;
}

static void test_maths(void)
{
    for (int level = 0; level < 3; level++)
        for (int n = 0; n < 3000; n++) {
            Sum s;
            Countdown c;
            maths_sum(&s, level);
            CHECK(s.opt[s.right] == eval(s.text), "sum %s: answer %d", s.text,
                  s.opt[s.right]);
            CHECK(strlen(s.text) <= 9, "sum %s too wide", s.text);
            for (int i = 0; i < 4; i++) {
                CHECK(s.opt[i] >= 0 && s.opt[i] < 1000, "sum %s: option %d",
                      s.text, s.opt[i]);
                for (int k = 0; k < i; k++)
                    CHECK(s.opt[i] != s.opt[k], "sum %s: repeated option",
                          s.text);
            }
            if (level == 0)
                CHECK(eval(s.text) <= 20, "cadet sum %s too big", s.text);
            maths_countdown(&c, level);
            for (int i = 1; i < 4; i++)
                CHECK(c.seq[i - 1] - c.seq[i] == c.seq[0] - c.seq[1],
                      "countdown is uneven");
            CHECK(c.opt[c.right] == c.seq[3] - (c.seq[0] - c.seq[1]) &&
                  c.opt[c.right] > 0, "countdown answer");
            CHECK(c.opt[0] != c.opt[1] && c.opt[1] != c.opt[2] &&
                  c.opt[0] != c.opt[2] && c.opt[0] > 0 && c.opt[1] > 0 &&
                  c.opt[2] > 0, "countdown options");
        }
}

static void all_glyphs(const char *s, const char *what)
{
    for (const char *p = s; *p; p++)
        CHECK(gfx_has_glyph(*p), "%s: no glyph for '%c' in \"%s\"", what, *p,
              s);
}

static void test_trivia(void)
{
    for (int s = 0; s < S_COUNT; s++)
        for (int i = 0; i < FACTS_PER_STOP; i++) {
            const Fact *f = &g_facts[s][i];
            CHECK(f->card && f->q, "stop %d fact %d is missing", s, i);
            if (!f->card || !f->q)
                continue;
            all_glyphs(f->card, "card");
            all_glyphs(f->q, "question");
            /* the card and question must fit the space the screens give */
            CHECK(gfx_text_wrap(0, 0, 232, f->card, 0, 2, 0, 0) <= 6,
                  "card too long: %s", f->card);
            CHECK(gfx_text_wrap(0, 0, 300, f->q, 0, 2, 1, 0) <= 2,
                  "question too long: %s", f->q);
            for (int a = 0; a < 4; a++) {
                CHECK(f->a[a] && strlen(f->a[a]) <= 22, "answer too long: %s",
                      f->a[a] ? f->a[a] : "(none)");
                all_glyphs(f->a[a], "answer");
                for (int b = 0; b < a; b++)
                    CHECK(strcmp(f->a[a], f->a[b]), "repeated answer \"%s\" "
                          "in: %s", f->a[a], f->q);
            }
        }
}

int main(void)
{
    rnd_seed(12345);
    test_rover();
    test_flyby();
    test_maths();
    test_trivia();
    if (fails) {
        printf("%d checks failed\n", fails);
        return 1;
    }
    printf("all checks passed: %d rover puzzles, %d flyby plans, %d facts\n",
           ROVER_PUZZLES, FLYBY_PUZZLES, S_COUNT * FACTS_PER_STOP);
    return 0;
}
