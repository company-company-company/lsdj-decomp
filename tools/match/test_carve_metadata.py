"""Guard against silently dropped data banks and data ranges hiding C code."""
import ast
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]


class CarveMetadataTests(unittest.TestCase):
    def setUp(self):
        module = ast.parse((ROOT / 'tools/carve_clean.py').read_text())
        self.node = next(statement.value for statement in module.body
                         if isinstance(statement, ast.AnnAssign)
                         and isinstance(statement.target, ast.Name)
                         and statement.target.id == 'MANUAL')

    def test_no_duplicate_bank_keys(self):
        banks = [ast.literal_eval(key) for key in self.node.keys]
        self.assertEqual(len(banks), len(set(banks)))

    def test_manual_data_does_not_cover_matching_c(self):
        ranges = ast.literal_eval(self.node)
        functions = json.loads((ROOT / 'tools/match/functions.json').read_text())
        for function in functions:
            start = int(function['offset'], 0)
            end = start + function['size']
            for bank, runs in ranges.items():
                for low, high in runs:
                    with self.subTest(function=function['function'], bank=bank,
                                      low=low, high=high):
                        self.assertTrue(end <= bank * 0x4000 + low or
                                        start >= bank * 0x4000 + high)

    def test_ranges_are_valid_within_each_bank(self):
        for bank, runs in ast.literal_eval(self.node).items():
            self.assertTrue(0 <= bank < 64)
            previous_end = 0
            for low, high in sorted(runs):
                with self.subTest(bank=bank, low=low, high=high):
                    self.assertTrue(0 <= low < high <= 0x4000)
                    self.assertGreaterEqual(low, previous_end)
                previous_end = high


if __name__ == '__main__':
    unittest.main()
