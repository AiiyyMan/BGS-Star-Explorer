# Card Stars

A space exploring game for the M5Stack **CardputerZero**, for kids aged 7 to 10.
Fly from stop to stop through our solar system, then keep going past the edge
of it. Every stop has its own small game, based on what a real spacecraft did
there, and a short quiz about the place.

**Status: first playable version.** All twelve solar system stops and two
stops beyond (Voyager and TRAPPIST-1) can be played, with fact cards, quiz,
logbook and saving. It has been run here only through the scripted screenshot
driver, not yet on a real CardputerZero. See "Not built yet" for what is
missing. `docs/screens.html` has the mock-ups the build followed.

## Build and run

On the CardputerZero (or any Raspberry Pi OS machine):

```sh
sudo apt install build-essential git
git clone https://github.com/AiiyyMan/card-stars.git
cd card-stars
make
sudo make install     # adds Card Stars to the CardputerZero launcher
```

Or run it straight from a terminal on the device: `sudo ./cardstars`.
`./cardstars --test` shows a colour test screen (red, green, blue bars) to
check the display.

On a PC: `make sdl && ./cardstars-sdl` (needs SDL2). Tests: `make test`.

Settings, as environment variables:

| Variable               | What it does                                         |
|------------------------|------------------------------------------------------|
| `CARDSTARS_UNLOCK_ALL=1` | Opens every stop, for testing                      |
| `CARDSTARS_SAVE`       | Save file path (default `~/.cardstars_save`)         |
| `CARDSTARS_FB`         | Framebuffer device, if the LCD is not found          |
| `CARDSTARS_KBD`        | Keyboard event device, if it is not found            |
| `CARDSTARS_SCALE`      | Window scale for the PC version                      |

## How it plays

### The star map

The game opens on the star map. One planet fills the middle of the screen,
slowly spinning. Left and right fly to the next stop: the old planet slides
out, the new one spins in. Enter visits it.

Every stop is drawn as a real spinning ball (the surface scrolls across a
sphere, with a shadow on the night side) and has one thing of its own moving
around it: the Moon circling Earth, Jupiter's four big moons, Saturn's tilted
rings, Uranus tipped on its side with upright rings, Pluto's heart and its
moon Charon.

The game starts at Earth. Stops unlock outward one at a time. The Sun, Mercury
and Venus are an inward side trip that opens after Mars.

### A visit

A visit is one signature game and a mission quiz. The game is different at
every stop, so the next planet is a surprise. The rule for choosing each game:
do what a spacecraft could really do there. You land on rock. You fly past gas
giants. Where a planet has only ever had a flyby, the game is a flyby.

| Stop          | Game                 | You play                                                                 | Based on                                   | Practises                         |
|---------------|----------------------|--------------------------------------------------------------------------|--------------------------------------------|-----------------------------------|
| Sun           | Shield up            | Turn the probe so its heat shield always faces the Sun                   | Parker Solar Probe                         | Steady control                    |
| Mercury       | Stay in the twilight | Drive the strip between scorching day and frozen night, scoop ice        | MESSENGER finding ice in dark craters      | Pacing, judging speed             |
| Venus         | Cloud balloon        | Add and release gas to float in the gentle middle layer of cloud         | Vega balloons, 1985                        | Balance, small corrections        |
| Earth         | Lift-off             | Finish the countdown, then drop each booster on time                     | Any big rocket                             | Counting back in steps, timing    |
| Moon          | Touchdown            | Fire the engine to land gently on the pad before the fuel runs out       | Apollo 11                                  | Gentle control, taking away       |
| Mars          | Rover code           | Write a program, press Enter, watch the rover fetch a rock sample        | Perseverance                               | Coding: order, loops              |
| Asteroid belt | Answer blaster       | A sum appears; zap the rock that carries the right answer                | Dawn at Vesta and Ceres                    | Maths: sums, tables, division     |
| Jupiter       | Moon hop             | Jump outward from moon to moon as each one lines up                      | Galileo and Juno passing the four big moons| Timing, predicting                |
| Saturn        | Ring dive            | Dodge ice in the gap between the rings and the cloud tops                | Cassini's 22 final dives                   | Quick reactions                   |
| Uranus        | One-pass camera      | One flyby, five photos: aim where each circling moon will be             | Voyager 2, the only visitor                | Planning with a limited supply    |
| Neptune       | Wind rider           | Hop between wind bands to ride the ones going your way                   | Voyager 2 measuring the fastest winds      | Reading patterns, planning ahead  |
| Pluto         | Program the flyby    | Lay out WAIT, TURN and SNAP on a timeline, then watch the pass           | New Horizons                               | Coding: order and timing          |

