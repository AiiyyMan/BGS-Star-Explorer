# Star Explorer
#   make          build for the CardputerZero / Raspberry Pi (framebuffer)
#   make sdl      build the desktop preview (needs SDL2)
#   sudo make install   add the game to the CardputerZero launcher's app list
#   sudo make uninstall remove it again
#   make test     run the rule and question-bank tests
#   make headless build the scripted screenshot driver
#   make deb      build the app store package (build/starexplorer_VERSION_arm64.deb)

CC      ?= cc
CFLAGS  ?= -O2
CFLAGS  += -std=c11 -Wall -Wextra
CORE    := src/sim.c src/maths.c src/trivia.c
GAME    := src/main.c src/app.c src/map.c src/common.c src/gfx.c \
           src/sphere.c src/games_a.c src/games_b.c src/games_c.c \
           src/code.c $(CORE)
HEADERS := $(wildcard src/*.h)

all: starexplorer

starexplorer: $(GAME) src/plat_fb.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(GAME) src/plat_fb.c -lm

sdl: starexplorer-sdl
starexplorer-sdl: $(GAME) src/plat_sdl.c $(HEADERS)
	$(CC) $(CFLAGS) $$(sdl2-config --cflags) -o $@ $(GAME) src/plat_sdl.c \
		$$(sdl2-config --libs) -lm

headless: starexplorer-headless
starexplorer-headless: $(GAME) src/plat_headless.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(GAME) src/plat_headless.c -lm

test: test_core
	./test_core
test_core: tests/test_core.c $(CORE) src/gfx.c src/common.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_core.c $(CORE) src/gfx.c src/common.c -lm

# The stock launcher lists every .desktop file in its applications folder and
# gives an app started from there the whole screen.
APPLAUNCH ?= /usr/share/APPLaunch

install: starexplorer
	install -d $(APPLAUNCH)/bin $(APPLAUNCH)/applications $(APPLAUNCH)/share/images
	install -m 644 assets/starexplorer_100.png $(APPLAUNCH)/share/images/starexplorer_100.png
	install -m 755 starexplorer $(APPLAUNCH)/bin/starexplorer
	install -m 644 starexplorer.desktop $(APPLAUNCH)/applications/starexplorer.desktop

uninstall:
	$(RM) $(APPLAUNCH)/bin/starexplorer $(APPLAUNCH)/applications/starexplorer.desktop \
		$(APPLAUNCH)/share/images/starexplorer_100.png

# The app store installs this package. GitHub Actions builds it for the
# device (make deb CC=aarch64-linux-gnu-gcc ARCH=arm64); built on the
# CardputerZero itself, plain "make deb" works too. VERSION must match
# app-builder.json.
VERSION ?= 0.1.0
ARCH    ?= $(shell dpkg --print-architecture)
PKG     := build/pkg

deb: starexplorer
	$(RM) -r $(PKG)
	install -D -m 755 starexplorer $(PKG)/usr/share/APPLaunch/bin/starexplorer
	install -D -m 644 assets/starexplorer_100.png \
		$(PKG)/usr/share/APPLaunch/share/images/starexplorer_100.png
	install -D -m 644 starexplorer.desktop \
		$(PKG)/usr/share/APPLaunch/applications/starexplorer.desktop
	mkdir -p $(PKG)/DEBIAN
	printf '%s\n' \
		'Package: starexplorer' \
		'Version: $(VERSION)' \
		'Architecture: $(ARCH)' \
		'Maintainer: AiiyyMan <aiiyyman@users.noreply.github.com>' \
		'Section: APPLaunch' \
		'Priority: optional' \
		'Homepage: https://github.com/AiiyyMan/BGS-Star-Explorer' \
		'Description: Star Explorer, a space game for the CardputerZero' \
		' Fly through the solar system: a small game and a quiz at every stop.' \
		> $(PKG)/DEBIAN/control
	dpkg-deb --root-owner-group -b $(PKG) build/starexplorer_$(VERSION)_$(ARCH).deb
	$(RM) -r $(PKG)

clean:
	$(RM) starexplorer starexplorer-sdl starexplorer-headless test_core
	$(RM) -r build

.PHONY: all sdl headless test clean install uninstall deb
