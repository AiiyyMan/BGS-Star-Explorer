/* The fact bank. Each fact is a card to read and a question about it, so
 * nothing is asked that the game has not shown first. */
#ifndef TRIVIA_H
#define TRIVIA_H

#define FACTS_PER_STOP 8

typedef struct {
    const char *card;
    const char *q;
    const char *a[4]; /* a[0] is the right answer */
} Fact;

extern const Fact g_facts[][FACTS_PER_STOP]; /* indexed by stop */

#endif
