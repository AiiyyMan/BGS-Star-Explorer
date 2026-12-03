/* The stops on the route, and how each one looks on the star map. */
#include "cs.h"

const Stop g_stops[S_COUNT] = {
    { "THE SUN", "OUR STAR", "SHIELD UP",
      "PARKER SOLAR PROBE FLIES THROUGH THE SUN'S OUTER AIR. ITS HEAT SHIELD "
      "MUST ALWAYS FACE THE SUN, OR THE PROBE WOULD BURN UP IN SECONDS.",
      "TURN THE PROBE WITH LEFT AND RIGHT. KEEP THE WHITE SHIELD BETWEEN YOU "
      "AND THE SUN. THE SOLAR WIND KEEPS PUSHING IT AWAY!",
      &game_sun },
    { "MERCURY", "SMALLEST PLANET", "STAY IN THE TWILIGHT",
      "MERCURY IS BURNING HOT BY DAY AND FREEZING AT NIGHT. THE MESSENGER "
      "PROBE FOUND ICE IN CRATERS THAT NEVER SEE THE SUN.",
      "HOLD RIGHT TO DRIVE. STAY ON THE GREY STRIP BETWEEN DAY AND NIGHT. "
      "STOP ON A DARK CRATER AND PRESS DOWN TO SCOOP ICE. COLLECT 5.",
      &game_mercury },
    { "VENUS", "HOTTEST PLANET", "CLOUD BALLOON",
      "LANDERS ON VENUS ARE CRUSHED AND COOKED. IN 1985 TWO BALLOONS FLOATED "
      "HIGH IN ITS CLOUDS FOR TWO DAYS, WHERE IT IS AS WARM AS EARTH.",
      "HOLD UP TO RISE, DOWN TO SINK. STAY BETWEEN THE WHITE LINES AND "
      "CATCH THE AIR SAMPLES. THE WIND WILL THROW YOU ABOUT.",
      &game_venus },
    { "EARTH", "HOME", "LIFT-OFF",
      "EVERY TRIP STARTS HERE. BIG ROCKETS DROP THEIR EMPTY BOOSTERS ON THE "
      "WAY UP, SO THE REST CAN GO FASTER.",
      "FIRST FINISH THE COUNTDOWN: PICK THE NUMBER THAT COMES NEXT. THEN "
      "PRESS SPACE WHEN THE MARKER IS ON THE GREEN TO DROP EACH STAGE.",
      &game_earth },
    { "THE MOON", "EARTH'S MOON", "TOUCHDOWN",
      "ON APOLLO 11, NEIL ARMSTRONG STEERED THE LANDER BY HAND PAST A FIELD "
      "OF BOULDERS. HE LANDED WITH ONLY SECONDS OF FUEL LEFT.",
      "HOLD SPACE TO FIRE THE ENGINE AND SLOW YOUR FALL. LEFT AND RIGHT "
      "STEER. LAND SLOWLY ON THE YELLOW PAD BEFORE THE FUEL RUNS OUT.",
      &game_moon },
    { "MARS", "THE RED PLANET", "ROVER CODE",
      "A RADIO MESSAGE CAN TAKE 20 MINUTES TO REACH MARS, SO NOBODY STEERS "
      "A ROVER LIVE. DRIVERS SEND A LIST OF COMMANDS AND THE ROVER FOLLOWS "
      "IT ALONE.",
      "WRITE A PROGRAM: F FORWARD, L LEFT, R RIGHT, G GRAB. PRESS ENTER "
      "AND WATCH THE ROVER FETCH THE BLUE ROCK. DEL RUBS OUT A LINE.",
      &game_mars },
    { "ASTEROID BELT", "A MILLION ROCKS", "ANSWER BLASTER",
      "THE DAWN SPACECRAFT FLEW THROUGH THE BELT TO VISIT VESTA AND THE "
      "DWARF PLANET CERES. THE REAL BELT IS MOSTLY EMPTY SPACE: WE SQUEEZED "
      "IT UP FOR THE GAME.",
      "A SUM APPEARS. EVERY ROCK CARRIES A NUMBER. MOVE UP AND DOWN, THEN "
      "PRESS SPACE TO ZAP THE ROCK WITH THE RIGHT ANSWER.",
      &game_belt },
    { "JUPITER", "KING OF THE PLANETS", "MOON HOP",
      "JUPITER HAS NO GROUND TO LAND ON. THE GALILEO AND JUNO PROBES CIRCLED "
      "IT INSTEAD, AND FLEW PAST ITS FOUR BIG MOONS.",
      "EACH MOON CIRCLES JUPITER. PRESS SPACE TO JUMP WHEN THE NEXT MOON IS "
      "INSIDE THE GREEN BOX. MISS, AND IT COMES ROUND AGAIN.",
      &game_jupiter },
    { "SATURN", "THE RINGED PLANET", "RING DIVE",
      "THE CASSINI PROBE ENDED ITS MISSION WITH 22 DIVES THROUGH THE GAP "
      "BETWEEN SATURN AND ITS RINGS.",
      "FLY THE GAP. RINGS ABOVE, CLOUDS BELOW, CHUNKS OF ICE AHEAD. HOLD UP "
      "AND DOWN TO DODGE. YOU HAVE THREE SHIELDS.",
      &game_saturn },
    { "URANUS", "THE SIDEWAYS PLANET", "ONE-PASS CAMERA",
      "ONLY VOYAGER 2 HAS EVER BEEN TO URANUS, FOR A FEW HOURS IN 1986. THE "
      "PLANET LIES ON ITS SIDE WITH ITS MOONS CIRCLING ROUND IT.",
      "YOU GET ONE PASS AND FIVE PHOTOS. MOVE THE CAMERA WITH THE ARROWS. "
      "PRESS SPACE WHEN A MOON IS INSIDE THE FRAME. SNAP A NEW MOON EACH "
      "TIME.",
      &game_uranus },
    { "NEPTUNE", "THE WINDY PLANET", "WIND RIDER",
      "VOYAGER 2 MEASURED THE FASTEST WINDS IN THE SOLAR SYSTEM HERE, AND "
      "SAW A STORM CALLED THE GREAT DARK SPOT.",
      "BANDS OF WIND BLOW LEFT OR RIGHT. PRESS UP AND DOWN TO HOP INTO THE "
      "GREEN ONES AND REACH THE DARK SPOT BEFORE TIME RUNS OUT. WATCH: THE "
      "WINDS CHANGE!",
      &game_neptune },
    { "PLUTO", "DWARF PLANET", "PROGRAM THE FLYBY",
      "NEW HORIZONS SHOT PAST PLUTO IN 2015. A MESSAGE TOOK OVER 4 HOURS TO "
      "GET THERE, SO THE WHOLE FLYBY RAN FROM A PROGRAM LOADED BEFOREHAND.",
      "ONE COMMAND PER TICK OF THE CLOCK: W WAIT, P TURN TO PLUTO, C TURN "
      "TO CHARON, S SNAP. SNAP EACH WORLD WHILE ITS BAR IS LIT. ENTER RUNS "
      "THE PLAN.",
      &game_pluto },
    { "VOYAGER", "LEAVING THE SUN'S BUBBLE", "THE GOLDEN RECORD",
      "VOYAGER 1 IS NOW ONE LIGHT-DAY FROM EARTH. IT CARRIES A GOLDEN RECORD "
      "OF SOUNDS AND PICTURES FOR ANYONE WHO FINDS IT.",
      "CHOOSE FIVE THINGS TO PUT ON YOUR OWN RECORD. THERE ARE NO WRONG "
      "ANSWERS. YOUR RECORD IS KEPT IN THE LOGBOOK.",
      &game_voyager },
    { "TRAPPIST-1", "ANOTHER SOLAR SYSTEM", "JUST RIGHT",
      "A SMALL RED STAR 40 LIGHT-YEARS AWAY HAS SEVEN ROCKY PLANETS. A FEW "
      "SIT WHERE IT IS NOT TOO HOT AND NOT TOO COLD FOR WATER.",
      "FIND THE THREE PLANETS WHERE WATER COULD BE LIQUID. CLOSE TO THE "
      "STAR IS TOO HOT. FAR AWAY IS TOO COLD.",
      &game_trappist },
};

