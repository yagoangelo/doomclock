"""Exercise the real program in a PTY, decoding the colors it actually renders."""
import codecs
import errno
import fcntl
import os
import pty
import re
import select
import signal
import struct
import subprocess
import termios
import time
import unittest


class Terminal:
    def __init__(self, *args):
        self.master, slave = pty.openpty()
        self.original = termios.tcgetattr(slave)
        fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack('HHHH', 24, 80, 0, 0))
        self.process = subprocess.Popen(['./doomfire', *args], stdin=slave, stdout=slave, stderr=slave)
        os.close(slave)
        self.started = time.monotonic()
        self.decoder = codecs.getincrementaldecoder('utf-8')()
        self.pending = ''
        self.raw = bytearray()
        self.row = self.col = 0
        self.fg = self.bg = (0, 0, 0)
        self.cells = {}

    def feed(self, chunk):
        self.raw.extend(chunk)
        text = self.pending + self.decoder.decode(chunk)
        i = 0
        while i < len(text):
            if text[i] == '\x1b':
                match = re.match(r'\x1b\[([0-9;?]*)([A-Za-z])', text[i:])
                if not match:
                    break
                params, op = match.groups()
                i += len(match[0])
                if op == 'H':
                    pos = [int(v) for v in params.split(';')] if params else [1, 1]
                    self.row, self.col = pos[0]-1, pos[-1]-1
                elif op == 'J' and params == '2':
                    self.cells.clear()
                elif op == 'm' and params:
                    values = [int(v) for v in params.split(';')]
                    if len(values) == 5 and values[1] == 2:
                        if values[0] == 38:
                            self.fg = tuple(values[2:])
                        elif values[0] == 48:
                            self.bg = tuple(values[2:])
                continue
            self.cells[self.col, self.row] = (text[i], self.fg, self.bg)
            self.col += 1
            i += 1
        self.pending = text[i:]

    def collect(self, seconds):
        until = time.monotonic() + max(0, seconds)
        while time.monotonic() < until:
            if select.select([self.master], [], [], min(0.03, max(0, until-time.monotonic())))[0]:
                try:
                    data = os.read(self.master, 65536)
                except OSError as error:
                    if error.errno == errno.EIO:
                        return
                    raise
                if not data:
                    return
                self.feed(data)

    def at(self, elapsed):
        self.collect(elapsed - (time.monotonic() - self.started))

    def pixel(self, x, y):
        ch, fg, bg = self.cells[x, y//2]
        return fg if ch == '▀' and y % 2 == 0 else bg

    def resize(self, cols, rows):
        fcntl.ioctl(self.master, termios.TIOCSWINSZ, struct.pack('HHHH', rows, cols, 0, 0))
        self.process.send_signal(signal.SIGWINCH)

    def close(self):
        if self.process.poll() is None:
            os.write(self.master, b'q')
            self.collect(0.3)
        try:
            self.process.wait(timeout=2)
            restored = termios.tcgetattr(self.master) == self.original
        finally:
            if self.process.poll() is None:
                self.process.kill()
                self.process.wait()
            os.close(self.master)
        return restored


class LiveTerminal(unittest.TestCase):
    def test_countdown_alert_cooldown_and_repeat(self):
        term = Terminal('--countdown', '00:01', '--cooldown', '00:02', '--repeat-after-cooldown')
        try:
            term.at(0.2)
            self.assertEqual(term.pixel(17, 26), (255, 48, 48))
            term.at(1.2)
            self.assertEqual(term.pixel(17, 26), (255, 48, 48))
            term.at(1.7)
            self.assertEqual(term.pixel(17, 26), (96, 0, 0))
            term.at(2.2)
            self.assertEqual(term.pixel(17, 26), (255, 48, 48))
            term.at(6.3)
            self.assertEqual(term.pixel(17, 26), (255, 255, 255))
            self.assertEqual(term.pixel(0, 0), (0, 0, 0))
            colors = [rgb for _, fg, bg in term.cells.values() for rgb in (fg, bg)]
            self.assertTrue(any(b > r and b > 0 for r, g, b in colors))
            term.at(8.3)
            self.assertEqual(term.pixel(17, 26), (255, 48, 48))
        finally:
            restored = term.close()
        self.assertTrue(restored)
        self.assertEqual(term.process.returncode, 0)
        self.assertIn(b'\x1b[?1049l', term.raw)

    def test_yellow_resize_floor_and_quit(self):
        term = Terminal('--countdown', '01:00')
        try:
            term.collect(0.2)
            self.assertEqual(term.pixel(17, 26), (255, 220, 48))
            term.resize(1, 1)
            term.collect(0.1)
            term.resize(80, 24)
            term.collect(0.2)
            self.assertEqual(term.pixel(17, 26), (255, 220, 48))
            os.write(term.master, b'f')
            term.collect(0.2)
            self.assertGreater(term.pixel(0, 47)[1], 0)
        finally:
            restored = term.close()
        self.assertTrue(restored)
        self.assertEqual(term.process.returncode, 0)

    def test_pause_keeps_time_and_replaces_fire_with_white_aura(self):
        term = Terminal('--countdown', '00:03', '--cooldown', '00:02')
        try:
            term.collect(0.2)
            os.write(term.master, b'p')
            term.collect(1.1)
            self.assertEqual(term.pixel(17, 26), (255, 255, 255))
            self.assertEqual(term.pixel(0, 0), (0, 0, 0))
            paused_digits = {(x, y) for y in range(48) for x in range(80)
                             if term.pixel(x, y) == (255, 255, 255)}
            halo = [term.pixel(x, y) for y in range(48) for x in range(80)]
            self.assertTrue(any(0 < r < 255 and r == g == b for r, g, b in halo))
            self.assertTrue(all(r == g == b for r, g, b in halo))
            term.collect(2.3)
            self.assertEqual(paused_digits, {(x, y) for y in range(48) for x in range(80)
                                            if term.pixel(x, y) == (255, 255, 255)})
            os.write(term.master, b'p')
            term.collect(1.1)
            self.assertEqual(term.pixel(17, 26), (255, 48, 48))
        finally:
            restored = term.close()
        self.assertTrue(restored)
        self.assertEqual(term.process.returncode, 0)

    def test_pause_cooldown_survives_resize_and_resumes_blue(self):
        term = Terminal('--countdown', '00:01', '--cooldown', '00:02', '--repeat-after-cooldown')
        try:
            term.at(6.2)
            os.write(term.master, b'p')
            term.collect(1.1)
            self.assertEqual(term.pixel(17, 26), (255, 255, 255))
            term.resize(1, 1)
            term.collect(0.1)
            term.resize(80, 24)
            term.collect(1.0)
            self.assertEqual(term.pixel(17, 26), (255, 255, 255))
            self.assertTrue(all(r == g == b for y in range(48) for x in range(80)
                                for r, g, b in [term.pixel(x, y)]))
            os.write(term.master, b'p')
            term.collect(1.1)
            self.assertEqual(term.pixel(17, 26), (255, 255, 255))
            self.assertTrue(any(b > r for y in range(48) for x in range(80)
                                for r, g, b in [term.pixel(x, y)]))
        finally:
            restored = term.close()
        self.assertTrue(restored)
        self.assertEqual(term.process.returncode, 0)

    def test_default_clock(self):
        term = Terminal()
        try:
            term.collect(0.2)
            self.assertTrue(any(fg == (255, 255, 255) for _, fg, _ in term.cells.values()))
            self.assertEqual(term.pixel(0, 0), (0, 0, 0))
        finally:
            restored = term.close()
        self.assertTrue(restored)
        self.assertEqual(term.process.returncode, 0)


if __name__ == '__main__':
    unittest.main()
