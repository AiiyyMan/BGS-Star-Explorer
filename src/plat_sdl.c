/* Desktop preview backend (SDL2), for trying the game on a PC or Mac.
 *   STAREXPLORER_SCALE  window zoom (default 3) */
#include <SDL.h>
#include <stdlib.h>

#include "gfx.h"
#include "plat.h"

static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static Uint32 next_frame;

int plat_init(void)
{
    const char *e = getenv("STAREXPLORER_SCALE");
    int scale = e ? atoi(e) : 3;

    if (scale < 1)
        scale = 1;
    if (SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return -1;
    }
    win = SDL_CreateWindow("Star Explorer", SDL_WINDOWPOS_CENTERED,
                           SDL_WINDOWPOS_CENTERED, SW * scale, SH * scale, 0);
    ren = win ? SDL_CreateRenderer(win, -1, 0) : NULL;
    tex = ren ? SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565,
                                  SDL_TEXTUREACCESS_STREAMING, SW, SH)
              : NULL;
    if (!tex) {
        SDL_Log("SDL setup: %s", SDL_GetError());
        return -1;
    }
    next_frame = SDL_GetTicks();
    return 0;
}

void plat_shutdown(void)
{
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
}

void plat_present(const uint16_t *fb)
{
    SDL_UpdateTexture(tex, NULL, fb, SW * (int)sizeof(uint16_t));
    SDL_RenderClear(ren);
    SDL_RenderCopy(ren, tex, NULL, NULL);
    SDL_RenderPresent(ren);
}

static unsigned char held[512];

static int map_key(SDL_Keycode k)
{
    switch (k) {
    case SDLK_RETURN: case SDLK_KP_ENTER: return K_ENTER;
    case SDLK_BACKSPACE: case SDLK_DELETE: return K_BACK;
    case SDLK_ESCAPE: case SDLK_BACKQUOTE: return K_ESC;
    case SDLK_UP: return K_UP;
    case SDLK_DOWN: return K_DOWN;
    case SDLK_LEFT: return K_LEFT;
    case SDLK_RIGHT: return K_RIGHT;
    default:
        if (k >= 'a' && k <= 'z')
            return k - 'a' + 'A';
        if ((k >= '0' && k <= '9') || k == ';' || k == '.' || k == ',' ||
            k == '/' || k == ' ')
            return k;
        return 0;
    }
}

int plat_poll(void)
{
    SDL_Event ev;

    while (SDL_PollEvent(&ev)) {
        int k;
        if (ev.type == SDL_QUIT)
            return K_QUIT;
        if (ev.type != SDL_KEYDOWN && ev.type != SDL_KEYUP)
            continue;
        k = map_key(ev.key.keysym.sym);
        if (!k)
            continue;
        held[k] = ev.type == SDL_KEYDOWN;
        if (ev.type == SDL_KEYDOWN)
            return k;
    }
    return 0;
}

int plat_held(int key) { return key > 0 && key < 512 && held[key]; }

void plat_wait_frame(void)
{
    Uint32 now = SDL_GetTicks();

    next_frame += 33;
    if (now < next_frame)
        SDL_Delay(next_frame - now);
    else
        next_frame = now;
}

const char *plat_info(void) { return "SDL2 WINDOW, RGB565"; }
