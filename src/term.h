#ifndef TERM_H
#define TERM_H

#include <stddef.h>

/*
 * Terminal control layer (POSIX, Linux).
 *
 * term_init():
 *   - puts stdin in raw mode (no echo, no canonical, non-blocking reads via VMIN=0/VTIME=0)
 *   - switches to the alternate screen ("\x1b[?1049h"), hides cursor ("\x1b[?25l"),
 *     clears screen
 *   - installs SIGWINCH handler (sets a resize flag) and SIGINT/SIGTERM handlers
 *     (set a quit flag)
 *   - registers term_restore() with atexit()
 *   Returns 0 on success, -1 if stdout is not a TTY or setup fails.
 *
 * term_restore(): idempotent. Restores termios, shows cursor, resets colors
 *   ("\x1b[0m"), leaves alternate screen ("\x1b[?1049l").
 */
int  term_init(void);
void term_restore(void);

/* Current terminal size in character cells (ioctl TIOCGWINSZ). Falls back to 80x24. */
void term_get_size(int *cols, int *rows);

/* Returns 1 exactly once after each SIGWINCH (clears the flag), else 0. */
int  term_resized(void);

/*
 * Returns 1 if the program should exit: a SIGINT/SIGTERM was received, or a pending
 * key on stdin is 'q', 'Q', ESC (27) or Ctrl-C (3). Drains all pending input bytes.
 * Any other pending key is stored and can be fetched with term_last_key().
 */
int  term_should_quit(void);

/* Last non-quit key read by term_should_quit(), then cleared. Returns -1 if none. */
int  term_last_key(void);

/* Writes the whole buffer to stdout (loops on partial writes / EINTR). */
void term_write(const char *buf, size_t len);

#endif
