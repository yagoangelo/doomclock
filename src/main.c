#define _POSIX_C_SOURCE 200809L

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "term.h"
#include "fire.h"
#include "font.h"
#include "timer.h"
#include "theme.h"
#include "pause.h"
#include "aura.h"

#define FPS 30
#define FLOOR_INTENSITY 14

/* ---- growable output buffer ---- */

typedef struct {
    char  *p;
    size_t len, cap;
} Buf;

static int buf_reserve(Buf *b, size_t extra)
{
    if (b->len + extra <= b->cap)
        return 0;
    size_t ncap = b->cap ? b->cap : 4096;
    while (ncap < b->len + extra)
        ncap *= 2;
    char *np = realloc(b->p, ncap);
    if (!np)
        return -1;
    b->p = np;
    b->cap = ncap;
    return 0;
}

static void put_uint(Buf *b, unsigned v)
{
    char tmp[12];
    int n = 0;
    do {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        b->p[b->len++] = tmp[--n];
}

/* Appends "\x1b[<38|48>;2;R;G;Bm". Caller must have reserved >= 24 bytes. */
static void put_color(Buf *b, int fg, uint32_t rgb)
{
    b->p[b->len++] = '\x1b';
    b->p[b->len++] = '[';
    b->p[b->len++] = fg ? '3' : '4';
    b->p[b->len++] = '8';
    b->p[b->len++] = ';';
    b->p[b->len++] = '2';
    for (int c = 0; c < 3; c++) {
        b->p[b->len++] = ';';
        put_uint(b, (rgb >> (16 - 8 * c)) & 255u);
    }
    b->p[b->len++] = 'm';
}

static int clampi(int v)
{
    if (v < 0) return 0;
    if (v > FIRE_MAX_INTENSITY) return FIRE_MAX_INTENSITY;
    return v;
}

static uint32_t pixel_color(const Fire *f, const uint8_t *mask, const uint8_t *aura,
                            int x, int y, int visible, uint8_t palette[THEME_COLORS][3],
                            int blend, int pulse)
{
    size_t i = (size_t)y * (size_t)f->w + (size_t)x;
    int glyph = mask[i] == 1;
    int index = glyph ? (visible ? THEME_GLYPH : 0) : clampi(f->px[i]);
    uint32_t rgb = ((uint32_t)palette[index][0] << 16) |
                   ((uint32_t)palette[index][1] << 8) | palette[index][2];
    return aura_color(rgb, aura[i], glyph, blend, pulse);
}

/*
 * Differential render: emits only cells whose (top, bot) RGB colors differ
 * from cache (what is believed to be on screen), and updates cache as it goes.
 * cache holds cols*rows entries. Returns 0 on success, -1 on OOM.
 */
static int render_frame(Buf *b, const Fire *f, const uint8_t *mask, const uint8_t *aura,
                        int visible, uint8_t palette[THEME_COLORS][3], uint64_t *cache,
                        int cols, int rows, int blend, int pulse)
{
    static const char HALF[] = "\xE2\x96\x80"; /* U+2580 */

    b->len = 0;
    int cur_r = -1, cur_c = -1;     /* cursor (0-based), -1 = unknown */
    int cur_fg = -1, cur_bg = -1;   /* terminal colour state, -1 = unknown */

    for (int r = 0; r < rows; r++) {
        int ty = 2 * r, by = 2 * r + 1;
        uint64_t *crow = cache + (size_t)r * (size_t)cols;
        for (int x = 0; x < cols; x++) {
            uint32_t top = (ty < f->h && x < f->w) ? pixel_color(f, mask, aura, x, ty, visible, palette, blend, pulse) : 0;
            uint32_t bot = (by < f->h && x < f->w) ? pixel_color(f, mask, aura, x, by, visible, palette, blend, pulse) : 0;
            uint64_t cell = (uint64_t)top | ((uint64_t)bot << 24);
            if (crow[x] == cell)
                continue;

            /* cursor move (<=24) + glyph (3) + two colours (2*24) */
            if (buf_reserve(b, 80) < 0)
                return -1;

            if (cur_r != r || cur_c != x) {
                b->p[b->len++] = '\x1b';
                b->p[b->len++] = '[';
                put_uint(b, (unsigned)(r + 1));
                b->p[b->len++] = ';';
                put_uint(b, (unsigned)(x + 1));
                b->p[b->len++] = 'H';
            }

            if (top == 0 && bot == 0) {
                if (cur_bg != 0) {
                    put_color(b, 0, 0);
                    cur_bg = 0;
                }
                b->p[b->len++] = ' ';
            } else {
                if ((int)top != cur_fg) {
                    put_color(b, 1, top);
                    cur_fg = top;
                }
                if ((int)bot != cur_bg) {
                    put_color(b, 0, bot);
                    cur_bg = bot;
                }
                memcpy(b->p + b->len, HALF, 3);
                b->len += 3;
            }
            crow[x] = cell;

            if (x + 1 < cols) {
                cur_r = r;
                cur_c = x + 1;
            } else {
                cur_r = -1; /* pending-wrap state: position unreliable */
                cur_c = -1;
            }
        }
    }
    return 0;
}

/* ---- time helpers ---- */

static void add_ns(struct timespec *t, long ns)
{
    t->tv_nsec += ns;
    while (t->tv_nsec >= 1000000000L) {
        t->tv_nsec -= 1000000000L;
        t->tv_sec++;
    }
}

static int ts_before(const struct timespec *a, const struct timespec *b)
{
    return a->tv_sec < b->tv_sec ||
           (a->tv_sec == b->tv_sec && a->tv_nsec < b->tv_nsec);
}

int main(int argc, char **argv)
{
    TimerConfig config;
    int options = timer_parse_args(argc, argv, &config);
    if (options != 0) {
        if (options < 0)
            fputs("doomfire: invalid options or duration.\n", stderr);
        timer_usage(options > 0 ? stdout : stderr);
        return options > 0 ? 0 : 1;
    }
    if (term_init() != 0) {
        fprintf(stderr, "doomfire: failed to initialise terminal (is stdout a TTY?)\n");
        return 1;
    }

    int cols = 80, rows = 24;
    term_get_size(&cols, &rows);
    if (cols < 1) cols = 1;
    if (rows < 1) rows = 1;

    Fire fire = {0, 0, NULL};
    if (fire_init(&fire, cols, rows * 2) != 0) {
        term_restore();
        fprintf(stderr, "doomfire: out of memory\n");
        return 1;
    }
    uint8_t *mask = calloc((size_t)cols * (size_t)rows * 2, 1);
    uint8_t *aura = calloc((size_t)cols * (size_t)rows * 2, 1);
    Buf out = {NULL, 0, 0};
    uint64_t *cache = malloc((size_t)cols * (size_t)rows * sizeof *cache);
    if (!mask || !aura || !cache) {
        free(mask);
        free(aura);
        free(cache);
        fire_free(&fire);
        term_restore();
        fprintf(stderr, "doomfire: out of memory\n");
        return 1;
    }

    memset(cache, 0xFF, (size_t)cols * (size_t)rows * sizeof *cache);

    int floor_on = 0;
    int last_hour = -1, last_min = -1, last_colon = -1;
    int last_seconds = -1;
    TimerPhase last_phase = TIMER_CLOCK;
    uint8_t palette[THEME_COLORS][3];
    Playback playback = {0};
    int mask_dirty = 1;
    int status = 0;

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);
    const struct timespec started = next;
    const long frame_ns = 1000000000L / FPS;

    for (;;) {
        if (term_should_quit())
            break;

        struct timespec tick;
        clock_gettime(CLOCK_MONOTONIC, &tick);
        int64_t wall_ms = ((int64_t)(tick.tv_sec - started.tv_sec) * 1000000000 +
                           tick.tv_nsec - started.tv_nsec) / 1000000;
        playback_advance(&playback, wall_ms);
        TimerView view = timer_view(&config, playback.elapsed_ms);
        int key = term_last_key();
        if ((key == 'p' || key == 'P') && view.phase != TIMER_CLOCK && view.phase != TIMER_DONE)
            playback_toggle(&playback);
        int blend = playback_blend(&playback);
        if (key == 'f' || key == 'F') {
            floor_on = !floor_on;
            if (!floor_on)
                fire_set_floor(&fire, 0);
        }

        if (term_resized()) {
            int nc = cols, nr = rows;
            term_get_size(&nc, &nr);
            if (nc < 1) nc = 1;
            if (nr < 1) nr = 1;
            cols = nc;
            rows = nr;
            if (fire_resize(&fire, cols, rows * 2) != 0) {
                status = 1;
                break;
            }
            uint8_t *nm = realloc(mask, (size_t)cols * (size_t)rows * 2);
            if (!nm) {
                status = 1;
                break;
            }
            mask = nm;
            uint8_t *na = realloc(aura, (size_t)cols * (size_t)rows * 2);
            if (!na) {
                status = 1;
                break;
            }
            aura = na;
            uint64_t *nc2 = realloc(cache, (size_t)cols * (size_t)rows * sizeof *cache);
            if (!nc2) {
                status = 1;
                break;
            }
            cache = nc2;
            memset(cache, 0xFF, (size_t)cols * (size_t)rows * sizeof *cache);
            mask_dirty = 1;
            term_write("\x1b[2J", 4);
        }

        int aura_dirty = mask_dirty;
        if (view.phase == TIMER_CLOCK) {
            time_t now = time(NULL);
            struct tm tmv;
            if (localtime_r(&now, &tmv) == NULL)
                memset(&tmv, 0, sizeof tmv);
            int colon_on = (tmv.tm_sec % 2 == 0);
            if (mask_dirty || tmv.tm_hour != last_hour || tmv.tm_min != last_min ||
                colon_on != last_colon) {
                aura_dirty = 1;
                font_render_time(mask, fire.w, fire.h, tmv.tm_hour, tmv.tm_min, colon_on);
                last_hour = tmv.tm_hour;
                last_min = tmv.tm_min;
                last_colon = colon_on;
            }
        } else if (mask_dirty || view.seconds != last_seconds || view.phase != last_phase) {
            aura_dirty = 1;
            font_render_duration(mask, fire.w, fire.h, view.seconds);
            last_seconds = view.seconds;
        }
        mask_dirty = 0;
        last_phase = view.phase;

        if (aura_dirty)
            aura_build(aura, mask, fire.w, fire.h);
        theme_palette(&view, palette);

        /* Crossfade the living flames, then stop simulating once the aura settles. */
        if (!playback.paused || blend < 1000) {
            if (floor_on)
                fire_set_floor(&fire, FLOOR_INTENSITY);
            fire_step(&fire);
            fire_apply_sources(&fire, mask);
        }

        if (render_frame(&out, &fire, mask, aura, view.visible, palette, cache, cols, rows,
                         blend, aura_pulse(wall_ms)) != 0) {
            status = 1;
            break;
        }
        if (out.len > 0)
            term_write(out.p, out.len);

        /* frame pacing */
        add_ns(&next, frame_ns);
        struct timespec cur;
        clock_gettime(CLOCK_MONOTONIC, &cur);
        if (ts_before(&cur, &next)) {
            clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        } else {
            next = cur; /* fell behind; resync */
        }
    }

    free(out.p);
    free(cache);
    free(mask);
    free(aura);
    fire_free(&fire);
    if (status != 0) {
        term_restore();
        fprintf(stderr, "doomfire: out of memory\n");
    }
    return status;
}
