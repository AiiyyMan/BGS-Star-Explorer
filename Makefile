# Star Explorer
#   make          build for the CardputerZero / Raspberry Pi (framebuffer)
#   make sdl      build the desktop preview (needs SDL2)
#   sudo make install   add the game to the CardputerZero launcher's app list
#   sudo make uninstall remove it again
#   make test     run the rule and question-bank tests
#   make headless build the scripted screenshot driver

CC      ?= cc
CFLAGS  ?= -O2
CFLAGS  += -std=c11 -Wall -Wextra
CORE    := src/sim.c src/maths.c src/trivia.c
GAME    := src/main.c src/app.c src/map.c src/common.c src/gfx.c \
           src/sphere.c src/games_a.c src/games_b.c src/games_c.c \
           src/code.c $(CORE)
HEADERS := $(wildcard src/*.h)

all: cardstars

cardstars: $(GAME) src/plat_fb.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(GAME) src/plat_fb.c -lm

sdl: cardstars-sdl
cardstars-sdl: $(GAME) src/plat_sdl.c $(HEADERS)
	$(CC) $(CFLAGS) $$(sdl2-config --cflags) -o $@ $(GAME) src/plat_sdl.c \
		$$(sdl2-config --libs) -lm

headless: cardstars-headless
cardstars-headless: $(GAME) src/plat_headless.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(GAME) src/plat_headless.c -lm

test: test_core
	./test_core
test_core: tests/test_core.c $(CORE) src/gfx.c src/common.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_core.c $(CORE) src/gfx.c src/common.c -lm

# The stock launcher lists every .desktop file in its applications folder and
# gives an app started from there the whole screen.
APPLAUNCH ?= /usr/share/APPLaunch

install: cardstars
	install -d $(APPLAUNCH)/bin $(APPLAUNCH)/applications $(APPLAUNCH)/share/images
	install -m 644 assets/cardstars_100.png $(APPLAUNCH)/share/images/cardstars_100.png
	install -m 755 cardstars $(APPLAUNCH)/bin/cardstars
	install -m 644 cardstars.desktop $(APPLAUNCH)/applications/cardstars.desktop

uninstall:
	$(RM) $(APPLAUNCH)/bin/cardstars $(APPLAUNCH)/applications/cardstars.desktop \
		$(APPLAUNCH)/share/images/cardstars_100.png

clean:
	$(RM) cardstars cardstars-sdl cardstars-headless test_core

.PHONY: all sdl headless test clean install uninstall
