#include "maths.h"

#include <stdio.h>

#include "cs.h"

static int between(int lo, int hi) { return lo + rnd_n(hi - lo + 1); }

/* Fill opt[] with the answer and three near misses, shuffled. */
static void options(Sum *s, int answer, int step)
{
    static const int tries[] = { 1, -1, 2, -2, 10, -10, 3, -3, 5, 11, 4, 20 };
    int n = 1, start = rnd_n(4);
    s->opt[0] = answer;
    if (step > 1 && rnd_n(2)) { /* one table above or below */
        s->opt[n++] = answer + step;
        if (answer - step > 0)
            s->opt[n++] = answer - step;
    }
    for (int i = 0; n < 4; i++) {
        int v = answer + tries[(start + i) % 12], dup = v < 0;
        for (int k = 0; k < n; k++)
            if (s->opt[k] == v)
                dup = 1;
        if (!dup)
            s->opt[n++] = v;
    }
    s->right = rnd_n(4);
    s->opt[0] = s->opt[s->right];
    s->opt[s->right] = answer;
}

void maths_sum(Sum *s, int level)
{
    int a, b, kind = rnd_n(level == 0 ? 2 : level == 1 ? 3 : 4);

    switch (kind) {
    case 0: /* add */
        if (level == 0) { a = between(2, 12); b = between(1, 20 - a); }
        else if (level == 1) { a = between(11, 60); b = between(5, 39); }
        else { a = between(25, 120); b = between(15, 80); }
        snprintf(s->text, sizeof s->text, "%d + %d", a, b);
        options(s, a + b, 0);
        break;
    case 1: /* take away */
        if (level == 0) { a = between(5, 20); b = between(1, a - 1); }
        else if (level == 1) { a = between(20, 99); b = between(5, a - 3); }
        else { a = between(60, 200); b = between(15, a - 10); }
        snprintf(s->text, sizeof s->text, "%d - %d", a, b);
        options(s, a - b, 0);
        break;
    case 2: /* times */
        if (level == 1) {
            static const int t[] = { 2, 3, 4, 5, 10 };
            a = t[rnd_n(5)];
            b = between(2, 10);
        } else {
            a = between(3, 9);
            b = between(3, 12);
        }
        snprintf(s->text, sizeof s->text, "%d X %d", b, a);
        options(s, a * b, a);
        break;
    default: /* share */
        a = between(2, 9);
        b = between(2, 10);
        snprintf(s->text, sizeof s->text, "%d ~ %d", a * b, a);
        options(s, b, 0);
        break;
    }
}

void maths_countdown(Countdown *c, int level)
{
    static const int steps[3][4] = { { 1, 2, 2, 5 }, { 2, 3, 5, 10 },
                                     { 3, 4, 6, 7 } };
    int step = steps[level < 0 ? 0 : level > 2 ? 2 : level][rnd_n(4)];
    int answer = step * between(1, 4), wrong1, wrong2;

    for (int i = 0; i < 4; i++)
        c->seq[i] = answer + step * (4 - i);
    wrong1 = answer + 1;
    wrong2 = answer > step ? answer - step : answer + step + 2;
    if (step == 1)
        wrong1 = answer + 2;
    c->right = rnd_n(3);
    c->opt[c->right] = answer;
    c->opt[(c->right + 1) % 3] = wrong1;
    c->opt[(c->right + 2) % 3] = wrong2;
}
