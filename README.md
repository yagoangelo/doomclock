<div align="center">

# 🔥 doomclock

**Time burns. Your terminal should too.**

A tiny terminal clock written in C, with white-hot digits and classic DOOM-style fire.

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

## Keep it burning

| Key | Action |
| --- | --- |
| `F` | Toggle the floor fire |
| `Q` or `Esc` | Quit |
| `Ctrl+C` | Quit |

Resize the terminal and the clock scales with it. The time uses your system's local timezone in 24-hour `HH:MM` format; the colon blinks every second.

### A little extra heat

Press `F` for a low bed of fire along the bottom of the screen.

![Doomclock with the optional floor fire enabled](docs/images/floor-fire.png)

<sub>Images render captured output from the running terminal app inside a decorative frame.</sub>

## Under the embers

- **Readable digits.** A built-in bitmap font keeps the numbers white-hot and their interiors dark.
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
| `src/term.c` | Terminal setup, keyboard input, and resize handling |
| `Makefile` | Build, run, and clean targets |

The root-level `main.c` is an early standalone fire experiment. The Makefile builds the clock from `src/`.

```sh
make clean    # Remove the executable and object files
make         # Rebuild
```

For the intended look, use a dark terminal background and a font with the `▀` glyph. Run directly in an interactive terminal; redirected output is not supported.
