#define _POSIX_C_SOURCE 200809L

#include "term.h"

#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static struct termios g_orig;
static volatile sig_atomic_t g_active = 0;
static volatile sig_atomic_t g_resized = 0;
static volatile sig_atomic_t g_quit = 0;
static int g_last_key = -1;
static int g_atexit_registered = 0;

static void on_winch(int sig)
{
    (void)sig;
    g_resized = 1;
}

static void on_quit(int sig)
{
    (void)sig;
    g_quit = 1;
}

void term_write(const char *buf, size_t len)
{
    while (len > 0) {
        ssize_t n = write(STDOUT_FILENO, buf, len);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN) {
                nanosleep(&(struct timespec){0, 1000000L}, NULL);
                continue;
            }
            return;
        }
        buf += (size_t)n;
        len -= (size_t)n;
    }
}

void term_restore(void)
{
    static const char seq[] = "\x1b[0m\x1b[?25h\x1b[?1049l";

    if (!g_active)
        return;
    g_active = 0;
    term_write(seq, sizeof seq - 1);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_orig);
}

int term_init(void)
{
    struct termios raw;
    struct sigaction sa;
    static const char seq[] = "\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H";

    if (g_active)
        return 0;
    if (!isatty(STDOUT_FILENO) || !isatty(STDIN_FILENO))
        return -1;
    if (tcgetattr(STDIN_FILENO, &g_orig) < 0)
        return -1;

    raw = g_orig;
    raw.c_iflag &= (tcflag_t) ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_lflag &= (tcflag_t) ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) < 0)
        return -1;

    memset(&sa, 0, sizeof sa);
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sa.sa_handler = on_winch;
    sigaction(SIGWINCH, &sa, NULL);
    sa.sa_handler = on_quit;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    g_quit = 0;
    g_resized = 0;
    g_last_key = -1;
    g_active = 1;

    if (!g_atexit_registered) {
        if (atexit(term_restore) != 0) {
            term_restore();
            return -1;
        }
        g_atexit_registered = 1;
    }

    term_write(seq, sizeof seq - 1);
    return 0;
}

void term_get_size(int *cols, int *rows)
{
    struct winsize ws;
    int c = 80, r = 24;

    memset(&ws, 0, sizeof ws);
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        c = ws.ws_col;
        r = ws.ws_row;
    }
    if (cols)
        *cols = c;
    if (rows)
        *rows = r;
}

int term_resized(void)
{
    if (g_resized) {
        g_resized = 0;
        return 1;
    }
    return 0;
}

int term_should_quit(void)
{
    unsigned char buf[64];

    if (g_quit)
        return 1;

    for (;;) {
        ssize_t n = read(STDIN_FILENO, buf, sizeof buf);
        if (n < 0) {
            if (errno == EINTR) {
                if (g_quit)
                    return 1;
                continue;
            }
            break; /* EAGAIN or other error */
        }
        if (n == 0)
            break;
        for (ssize_t i = 0; i < n; i++) {
            int k = buf[i];
            if (k == 'q' || k == 'Q' || k == 27 || k == 3)
                g_quit = 1;
            else
                g_last_key = k;
        }
    }
    return g_quit ? 1 : 0;
}

int term_last_key(void)
{
    int k = g_last_key;
    g_last_key = -1;
    return k;
}
