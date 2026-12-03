/* Shared by every screen: colours, drawing helpers, the game interface. */
#ifndef CS_H
#define CS_H

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "plat.h"

#define PI 3.14159265f
#define TAU 6.2831853f

#define C_SPACE RGB(4, 6, 15)
#define C_NAVY RGB(11, 16, 38)
#define C_PANEL RGB(17, 22, 46)
#define C_LINE RGB(40, 48, 88)
#define C_DIM RGB(152, 161, 198)
#define C_WHITE RGB(255, 255, 255)
#define C_YEL RGB(255, 210, 63)
#define C_CYAN RGB(98, 211, 228)
#define C_GREEN RGB(123, 224, 138)
#define C_RED RGB(226, 72, 61)
#define C_ORANGE RGB(255, 176, 48)
#define C_HOT RGB(255, 122, 90)

extern int g_frame;                 /* frames since the program started */
#define NOW ((float)g_frame / 30.0f) /* the same, in seconds */

void rnd_seed(unsigned s);
unsigned rnd(void);
int rnd_n(int n);    /* 0 .. n-1 */
float rnd_f(void);   /* 0 .. 1 */
float hashf(int n);  /* the same 0 .. 1 for the same n, every time */

/* Planet surfaces. */
enum {
    T_SUN, T_MERCURY, T_VENUS, T_EARTH, T_MOON, T_MARS, T_CERES, T_JUPITER,
    T_SATURN, T_URANUS, T_NEPTUNE, T_PLUTO, T_COUNT
};
void sphere(int cx, int cy, int r, int tex, float rot, float tilt, int unlit);
enum { RING_SATURN, RING_URANUS };
void rings(int cx, int cy, int r, float squash, float tilt, int kind,
           int front);
/* A moon on a tilted orbit; drawn only on its front or back half. */
void orbiter(int cx, int cy, float rx, float ry, float tilt, float a, int r,
             uint16_t col, int front);

void draw_stars(int seed, float drift);
void draw_ship(int x, int y);
void draw_rock(int x, int y, int r, uint16_t col, int seed);
void draw_nova(int x, int y, int scale);
void draw_hud(const char *title, const char *right, const char *hint);
void draw_bar(int x, int y, int w, int h, float frac, uint16_t col);
const char *hearts(int n); /* "^^^" */

/* Arrow keys, or the letter keys that carry the arrows on the CardputerZero
 * (so nobody has to hold Fn while flying). */
int key_nav(int k);
int held_up(void);
int held_down(void);
int held_left(void);
int held_right(void);
int held_fire(void); /* Space */

/* One stop's game. result() is 0 while playing, then 1 to 3 stars. */
typedef struct {
    void (*start)(int level); /* 0 cadet, 1 pilot, 2 commander */
    void (*key)(int k);
    void (*update)(void);
    void (*render)(void);
    int (*result)(void);
} Game;

extern const Game game_sun, game_mercury, game_venus, game_earth, game_moon,
    game_mars, game_belt, game_jupiter, game_saturn, game_uranus,
    game_neptune, game_pluto, game_voyager, game_trappist;

enum {
    S_SUN, S_MERCURY, S_VENUS, S_EARTH, S_MOON, S_MARS, S_BELT, S_JUPITER,
    S_SATURN, S_URANUS, S_NEPTUNE, S_PLUTO, S_VOYAGER, S_TRAPPIST, S_COUNT
};

typedef struct {
    const char *name, *tag, *game;
    const char *based; /* the real mission, one or two sentences */
    const char *how;   /* how to play */
    const Game *g;
} Stop;
extern const Stop g_stops[S_COUNT];

/* The stop as it looks on the star map, centred on cx, cy. */
void body_draw(int stop, int cx, int cy, float t);

#endif
