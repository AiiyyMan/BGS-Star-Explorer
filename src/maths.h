/* Maths questions, made fresh each time. */
#ifndef MATHS_H
#define MATHS_H

typedef struct {
    char text[32]; /* "7 X 6", "56 ~ 7" ('~' draws as a divide sign) */
    int opt[4];    /* four different answers */
    int right;     /* which of them is correct */
} Sum;

/* level: 0 cadet (about 7), 1 pilot (8 to 9), 2 commander (10) */
void maths_sum(Sum *s, int level);

/* A countdown with the last number missing: seq[0..3], then pick from
 * opt[0..2]. */
typedef struct {
    int seq[4];
    int opt[3];
    int right;
} Countdown;
void maths_countdown(Countdown *c, int level);

#endif
