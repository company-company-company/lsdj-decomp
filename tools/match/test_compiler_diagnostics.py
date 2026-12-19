"""Legacy Windows diagnostics must not hide compiler failures behind decoding."""
from contextlib import redirect_stderr
import io
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match_function import run_exe


class CompilerDiagnosticTests(unittest.TestCase):
    def run_fake(self, returncode):
        result = SimpleNamespace(returncode=returncode, stdout='', stderr='bad byte: \ufffd\n')
        with patch('match_function.wine_command', return_value='wine'), \
             patch('match_function.wine_env', return_value={}), \
             patch('match_function.subprocess.run', return_value=result) as run:
            errors = io.StringIO()
            with redirect_stderr(errors):
                if returncode:
                    with self.assertRaises(SystemExit) as caught:
                        run_exe('sdcc.exe', [], Path('.'))
                    self.assertEqual(caught.exception.code, returncode)
                else:
                    run_exe('sdcc.exe', [], Path('.'))
            self.assertEqual(run.call_args.kwargs['errors'], 'replace')
            self.assertTrue(run.call_args.kwargs['capture_output'])
            return errors.getvalue()

    def test_failure_is_reported_and_still_fails(self):
        self.assertEqual(self.run_fake(7), 'bad byte: \ufffd\n')

    def test_success_is_quiet(self):
        self.assertEqual(self.run_fake(0), '')


if __name__ == '__main__':
    unittest.main()
