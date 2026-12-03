#include "sim.h"

#include <string.h>

const RPuzzle rover_puzzles[ROVER_PUZZLES] = {
    { { ".......",
        ".......",
        ">..S...",
        ".......",
        "......." }, 4, 6, "DRIVE TO THE BLUE ROCK. THEN GRAB." },
    { { ".......",
        "..#....",
        "...S...",
        ".#.....",
        ">...#.." }, 7, 9, "L AND R TURN THE ROVER ON THE SPOT." },
    { { ".......",
        "..#.#..",
        ">.....S",
        "...#...",
        "......." }, 3, 5, "TOO FAR FOR 5 LINES? PRESS X: REPEAT." },
    { { "....S..",
        ".#.....",
        "..#....",
        ".......",
        ">......" }, 6, 8, "TWO REPEATS, WITH A TURN BETWEEN." },
    { { "...#S..",
        "..#....",
        ".#..#..",
        "...#...",
        ">.#...." }, 6, 7, "A STAIRCASE: REPEAT FOUR MOVES." },
    { { "......S",
        "...#.#.",
        ".#.....",
        ".....#.",
        ">...#.." }, 9, 12, "THE SAME BEND TWICE. REPEAT IT ALL." },
};

void rprog_clear(RProg *p) { memset(p, 0, sizeof *p); }

int rprog_add(RProg *p, int op, int max)
{
    RLine *l;
    if (max > R_MAXLINES)
        max = R_MAXLINES;
    if (p->n >= max)
        return 0;
    l = &p->line[p->n++];
    l->op = (unsigned char)op;
    l->n = 2;
    l->in = (unsigned char)(op != R_REPEAT && p->open);
    if (op == R_REPEAT)
        p->open = 1;
    return 1;
}

void rprog_del(RProg *p)
{
    if (!p->n)
        return;
    p->n--;
    p->open = p->n > 0 && (p->line[p->n - 1].in ||
                           p->line[p->n - 1].op == R_REPEAT);
}

void rprog_count(RProg *p, int n)
{
    for (int i = p->n - 1; i >= 0; i--)
        if (p->line[i].op == R_REPEAT) {
            p->line[i].n = (unsigned char)n;
            return;
        }
}

void rprog_close(RProg *p) { p->open = 0; }

static char cell(const RPuzzle *z, int x, int y)
{
    if (x < 0 || y < 0 || x >= R_COLS || y >= R_ROWS)
        return '#';
    return z->map[y][x];
}

void rover_reset(RRun *r, const RPuzzle *z)
{
    memset(r, 0, sizeof *r);
    r->cur = -1;
    for (int y = 0; y < R_ROWS; y++)
        for (int x = 0; x < R_COLS; x++) {
            const char *dirs = ">v<^", *at = strchr(dirs, z->map[y][x]);
            if (z->map[y][x] != '.' && at) {
                r->x = x;
                r->y = y;
                r->d = (int)(at - dirs);
            }
        }
}

int rover_step(RRun *r, const RPuzzle *z, const RProg *p)
{
    static const int dx[] = { 1, 0, -1, 0 }, dy[] = { 0, 1, 0, -1 };

    if (r->state != RS_RUN)
        return r->state;
    for (;;) {
        const RLine *l;
        if (r->in_loop && (r->pc >= p->n || !p->line[r->pc].in)) {
            if (--r->loop_left > 0)
                r->pc = r->loop_start;
            else
                r->in_loop = 0;
            continue;
        }
        if (r->pc >= p->n)
            return r->state = RS_END;
        l = &p->line[r->pc];
        if (l->op == R_REPEAT) {
            r->loop_start = r->pc + 1;
            r->loop_left = l->n;
            r->pc++;
            r->in_loop = r->pc < p->n && p->line[r->pc].in && l->n > 0;
            continue;
        }
        r->cur = r->pc++;
        switch (l->op) {
        case R_FWD:
            if (cell(z, r->x + dx[r->d], r->y + dy[r->d]) == '#')
                return r->state = RS_BUMP;
            r->x += dx[r->d];
            r->y += dy[r->d];
            break;
        case R_LEFT: r->d = (r->d + 3) % 4; break;
        case R_RIGHT: r->d = (r->d + 1) % 4; break;
        default:
            if (cell(z, r->x, r->y) == 'S')
                return r->state = RS_WIN;
            r->missed_grab = 1;
            break;
        }
        return r->state;
    }
}

int rover_stars(const RPuzzle *z, const RProg *p)
{
    return p->n <= z->par ? 3 : p->n <= z->par + 2 ? 2 : 1;
}

const FPuzzle flyby_puzzles[FLYBY_PUZZLES] = {
    { { { F_PLUTO, 2, 3 }, { F_CHARON, 4, 5 } }, 2,
      "TURN FIRST. SNAP WHEN THE BAR IS LIT." },
    { { { F_CHARON, 1, 1 }, { F_PLUTO, 3, 4 } }, 2,
      "CHARON COMES FIRST THIS TIME." },
    { { { F_PLUTO, 1, 2 }, { F_CHARON, 3, 3 }, { F_PLUTO, 5, 5 } }, 3,
      "THREE PHOTOS. NO TIME TO WAIT!" },
};

int flyby_facing(const unsigned char *prog, int n, int t)
{
    int f = -1;
    for (int i = 0; i < n && i <= t; i++)
        if (prog[i] == F_PLUTO || prog[i] == F_CHARON)
            f = prog[i];
    return f;
}

int flyby_run(const FPuzzle *z, const unsigned char *prog, int n,
              int got[F_MAXWIN])
{
    int count = 0;
    for (int i = 0; i < F_MAXWIN; i++)
        got[i] = 0;
    for (int t = 0; t < n && t < F_TICKS; t++) {
        int f;
        if (prog[t] != F_SNAP)
            continue;
        f = flyby_facing(prog, n, t);
        for (int i = 0; i < z->nw; i++)
            if (!got[i] && z->w[i].target == f && t >= z->w[i].lo &&
                t <= z->w[i].hi) {
                got[i] = 1;
                count++;
                break;
            }
    }
    return count;
}
