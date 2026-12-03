/* The rules of the two coding games, with no drawing in them, so the tests
 * can run them. */
#ifndef SIM_H
#define SIM_H

/* ---- Mars: program the rover ---- */
enum { R_FWD, R_LEFT, R_RIGHT, R_GRAB, R_REPEAT };

#define R_MAXLINES 14
#define R_COLS 7
#define R_ROWS 5

typedef struct {
    unsigned char op;
    unsigned char n;  /* REPEAT: how many times */
    unsigned char in; /* this line sits inside the REPEAT above it */
} RLine;

typedef struct {
    RLine line[R_MAXLINES];
    int n;
    int open; /* lines being added go inside the last REPEAT */
} RProg;

/* map: '.' ground, '#' rock, 'S' the sample, and the rover's start as
 * '>' 'v' '<' '^' showing which way it faces. */
typedef struct {
    const char *map[R_ROWS];
    int par;         /* lines for three stars */
    int max;         /* most lines allowed */
    const char *tip; /* shown under the map */
} RPuzzle;

#define ROVER_PUZZLES 6
extern const RPuzzle rover_puzzles[ROVER_PUZZLES];

enum { RS_RUN, RS_WIN, RS_BUMP, RS_END };

typedef struct {
    int x, y, d;     /* d: 0 east, 1 south, 2 west, 3 north */
    int state;
    int cur;         /* the line that just ran */
    int pc, in_loop, loop_start, loop_left;
    int missed_grab; /* GRAB was used on an empty square */
} RRun;

void rprog_clear(RProg *p);
int rprog_add(RProg *p, int op, int max); /* 0 if there is no room */
void rprog_del(RProg *p);
void rprog_count(RProg *p, int n);        /* set the last REPEAT's count */
void rprog_close(RProg *p);

void rover_reset(RRun *r, const RPuzzle *z);
int rover_step(RRun *r, const RPuzzle *z, const RProg *p); /* new state */
int rover_stars(const RPuzzle *z, const RProg *p);

/* ---- Pluto: program the flyby ---- */
enum { F_WAIT, F_PLUTO, F_CHARON, F_SNAP };

#define F_TICKS 6
#define F_MAXWIN 3

typedef struct {
    int target;  /* F_PLUTO or F_CHARON */
    int lo, hi;  /* in view from tick lo to tick hi */
} FWin;

typedef struct {
    FWin w[F_MAXWIN];
    int nw;
    const char *tip;
} FPuzzle;

#define FLYBY_PUZZLES 3
extern const FPuzzle flyby_puzzles[FLYBY_PUZZLES];

/* What the camera faces after tick t (-1: nothing yet). */
int flyby_facing(const unsigned char *prog, int n, int t);
/* Runs the plan (one command per tick). got[i] is set for every window
 * that was photographed; returns how many. */
int flyby_run(const FPuzzle *z, const unsigned char *prog, int n,
              int got[F_MAXWIN]);

#endif