In the flying games a hit costs one of three shields, never the run, so a
seven year old reaches every planet. Stars are for how well it went: up to
three for the game and three for the quiz.

**Coding** lives at Mars and Pluto, the two places where probes really are
programmed, because a radio message takes too long to steer them (up to 20
minutes to Mars, four and a half hours to Pluto). Commands are one key each,
as in Dungeon Coder: `FORWARD`, `LEFT`, `RIGHT`, `GRAB`, `REPEAT n` on Mars;
`WAIT n`, `TURN`, `SNAP` at Pluto. Six rover puzzles, the later ones need
`REPEAT`.

**Maths** is inside the games. The asteroid belt is the main one, the
countdown at Earth is another, and every quiz ends with a sum. Three levels, chosen on the title screen and changeable any
time:

- **Cadet** (about 7): adding and taking away up to 20, counting in 2s, 5s, 10s
- **Pilot** (about 8 to 9): up to 100, times tables 2, 3, 4, 5, 10, halves and doubles
- **Commander** (about 10): all times tables, division, two-step questions

### The mission quiz

Every stop ends with four "Did you know?" cards and then five questions:
four about the place and one sum. Each stop has eight facts, and the ones not
yet seen come first, so a second visit asks different questions. Rules for
the bank (`src/trivia.c`):

- Every answer has been shown on a card first. Nobody is quizzed on something
  the game has not told them.
- One sentence per question, short words, four short answers.
- Facts that keep changing are worded so they stay true: "Which planet has
  the most moons?", not "How many moons does Saturn have?".
- The game says so when it has bent the truth for fun. The real asteroid belt
  is mostly empty space, and a card says that right after the blaster game.

### Beyond

After Pluto the map keeps scrolling.

| Stop             | Game                                                                    |
|------------------|-------------------------------------------------------------------------|
| Kuiper Belt      | Not designed yet                                                        |
| Voyager          | The golden record: choose five things to send. No wrong answers.        |
| Oort Cloud       | Not designed yet                                                        |
| Proxima Centauri | Not designed yet (big-number maths about distance)                      |
| TRAPPIST-1       | Just right: pick the planets where water could be liquid                |
| The Milky Way    | Not designed yet (zoom out until the Sun is one dot)                    |

### Pilot, logbook, sound

The pilot is a new character, called Nova for now. The logbook (`L` on the
map) shows every stop, its stars and the golden record you made. Progress
saves after every game and quiz.

There is no sound in the first version. Sound is planned for later, here and
in Dungeon Coder.

## Controls

- **Arrow keys** – move on the map, steer, pick an answer. On the
  CardputerZero the arrows are `Fn` + a letter key. The game also takes those
  letter keys without `Fn`, so small hands do not have to hold two keys.
- **Enter** – choose, visit, run the program
- **Space** – the action key in each game (engine, jump, zap, photo)
- **Esc** – back; on the title screen, back to the launcher
- **L** – logbook, from the star map

In the Mars editor: `F` `L` `R` `G` add a command, `X` then a number adds a
`REPEAT`, Space ends the repeat, Del removes a line, Enter runs. At Pluto:
`W` `P` `C` `S`, Del, Enter.

## What comes from CardPoP

