"""Long ASxxxx symbols retain exact boundaries in source listing rows."""
import unittest

from match_function import function_bounds, label_addr


class ListingBoundaryTests(unittest.TestCase):
    def test_existing_symbol_table(self):
        self.assertEqual(label_addr('  8 ___F_start  0123 R\n', '___F_start'), 0x123)

    def test_long_exact_definitions(self):
        listing = ('   0000       60 ___PhraseFindNoteFromCursor_start:\n'
                   '   002D      120 ___PhraseFindNoteFromCursor_end:\n'
                   '  8 ___PhraseFindNoteFromCursor_star   0000 R\n')
        self.assertEqual(function_bounds(listing, 'PhraseFindNoteFromCursor'), (0, 45))

    def test_truncated_symbol_alone_does_not_guess(self):
        self.assertIsNone(label_addr('  8 ___LongFunction_star  0000 R\n',
                                     '___LongFunction_start'))

    def test_comments_and_substrings_are_not_definitions(self):
        for listing in ('   0000 60 ; ___F_start:\n',
                        '   0000 60 ___Other___F_start:\n',
                        '  8 ___Other___F_start  0000 R\n',
                        '   0000 ___F_start:\n'):
            self.assertIsNone(label_addr(listing, '___F_start'))

    def test_conflicting_definitions_fail_closed(self):
        with self.assertRaisesRegex(SystemExit, 'conflicting listing definitions'):
            label_addr('  0000 1 ___F_start:\n  0001 2 ___F_start:\n', '___F_start')


if __name__ == '__main__':
    unittest.main()
