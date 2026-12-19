from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from diagnose import alignment_key, instruction_rows, report_difference
from match_function import compilation_workspace


class DiagnosticTests(unittest.TestCase):
    def test_exact_equality_is_reported(self):
        self.assertIn('exact bytes: True', report_difference(b'\xc5\xc9', b'\xc5\xc9', 0x4000))

    def test_stack_frame_is_a_meaningful_instruction_difference(self):
        report = report_difference(bytes.fromhex('c5 e8 fc c9'), bytes.fromhex('c5 e8 f8 c9'), 0x4000)
        self.assertIn('exact bytes: False', report)
        self.assertIn('add sp, -4', report)
        self.assertIn('add sp, -8', report)
        self.assertIn('instruction edits: 1 groups', report)

    def test_local_branches_are_only_elided_for_alignment(self):
        left = bytes.fromhex('c3 03 40 00 c9')
        right = bytes.fromhex('c3 04 40 00 c9')
        report = report_difference(left, right, 0x4000)
        self.assertIn('exact bytes: False', report)
        self.assertIn('STILL a mismatch', report)

    def test_external_calls_remain_distinct(self):
        rows = instruction_rows(bytes.fromhex('cd 00 10 cd 01 10'), 0x4000)
        self.assertNotEqual(alignment_key(rows[0], 0x4000, 6), alignment_key(rows[1], 0x4000, 6))

    def test_truncation_is_not_a_match(self):
        report = report_difference(b'\xc5\xc9', b'\xc5', 0x4000)
        self.assertIn('exact bytes: False', report)
        self.assertIn('first raw-byte difference: +0x1', report)

    def test_capture_keeps_fixed_artifacts_even_on_failure(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            output = root / 'capture'
            with patch('match_function.PREFIX', root / 'runtime'):
                with self.assertRaisesRegex(RuntimeError, 'compiler failed'):
                    with compilation_workspace(output) as work:
                        (work / 'unit.asm').write_text('partial output')
                        (work / 'runtime-config').write_text('must not copy')
                        raise RuntimeError('compiler failed')
            self.assertEqual((output / 'unit.asm').read_text(), 'partial output')
            self.assertFalse((output / 'runtime-config').exists())
            self.assertFalse(work.exists())


if __name__ == '__main__':
    unittest.main()