[CardPoP](https://github.com/AiiyyMan/CardPoP) (Dungeon Coder) already solved
running a game on this machine. Card Stars starts from the same base:

| From CardPoP                         | Use here                                               |
|--------------------------------------|--------------------------------------------------------|
| `plat_fb.c`                          | Unchanged: framebuffer drawing, finding the LCD, pixel format table, evdev keyboard, not grabbing the keyboard when started from the launcher |
| `plat_sdl.c`, `plat_headless.c`      | Unchanged: desktop preview and scripted screenshots    |
| `plat.h`, `main.c`                   | Same interface and 30 fps loop                         |
| `gfx.c`                              | Kept (320x170 RGB565 buffer, rectangles, font), extended with circles, lines, sprites and the spinning sphere |
| `sim.c` program interpreter          | Reworked for the rover and the flyby: same `REPEAT` brackets, new commands |
| Code editor in `app.c`               | Reused for the two coding games                        |
| `Makefile`, `.desktop`, icon script  | Same build targets and launcher install                |
| Save file and `--test` colour screen | Same approach                                          |
| `tests/test_sim.c` pattern           | Tests solve every coding puzzle and check every question in the bank |

The game is plain C11 with no libraries, like CardPoP. `app.c` there is one
1,400 line file; this game has many more screens, so it is split up from the
start.

## Code layout

```
src/main.c            game loop
src/plat*.c, plat.h   machine layer (from CardPoP): framebuffer, SDL, headless
src/gfx.c             renderer and font
src/sphere.c          spinning planets, rings and moons
src/common.c, cs.h    shared sprites, HUD, key helpers
src/app.c             screens, fact cards, quiz, logbook, save file
src/map.c             the stops and the star map
src/games_a.c         Sun, Mercury, Venus, Earth, Moon
src/games_b.c         asteroid belt, Jupiter, Saturn, Uranus, Neptune
src/games_c.c         Voyager, TRAPPIST-1
src/code.c            the two coding games (Mars, Pluto)
src/sim.c             rover and flyby rules and puzzles
src/maths.c           sum generator
src/trivia.c          the fact and question bank
tests/test_core.c     solves every coding puzzle, checks sums and every fact
assets/               launcher icon and the script that draws it
docs/screens.html     screen mock-ups
```

## Not built yet

- Sound (planned for here and for Dungeon Coder)
- Beyond stops: Kuiper Belt, Oort Cloud, Proxima Centauri, the Milky Way
- Help screens, and a fuel sum at the Moon
- Sources written next to each fact in the bank
- A difficulty pass after real children have played it

## Research behind the design

- **NASA Space Place** and **NASA Kids' Club** games are small and built on
  one idea each (drive a rover, work out a planet from clues), with a restart
  instead of a "game over". Each stop here is that kind of game.
- **Cosmolander** (7+) is the closest existing game: a screen per planet,
  quizzes that open mini-games. Its review faults it for needing a lot of
  reading with no read-aloud. This screen is tiny and has no voice, so text
  is kept to a sentence or two at a time.
- **Professor Astro Cat** is aimed at 7 to 10 but reviewers found some
  questions too hard. Hence fact cards before every quiz, and three levels.
- No game found combines planet trivia, maths and coding in one journey.

Sources:
[NASA Space Place games](https://spaceplace.nasa.gov/menu/play/) ·
[NASA Kids' Club](https://www.nasa.gov/learning-resources/nasa-kids-club/) ·
[Cosmolander review](https://www.commonsensemedia.org/app-reviews/cosmolander-missions-in-the-solar-system) ·
[Best outer space apps for kids](https://www.commonsensemedia.org/lists/best-outer-space-apps-and-games-for-kids) ·
[Professor Astro Cat](https://www.fatherly.com/gear/professor-astro-cats-solar-system-educational-app-for-kids) ·
[Parker Solar Probe](https://science.nasa.gov/missions/parker-solar-probe/10-things-to-know-about-parker-solar-probe) ·
[Ice on Mercury](https://nssdc.gsfc.nasa.gov/planetary/ice/ice_mercury.html) ·
[Vega balloons](https://ntrs.nasa.gov/citations/19860018820) ·
[Cassini ring dives](https://www.jpl.nasa.gov/news/cassini-finds-the-big-empty-close-to-saturn/) ·
[Voyager 2 at Uranus](https://www.nasa.gov/history/35-years-ago-voyager-2-explores-uranus) ·
[New Horizons data return](https://www.nasa.gov/feature/new-horizons-returns-last-bits-of-2015-flyby-data-to-earth) ·
[Voyager 1 at one light-day](https://science.nasa.gov/mission/voyager/voyager-1/voyager-1-what-is-a-light-day/) ·
[NASA: moon facts](https://science.nasa.gov/solar-system/moons/facts/) ·
[CardputerZero docs](https://docs.m5stack.com/en/CardputerZero)
