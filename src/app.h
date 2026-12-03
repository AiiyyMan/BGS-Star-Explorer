#ifndef APP_H
#define APP_H

void app_init(int test_screen); /* 1 = show the colour test */
void app_key(int key);
void app_update(void);
void app_render(void);
int app_running(void);

/* Kept in the save file for the games that need them. */
extern int g_mars_next; /* next rover puzzle to play */
extern int g_record;    /* what went on the golden record, one bit each */

#endif
