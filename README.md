<div align="center">

# 🔥 doomclock

**Time burns. Your terminal should too.**

A tiny C terminal clock and countdown timer, with classic DOOM-style fire and a blue-fire cooldown.

`C11` · `37-color fire palette` · `30 FPS` · `No external libraries`

![Doomclock showing local time with flames rising from the digits](docs/images/clock.png)

</div>

## Light it up

You need a C compiler, Make, and a POSIX terminal with 24-bit color and Unicode half-block support. Linux is the primary target.

From the project directory:

```sh
make
./doomfire
```

Or build and launch in one step:

```sh
make run
```

The project is called **doomclock**; the executable is currently named `doomfire`.

## Focus. Burn. Cool down.

Set a countdown, follow it with a blue-fire break, and optionally repeat the cycle:

```sh
# 25-minute countdown
./doomfire --countdown 25:00

# 25 minutes of focus, then a 5-minute cooldown
./doomfire --countdown 25:00 --cooldown 05:00

# Repeat automatically after every cooldown
./doomfire --countdown 25:00 --cooldown 05:00 --repeat-after-cooldown
```

Durations use **MM:SS**, from `00:01` to `99:59`. Both countdown and cooldown display minutes and seconds, with a steady colon.

| Phase | What you see |
| --- | --- |
| More than a minute remaining | White digits, warm flames |
| Last minute (`01:00`–`00:11`) | Yellow digits; the dark background gradually turns red |
| Last 10 seconds (`00:10`–`00:01`) | Red digits, warm flames |
| Countdown reaches zero | Red `00:00` blinks for **5 seconds** |
| Cooldown | White digits and **blue flames**, on a black background |
| Cooldown ends | A new countdown if repeat is enabled; otherwise hold `00:00` |

The five-second alert happens before the cooldown starts, so it does not shorten your break. Cooldown stays blue throughout, without the yellow/red warnings. Without a cooldown, the countdown holds `00:00` after its alert. Press `Q` to exit at any time.

| Last minute | Final seconds | Cooldown |
| :---: | :---: | :---: |
| ![Yellow countdown digits and a dark red background](docs/images/countdown-warning.png) | ![Red countdown digits during the last ten seconds](docs/images/countdown-urgent.png) | ![White cooldown digits surrounded by blue fire](docs/images/cooldown.png) |

`--repeat-after-cooldown` requires both `--countdown` and `--cooldown`. Use `./doomfire --help` for all options. With no flags, the original local clock starts as usual.

## Keep it burning

| Key | Action |
| --- | --- |
| `P` | Pause/resume countdown, zero alert, or cooldown |
| `F` | Toggle the floor fire |
| `Q` or `Esc` | Quit |
| `Ctrl+C` | Quit |

Resize the terminal and the digits scale with it. In clock mode, the time uses your system's local timezone in 24-hour `HH:MM` format; the colon blinks every second.

### Pause to heal

Press **P** during a countdown or cooldown to freeze the timer exactly where it is. Over roughly one second, the flames soften into a **pulsing white aura** around the digits. The warning background also fades to black.

Press **P** again to continue: the aura fades out and the original warm or blue flames return smoothly. The remaining time is preserved, including fractions of a second. Pausing the five-second zero alert freezes that interval too. `P` has no effect on the ordinary wall clock or a completed timer.

![Real terminal capture: fire transitions into a white healing aura, then returns on resume](docs/images/pause-demo.gif)

### A little extra heat

Press `F` for a low bed of fire along the bottom of the screen.

![Doomclock with the optional floor fire enabled](docs/images/floor-fire.png)

<sub>Images render captured output from the running terminal app inside a decorative frame.</sub>

## Under the embers

- **Readable digits.** A built-in bitmap font keeps the numbers white-hot and their interiors dark.
- **Steady timing.** Countdown phases use elapsed monotonic time, avoiding drift from frame delays or changes to the system clock.
- **Living flames.** Heat rises with randomized drift and cooling through a 37-color palette.
- **Terminal-sized pixels.** Unicode half blocks fit two vertical pixels into each character cell.
- **Lean redraws.** Only changed cells are emitted, with animation paced at 30 frames per second.
- **Clean exit.** The terminal's cursor and settings are restored on normal shutdown.

## Find your way around

| File | Purpose |
| --- | --- |
| `src/main.c` | Clock loop, frame pacing, and differential rendering |
| `src/fire.c` | Heat propagation and color palette |
| `src/font.c` | Scalable bitmap digits |
| `src/timer.c` | Duration parsing, countdown phases, alerts, and repeat timing |
| `src/theme.c` | Warm/blue fire palettes, digit colors, and warning background |
| `src/pause.c` | Precise pause timing and reversible transitions |
| `src/aura.c` | Soft white halo and breathing animation |
| `src/term.c` | Terminal setup, keyboard input, and resize handling |
| `Makefile` | Build, run, and clean targets |

```sh
make clean    # Remove the executable and object files
make         # Rebuild
```

Run `make test` for timing/color unit tests, CLI validation, and real terminal integration tests. The test runner also requires Python 3 (standard library only).

For the intended look, use a dark terminal background and a font with the `▀` glyph. Run directly in an interactive terminal; redirected output is not supported.