static void two_sided(int cx, int cy, float rx, float ry, float tilt, float a,
                      int r, uint16_t col, int front)
{
    orbiter(cx, cy, rx, ry, tilt, a, r, col, front);
}

void body_draw(int stop, int cx, int cy, float t)
{
    switch (stop) {
    case S_SUN:
        gfx_circ(cx, cy, 58, RGB(42, 18, 4));
        gfx_circ(cx, cy, 55, RGB(122, 58, 8));
        sphere(cx, cy, 52, T_SUN, t * .15f, 0, 1);
        for (int i = 0; i < 5; i++) { /* flares looping off the edge */
            float a = (float)i * 1.3f + .4f;
            float p = fmodf(t * .35f + (float)i * .37f, 1);
            float r = 52 + sinf(p * PI) * 9;
            for (int j = 0; j < 10; j++) {
                float aa = a + (float)(j - 5) * .02f;
                float rr = r - fabsf((float)(j - 5)) * 1.6f;
                gfx_rect(cx + (int)(cosf(aa) * rr), cy + (int)(sinf(aa) * rr),
                         2, 2, C_ORANGE);
            }
        }
        break;
    case S_MERCURY:
        gfx_circ(cx - 196, cy + 4, 62, RGB(58, 28, 4));
        gfx_circ(cx - 196, cy + 4, 56, C_ORANGE);
        gfx_circ(cx - 196, cy + 4, 50, RGB(255, 230, 128));
        sphere(cx, cy, 30, T_MERCURY, t * .25f, .03f, 0);
        break;
    case S_VENUS:
        gfx_circ(cx, cy, 45, RGB(58, 44, 20));
        sphere(cx, cy, 42, T_VENUS, -t * .35f, 3.0f, 0);
        break;
    case S_EARTH:
        two_sided(cx, cy, 82, 16, -.15f, t * .7f, 5, RGB(196, 196, 200), 0);
        sphere(cx, cy, 44, T_EARTH, t * .5f, .41f, 0);
        two_sided(cx, cy, 82, 16, -.15f, t * .7f, 5, RGB(196, 196, 200), 1);
        break;
    case S_MOON:
        sphere(cx + 96, cy - 36, 12, T_EARTH, t * .6f, .4f, 0);
        sphere(cx, cy, 34, T_MOON, t * .2f, .1f, 0);
        break;
    case S_MARS:
        for (int f = 0; f < 2; f++) {
            if (f)
                sphere(cx, cy, 38, T_MARS, t * .5f, .44f, 0);
            two_sided(cx, cy, 60, 10, .1f, t * 1.6f, 2, RGB(154, 140, 124), f);
            two_sided(cx, cy, 92, 15, .1f, t * .6f + 2, 1, RGB(154, 140, 124),
                      f);
        }
        break;
    case S_BELT:
        for (int f = 0; f < 2; f++) {
            if (f)
                sphere(cx, cy, 18, T_CERES, t * .6f, .1f, 0);
            for (int i = 0; i < 26; i++) {
                float a = t * (.08f + hashf(i) * .1f) + (float)i * 1.7f;
                float rx = 70 + hashf(i + 50) * 70;
                int x = cx + (int)(cosf(a) * rx);
                int y = cy + (int)(sinf(a) * rx * .3f +
                                   (hashf(i + 9) - .5f) * 20);
                if ((sinf(a) >= 0) != f)
                    continue;
                draw_rock(x, y, (f ? 2 : 1) + (int)(hashf(i + 3) * (f ? 5 : 3)),
                          f ? RGB(140, 132, 120) : RGB(92, 86, 78), i);
            }
        }
        break;
    case S_JUPITER: {
        static const struct { float r, sp; int sz; uint16_t c; } m[4] = {
            { 72, 2.2f, 2, RGB(232, 208, 96) },
            { 88, 1.5f, 2, RGB(230, 230, 238) },
            { 108, 1.0f, 3, RGB(168, 152, 128) },
            { 130, .6f, 3, RGB(110, 102, 92) } };
        for (int f = 0; f < 2; f++) {
            if (f)
                sphere(cx, cy, 54, T_JUPITER, t * .8f, .05f, 0);
            for (int i = 0; i < 4; i++)
                two_sided(cx, cy, m[i].r, m[i].r * .12f, -.05f,
                          t * m[i].sp + (float)i * 1.7f, m[i].sz, m[i].c, f);
        }
        break;
    }
    case S_SATURN:
        rings(cx, cy, 36, .3f, -.38f, RING_SATURN, 0);
        two_sided(cx, cy, 118, 34, -.38f, t * .4f, 3, RGB(216, 168, 96), 0);
        sphere(cx, cy, 36, T_SATURN, t * .8f, -.38f, 0);
        rings(cx, cy, 36, .3f, -.38f, RING_SATURN, 1);
        two_sided(cx, cy, 118, 34, -.38f, t * .4f, 3, RGB(216, 168, 96), 1);
        break;
    case S_URANUS:
        for (int f = 0; f < 2; f++) {
            if (f)
                sphere(cx, cy, 30, T_URANUS, t * .5f, 1.42f, 0);
            rings(cx, cy, 30, .3f, 1.42f, RING_URANUS, f);
            for (int i = 0; i < 4; i++) {
                float r = 60 + (float)i * 8;
                two_sided(cx, cy, r, r * .3f, 1.42f,
                          t * (1 - .2f * (float)i) + (float)i, 2,
                          RGB(184, 196, 208), f);
            }
        }
        break;
    case S_NEPTUNE:
        two_sided(cx, cy, 84, 30, .5f, -t * .6f, 3, RGB(216, 200, 200), 0);
        sphere(cx, cy, 42, T_NEPTUNE, t * .9f, .49f, 0);
        two_sided(cx, cy, 84, 30, .5f, -t * .6f, 3, RGB(216, 200, 200), 1);
        break;
    case S_PLUTO:
        two_sided(cx, cy, 62, 14, -.3f, t * .5f, 13, RGB(140, 134, 132), 0);
        sphere(cx, cy, 28, T_PLUTO, t * .3f, -.3f, 0);
        two_sided(cx, cy, 62, 14, -.3f, t * .5f, 13, RGB(140, 134, 132), 1);
        break;
    case S_VOYAGER: {
        int y = cy + (int)(sinf(t) * 3);
        gfx_circ(cx - 110, cy + 30, 3, RGB(255, 230, 128)); /* the far Sun */
        gfx_line(cx - 6, y + 4, cx - 52, y + 22, C_DIM);    /* booms */
        gfx_line(cx + 6, y + 4, cx + 46, y + 30, C_DIM);
        gfx_rect(cx - 56, y + 20, 6, 6, RGB(170, 180, 200));
        gfx_circ(cx, y - 8, 26, RGB(232, 238, 245));        /* the dish */
        gfx_circ(cx, y - 8, 22, RGB(200, 208, 222));
        gfx_circ(cx, y - 8, 4, RGB(120, 130, 150));
        gfx_rect(cx - 12, y + 14, 24, 14, RGB(120, 130, 150));
        gfx_circ(cx, y + 21, 6, RGB(232, 184, 48));         /* the record */
        gfx_circ(cx, y + 21, 1, C_SPACE);
        break;
    }
    default: { /* TRAPPIST-1 and its seven planets */
        static const uint16_t pc[7] = {
            RGB(216, 100, 44), RGB(224, 138, 60), RGB(184, 160, 112),
            RGB(58, 138, 208), RGB(74, 168, 160), RGB(138, 176, 200),
            RGB(220, 232, 244) };
        for (int f = 0; f < 2; f++) {
            if (f) {
                gfx_circ(cx, cy, 24, RGB(90, 20, 8));
                gfx_circ(cx, cy, 20, RGB(216, 58, 28));
                gfx_circ(cx, cy, 14, RGB(255, 122, 74));
            }
            for (int i = 0; i < 7; i++) {
                float r = 38 + (float)i * 15;
                two_sided(cx, cy, r, r * .22f, -.1f,
                          t * (1.8f - (float)i * .2f) + (float)i * 2.1f,
                          i == 2 || i == 6 ? 2 : 3, pc[i], f);
            }
        }
        break;
    }
    }
}
