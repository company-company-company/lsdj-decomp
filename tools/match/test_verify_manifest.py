import contextlib
import copy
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
        self.compiler = self.enterContext(patch.object(verifier, 'compile_listing',
                                                        return_value=('asm', 'lst', 'rel')))
        self.bounds = self.enterContext(patch.object(verifier, 'function_bounds',
                            side_effect=lambda listing, name: (5, 7) if name == 'F' else (9, 11)))
        self.linker = self.enterContext(patch.object(verifier, 'function_bytes',
                            side_effect=lambda listing, name, rel, base, symbols:
                            self.rom[:2] if name == 'F' else self.rom[2:]))
        self.enterContext(contextlib.redirect_stdout(io.StringIO()))

    # Compatible with the Python version used by the local matching toolchain.
    def enterContext(self, manager):
        value = manager.__enter__()
        self.addCleanup(manager.__exit__, None, None, None)
        return value

    def verify(self, **kwargs):
        return verifier.verify_entries(self.entries, self.rom, root=self.root, **kwargs)

    def test_one_compilation_but_each_function_is_relocated(self):
        self.assertEqual(self.verify(), (4, 1))
        self.assertEqual(self.compiler.call_count, 1)
        self.assertEqual(self.linker.call_count, 2)
        self.assertEqual(self.linker.call_args_list[0].args[3:], (-5, {'X': 0x1234}))
        self.assertEqual(self.linker.call_args_list[1].args[3:], (-7, {'X': 0x4567}))

    def test_memory_folding_depends_on_resolved_symbols(self):
        for fold, address in [('fold_stack_hram_reloads', 0xff80), ('fold_wram_reloads', 0xc000),
                              ('fold_dead_wram_stores', 0xc000), ('fold_guarded_hram_reloads', 0xff80),
                              ('fold_indexed_hram_reloads', 0xff80), ('fold_indexed_stack_reloads', 0xc000),
                              ('fold_unsigned_word_limits', 0xc000)]:
            self.compiler.reset_mock()
            for entry in self.entries:
                entry[fold] = True
            self.entries[0]['symbols']['X'] = hex(address)
            self.assertEqual(self.verify(), (4, 2))
            self.assertEqual([call.kwargs['symbols'] for call in self.compiler.call_args_list],
                             [{'X': address}, {'X': 0x4567}])
            for entry in self.entries:
                del entry[fold]
        self.entries[1]['symbols']['X'] = '0xff80'
        self.assertEqual(self.verify(), (4, 1))

    def test_cache_does_not_survive_a_run(self):
        self.verify()
        self.verify()
        self.assertEqual(self.compiler.call_count, 2)

    def test_driver_is_explicit_and_part_of_cache_key(self):
        self.entries[1]['driver'] = 'sdcc'
        self.assertEqual(self.verify(), (4, 2))
        self.assertEqual([call.args[2] for call in self.compiler.call_args_list],
                         ['lcc', 'sdcc'])

    def test_direct_sdcc_reuse_and_flag_forwarding(self):
        for entry in self.entries:
            entry.update(driver='sdcc', flags=['--nogcse'])
        self.assertEqual(self.verify(), (4, 1))
        self.assertEqual(self.compiler.call_args.args[1:3], (['--nogcse'], 'sdcc'))

    def test_native_driver_reuse_and_separation(self):
        for entry in self.entries:
            entry.update(driver='native', flags=['--nogcse'])
        self.assertEqual(self.verify(), (4, 1))
        self.assertEqual(self.compiler.call_args.args[1:3], (['--nogcse'], 'native'))
        self.compiler.reset_mock()
        self.entries[1]['driver'] = 'sdcc'
        self.assertEqual(self.verify(), (4, 2))

    def test_unknown_driver_rejected_before_compilation(self):
        for driver in ('arbitrary-command', None, [], 7):
            self.entries[1]['driver'] = driver
            with self.assertRaisesRegex(ValueError, 'compiler driver'):
                self.verify()
        self.compiler.assert_not_called()

    def test_driver_specific_unknown_flags_disable_reuse(self):
        for entry in self.entries:
            entry.update(driver='sdcc', flags=['-Wf--nogcse'])
        self.assertEqual(self.verify(), (4, 2))

    def test_no_cache_compiles_each_entry(self):
        self.assertEqual(self.verify(use_cache=False), (4, 2))

    def test_flags_and_every_transform_are_part_of_the_key(self):
        for field, value in [('flags', ['-Wf--nogcse'])] + [(key, True) for key in verifier.TRANSFORMS]:
            with self.subTest(field=field):
                entries = copy.deepcopy(self.entries)
                entries[1][field] = value
                total, count = verifier.verify_entries(entries, self.rom, root=self.root)
                self.assertEqual((total, count), (4, 2))

    def test_distinct_sources_and_peepholes_are_separate(self):
        (self.root / 'other.c').write_text(self.source.read_text())
        self.entries[1]['source'] = 'other.c'
        self.assertEqual(self.verify(), (4, 2))
        self.entries[1]['source'] = 'unit.c'
        for name in ('a.peep', 'b.peep'):
            (self.root / name).write_text('// empty\n')
        self.entries[0]['peephole'] = 'a.peep'
        self.entries[1]['peephole'] = 'b.peep'
        self.assertEqual(self.verify(), (4, 2))

    def test_untracked_preprocessing_and_flags_disable_reuse(self):
        self.source.write_text('#define VALUE 1\nvoid F(void) {}\n')
        self.assertEqual(self.verify(), (4, 2))
        self.source.write_text('void F(void) {}\n')
        for entry in self.entries:
            entry['flags'] = ['-Wf--noinduction']
        self.assertEqual(self.verify(), (4, 2))

    def test_cached_output_still_rejects_mismatch_and_wrong_size(self):
        for bad in (b'\x00\x00', b'\x33'):
            with self.subTest(bad=bad):
                self.linker.side_effect = [self.rom[:2], bad]
                with self.assertRaises(ValueError):
                    self.verify(output_dir=self.root / 'out')
                self.assertFalse((self.root / 'out/G.inc').exists())

    def test_changed_source_is_rejected_during_compile(self):
        def compile_and_change(*args):
            self.source.write_text('changed\n')
            return 'asm', 'lst', 'rel'
        self.compiler.side_effect = compile_and_change
        with self.assertRaisesRegex(ValueError, 'input changed'):
            self.verify()

    def test_changed_source_is_rejected_before_cache_reuse(self):
        def link_and_change(*args):
            self.source.write_text('changed\n')
            return self.rom[:2]
        self.linker.side_effect = link_and_change
        with self.assertRaisesRegex(ValueError, 'input changed'):
            self.verify()

    def test_final_input_check_rejects_a_late_change(self):
        def link_and_change(listing, name, rel, base, symbols):
            if name == 'G':
                self.source.write_text('changed after cache reuse\n')
                return self.rom[2:]
            return self.rom[:2]
        self.linker.side_effect = link_and_change
        with self.assertRaisesRegex(ValueError, 'input changed'):
            self.verify()
        self.assertEqual(self.compiler.call_count, 1)

    def test_changed_peephole_is_rejected(self):
        peep = self.root / 'rules.peep'
        peep.write_text('// initial\n')
        for entry in self.entries:
            entry['peephole'] = 'rules.peep'
        def compile_and_change(*args):
            peep.write_text('// changed\n')
            return 'asm', 'lst', 'rel'
        self.compiler.side_effect = compile_and_change
        with self.assertRaisesRegex(ValueError, 'input changed'):
            self.verify()

    def test_banked_functions_use_logical_not_file_addresses(self):
        self.entries[1]['offset'] = '0x8000'
        self.rom = b'\x11\x22' + bytes(0x8000 - 2) + b'\x33\x44'
        self.linker.side_effect = [b'\x11\x22', b'\x33\x44']
        self.assertEqual(self.verify(), (4, 1))
        self.assertEqual(self.linker.call_args_list[1].args[3], 0x4000 - 9)

    def test_invalid_external_addresses_fail_before_compilation(self):
        for address in ('-1', '0x10000'):
            self.entries[0]['symbols']['X'] = address
            with self.assertRaises(ValueError):
                self.verify()
        self.compiler.assert_not_called()

    def test_invalid_ranges_and_names_fail_before_compilation(self):
        for field, value in [('size', 0), ('offset', '-1'), ('offset', '4'),
                             ('function', '../bad')]:
            entries = copy.deepcopy(self.entries)
            entries[0][field] = value
            with self.assertRaises(ValueError):
                verifier.verify_entries(entries, self.rom, root=self.root)
        for field, value in [('function', 'F'), ('offset', '1')]:
            entries = copy.deepcopy(self.entries)
            entries[1][field] = value
            with self.assertRaises(ValueError):
                verifier.verify_entries(entries, self.rom, root=self.root)
        self.compiler.assert_not_called()

    def test_emitted_include_contains_compiler_bytes(self):
        self.verify(output_dir=self.root / 'out')
        self.assertEqual((self.root / 'out/F.inc').read_text(),
            '; GENERATED by tools/match/match_function.py -- do not edit.\n\tdb $11, $22\n')
        self.assertIn('db $33, $44', (self.root / 'out/G.inc').read_text())



    def test_ordered_rules(self):
        from match_function import rule_bytes
        (self.root / 'a').write_bytes(b'// first')
        (self.root / 'b').write_bytes(b'second')
        self.entries[0]['peephole'] = ['a', 'b']
        self.entries[1]['peephole'] = ['b', 'a']
        self.assertEqual(self.verify(), (4, 2))
        self.assertEqual(rule_bytes(self.compiler.call_args_list[0].args[3]), b'// first\nsecond')

    def test_invalid_rules(self):
        for invalid in (42, [''], ['a', None]):
            self.entries[0]['peephole'] = invalid
            with self.assertRaisesRegex(ValueError, 'peephole'):
                self.verify()


if __name__ == '__main__':
    unittest.main()
