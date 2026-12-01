import subprocess
import unittest

class CommandLine(unittest.TestCase):
    def test_help_without_terminal(self):
        r = subprocess.run(['./doomfire', '--help'], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr)
        for flag in ('--countdown', '--cooldown', '--repeat-after-cooldown'):
            self.assertIn(flag, r.stdout)
        self.assertNotIn('\x1b', r.stdout)

    def test_invalid_options_fail_before_terminal_setup(self):
        for args in (['--countdown'], ['--countdown', '00:00'],
                     ['--countdown', '100:00'], ['--countdown', '01:60'],
                     ['--cooldown', '05:00'], ['--repeat-after-cooldown'],
                     ['--countdown', '01:00', '--repeat-after-cooldown'],
                     ['--countdown', '1m'], ['--unknown']):
            with self.subTest(args=args):
                r = subprocess.run(['./doomfire', *args], capture_output=True, text=True)
                self.assertNotEqual(r.returncode, 0)
                self.assertIn('Usage:', r.stderr)
                self.assertNotIn('TTY', r.stderr)
                self.assertNotIn('\x1b', r.stderr)

if __name__ == '__main__':
    unittest.main()
