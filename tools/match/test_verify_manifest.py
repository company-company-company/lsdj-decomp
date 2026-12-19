import contextlib
import io
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import verify_manifest as verifier


class ManifestVerificationTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.root = Path(self.directory.name)
        self.source = self.root / 'unit.c'
        self.source.write_text('void F(void) {} void G(void) {}\n')
        self.rom = bytes.fromhex('11 22 33 44')
        self.entries = [dict(function='F', source='unit.c', offset='0', size=2,
                             symbols={'X': '0x1234'}),
                        dict(function='G', source='unit.c', offset='2', size=2,
                             symbols={'X': '0x4567'})]
        self.compiler = self.enter(patch.object(verifier, 'compile_listing',
                                                return_value=('asm', 'lst', 'rel')))
        self.enter(patch.object(verifier, 'function_bounds',
                                side_effect=lambda listing, name: (5, 7) if name == 'F' else (9, 11)))
        self.linker = self.enter(patch.object(
            verifier, 'function_bytes',
            side_effect=lambda listing, name, rel, base, symbols:
            self.rom[:2] if name == 'F' else self.rom[2:]))
        self.enter(contextlib.redirect_stdout(io.StringIO()))

    def enter(self, manager):
        value = manager.__enter__()
        self.addCleanup(manager.__exit__, None, None, None)
        return value

    def verify(self, **kwargs):
        return verifier.verify_entries(self.entries, self.rom, root=self.root, **kwargs)

    def test_each_function_is_built_and_relocated_on_its_own(self):
        self.assertEqual(self.verify(), (4, 2))
        self.assertEqual([call.args[1] for call in self.compiler.call_args_list], ['F', 'G'])
        self.assertEqual(self.linker.call_args_list[0].args[3:], (-5, {'X': 0x1234}))
        self.assertEqual(self.linker.call_args_list[1].args[3:], (-7, {'X': 0x4567}))

    def test_an_entry_cannot_carry_options(self):
        for key in ('flags', 'peephole', 'driver', 'tuning'):
            self.entries[1][key] = True
            with self.assertRaisesRegex(ValueError, 'unknown keys'):
                self.verify()
            del self.entries[1][key]
        self.compiler.assert_not_called()

    def test_mismatch_and_wrong_size_are_rejected(self):
        self.rom = bytes.fromhex('11 22 33 45')
        self.linker.side_effect = lambda *args: bytes.fromhex('11 22') if args[1] == 'F' else bytes.fromhex('33 44')
        with self.assertRaisesRegex(ValueError, 'G differs'):
            self.verify()
        self.linker.side_effect = lambda *args: bytes.fromhex('11 22 33')
        with self.assertRaisesRegex(ValueError, 'manifest size'):
            self.verify()

    def test_changed_source_is_rejected(self):
        def compile_and_edit(source, name):
            self.source.write_text('changed\n')
            return ('asm', 'lst', 'rel')
        self.compiler.side_effect = compile_and_edit
        with self.assertRaisesRegex(ValueError, 'input changed'):
            self.verify()

    def test_banked_functions_use_logical_addresses(self):
        self.rom = bytes(0x4000) + self.rom
        self.entries[0]['offset'], self.entries[1]['offset'] = '0x4000', '0x4002'
        self.linker.side_effect = lambda listing, name, rel, base, symbols: (
            self.rom[0x4000:0x4002] if name == 'F' else self.rom[0x4002:])
        self.verify()
        self.assertEqual(self.linker.call_args_list[0].args[3], 0x4000 - 5)

    def test_invalid_entries_fail_before_compilation(self):
        cases = [(0, 'function', '9x', 'invalid function name'), (1, 'function', 'F', 'duplicate'),
                 (1, 'offset', '1', 'overlaps'), (0, 'size', 0, 'invalid ROM range'),
                 (0, 'symbols', {'X': '0x10000'}, 'invalid external symbol')]
        for index, key, value, message in cases:
            saved = self.entries[index][key]
            self.entries[index][key] = value
            with self.assertRaisesRegex(ValueError, message):
                self.verify()
            self.entries[index][key] = saved
        self.compiler.assert_not_called()

    def test_emitted_include_contains_compiler_bytes(self):
        output = self.root / 'out'
        self.verify(output_dir=output)
        self.assertIn('db $11, $22', (output / 'F.inc').read_text())


if __name__ == '__main__':
    unittest.main()
