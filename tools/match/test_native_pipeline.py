"""Native preprocessing/compilation/assembly stays isolated from Wine."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import match_function as matcher
from verify_manifest import TRANSFORMS


class NativePipelineTests(unittest.TestCase):
    def enterContext(self, context):
        result = context.__enter__()
        self.addCleanup(context.__exit__, None, None, None)
        return result

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(patch.object(matcher, 'ROOT', self.root))
        self.enterContext(patch.object(matcher, 'NATIVE_GBDK', self.root / 'native'))
        self.enterContext(patch.object(matcher, 'GBDK', self.root / 'missing-windows'))
        (self.root / 'native/bin').mkdir(parents=True)
        for name in ('sdcc', 'sdcpp', 'as-gbz80'):
            (self.root / 'native/bin' / name).touch()
        self.source = self.root / 'source.c'
        self.source.write_text('#define VALUE 1\nint f(void) { return VALUE; }\n')
        self.peep = self.root / 'extra.peep'
        self.peep.write_text('replace {\nld a,a\n} by {\n}\n')

    def test_three_native_stages_and_artifacts(self):
        calls = []
        def run(name, args, work):
            calls.append((name, args))
            self.assertEqual(work.parent, self.root / 'build/native-temp')
            if name == 'sdcpp':
                self.assertEqual((work / 'unit.c').read_bytes(), self.source.read_bytes())
                (work / 'unit.i').write_text('int f(void) { return 1; }\n')
            elif name == 'sdcc':
                self.assertTrue((work / 'unit.i').is_file())
                (work / 'unit.asm').write_text('; assembly\n')
            elif name == 'as-gbz80':
                (work / 'unit.lst').write_text('listing\n')
                (work / 'unit.o').write_text('XL\n')
        output = self.root / 'captured'
        with patch.object(matcher, 'run_native', side_effect=run), \
                patch.object(matcher, 'run_exe') as wine:
            result = matcher.compile_listing(self.source, ['--nogcse'], 'native',
                                             self.peep, capture_dir=output)
        wine.assert_not_called()
        self.assertEqual(result, ('; assembly\n', 'listing\n', 'XL\n'))
        self.assertEqual([name for name, _ in calls], ['sdcpp', 'sdcc', 'as-gbz80'])
        self.assertIn('-DSDCC_PORT=gbz80', calls[0][1])
        self.assertEqual(calls[1][1], ['-mgbz80', '--nogcse', '--peep-file',
                                     'extra.peep', '--c1mode', 'unit.i', 'unit.asm'])
        self.assertEqual(calls[2][1], ['-g', '-l', '-o', 'unit.o', 'unit.asm'])
        self.assertEqual((output / 'unit.i').read_text(), 'int f(void) { return 1; }\n')
        self.assertEqual(list((self.root / 'build/native-temp').iterdir()), [])

    def test_selective_manifest_flags_enable_only_the_requested_pass(self):
        indirect = 'ld a,(bc)\nld c,a\nld a,c\n'
        arithmetic = 'sbc a,(hl)\nld b,a\n'
        spill = 'lda hl,1(sp)\nld (hl),a\n'
        compare = spill + 'ld a,(hl)\ncp a,#0x00\n'
        assignment = 'ld a,c\nld (de),a\nld e,c\n'
        registers = indirect + assignment + arithmetic + 'ld a,b\n'
        stack = compare + spill + 'ld a,(hl)\n'

        def run(name, args, work):
            if name == 'sdcc':
                (work / 'unit.asm').write_text(registers + stack)
            elif name == 'as-gbz80':
                (work / 'unit.lst').write_text('listing\n')
                (work / 'unit.o').write_text('XL\n')

        for flag, expected in (
                ('fold_selective_register_reloads', indirect + assignment + arithmetic + stack),
                ('fold_assignment_register_reloads',
                 'ld a,(bc)\nld c,a\n' + assignment + arithmetic + stack),
                ('fold_selective_stack_forwards', registers + compare + spill)):
            with self.subTest(flag=flag), patch.object(matcher, 'run_native', side_effect=run):
                folds = [key == flag for key in TRANSFORMS]
                asm, _, _ = matcher.compile_listing(self.source, [], 'native', None, *folds)
                self.assertEqual(asm, expected)

    def test_zero_test_options_compose_in_manifest_order(self):
        spill = 'ld a,(de)\nlda hl,3(sp)\nld (hl),a\n'
        test = 'xor a,a\nor a,(hl)\n'
        saved = 'ld c,a\nld (hl),c\n'
        transfer = 'ld hl,#_src + 0\nld a,(hl)\nld (de),a\n'
        guard = 'jp z,001$\n'
        source = spill + test + guard + saved + 'or a,a\n' + transfer + test

        def run(name, args, work):
            if name == 'sdcc':
                (work / 'unit.asm').write_text(source)
            elif name == 'as-gbz80':
                (work / 'unit.lst').write_text('listing\n')
                (work / 'unit.o').write_text('XL\n')

        def compile_with(*flags):
            with patch.object(matcher, 'run_native', side_effect=run):
                folds = [key in flags for key in TRANSFORMS]
                return matcher.compile_listing(self.source, [], 'native', None, *folds,
                                               symbols={'src': 0xc000})[0]

        stack = ('fold_selective_stack_forwards', 'fold_stack_updates', 'fold_zero_test_reloads')
        selective = 'fold_selective_zero_test_reloads'
        stores = 'fold_store_zero_tests'
        self.assertEqual(compile_with(*stack), source.replace(test, '\tor\ta,a\n', 1))
        self.assertEqual(compile_with(*stack, selective), source)
        expected = spill + test + guard + saved + '\tor\ta,c\n' + transfer
        self.assertEqual(compile_with(stores), expected + test)
        self.assertEqual(compile_with(*stack, selective, stores, 'fold_wram_reloads'),
                         expected + '\tor\ta,a\n')

    def test_preprocessor_failure_stops_pipeline(self):
        with patch.object(matcher, 'run_native', side_effect=SystemExit(1)) as native, \
                patch.object(matcher, 'run_exe') as wine:
            with self.assertRaises(SystemExit):
                matcher.compile_listing(self.source, [], 'native', None)
        self.assertEqual(native.call_count, 1)
        wine.assert_not_called()

    def test_stack_and_branch_options_route_independently(self):
        absolute = 'jr nz,1$\njp 2$\n1$:\njp 3$\n2$:\n'
        relative = 'jp nz,4$\njr 5$\n4$:\njp 3$\n5$:\n3$:\n'
        neighbor = ('lda hl,3(sp)\nld (hl),a\nlda hl,4(sp)\nld d,h\nld e,l\n'
                    'ld a,(de)\nld b,a\ndec b\nlda hl,2(sp)\nld a,(hl)\nld de,#0x1234\n')
        spill = 'lda hl,1(sp)\nld (hl),b\nxor a,a\nor a,(hl)\n'
        limit = 'xor a,a\nld a,#0xFF\nsbc a,c\nld a,#0x00\nsbc a,b\n'
        paths = 'jp c,6$\nlda hl,0(sp)\nld a,(hl)\nret\n6$:\nxor a,a\nld hl,#_p\n'
        source = absolute + relative + neighbor + spill + limit + paths

        def run(name, args, work):
            if name == 'sdcpp':
                (work / 'unit.i').write_text('int f(void) { return 1; }\n')
            elif name == 'sdcc':
                (work / 'unit.asm').write_text(source)
            elif name == 'as-gbz80':
                (work / 'unit.lst').write_text('listing\n')
                (work / 'unit.o').write_text('XL\n')

        for flag, expected in (
                ('fold_relative_skip_trampolines', absolute + '\tjp\tnz,3$\n5$:\n3$:\n'
                 + neighbor + spill + limit + paths),
                ('fold_adjacent_stack_decrements', absolute + relative
                 + 'lda hl,3(sp)\n\tld\t(hl+),a\n\tld\ta,(hl)\n\tadd\ta,#0xFF\n'
                   '\tld\tb,a\nlda hl,2(sp)\nld a,(hl)\nld de,#0x1234\n' + spill + limit + paths),
                ('fold_unsigned_word_limits', source.replace(limit, '\tld\thl,#0xFF00\n\tadd\thl,bc\n')),
                ('fold_stack_register_tests', source.replace('xor a,a\nor a,(hl)',
                                                             '\tld\ta,b\n\tor\ta,b'))):
            with self.subTest(flag=flag), patch.object(matcher, 'run_native', side_effect=run):
                folds = [key == flag for key in TRANSFORMS]
                asm, _, _ = matcher.compile_listing(self.source, [], 'native', None, *folds)
                self.assertEqual(asm, expected)
                argv = ['match_function.py', '--c', str(self.source), '--func', 'f',
                        '--driver', 'native', '--' + flag.replace('_', '-')]
                with patch('sys.argv', argv), patch.object(matcher, 'compile_listing',
                                                           side_effect=RuntimeError) as compile_unit:
                    with self.assertRaises(RuntimeError):
                        matcher.main()
                    self.assertEqual(compile_unit.call_args.args[4:], tuple(folds))

    def test_staged_bit_reload_uses_preprocessed_spill_qualifiers(self):
        asm = ('lda hl,5(sp)\nld (hl),e\nlda sp,2(sp)\nld c,(hl)\nld a,c\n'
               'bit 7,a\njp z,001$\nld a,(hl)\n')

        def run(name, args, work):
            if name == 'sdcpp':
                (work / 'unit.i').write_text(f'void f(void) {{ {declaration} }}\n')
            elif name == 'sdcc':
                (work / 'unit.asm').write_text(asm)
            elif name == 'as-gbz80':
                (work / 'unit.lst').write_text('listing\n')
                (work / 'unit.o').write_text('XL\n')

        folds = tuple(key == 'fold_conditional_a_reloads' for key in TRANSFORMS)
        for declaration in ('unsigned char x;', 'volatile unsigned char x;', '_asm nop _endasm;'):
            with patch.object(matcher, 'run_native', side_effect=run):
                result = matcher.compile_listing(self.source, [], 'native', None, *folds)
                expected = asm.removesuffix('ld a,(hl)\n') if declaration == 'unsigned char x;' else asm
                self.assertEqual(result[0], expected)

    def test_stack_call_saves_use_preprocessed_native_declarations_only(self):
        declaration = ('extern unsigned char consume(unsigned char x) nonbanked;\n'
                       'unsigned char f(void) nonbanked { return consume(1); }\n')
        asm = ('.globl _consume\n___f_start:\n_f:\npush bc\nld a,#0x01\nld b,a\n'
               'push af\ninc sp\n; genCall\ncall _consume\nld b,e\nlda sp,1(sp)\n'
               'pop bc\nret\n___f_end:\n')

        def run(name, args, work):
            if name == 'sdcpp':
                (work / 'unit.i').write_text(declaration)
            elif name == 'sdcc':
                (work / 'unit.asm').write_text(asm)
            elif name == 'as-gbz80':
                (work / 'unit.lst').write_text('listing\n')
                (work / 'unit.o').write_text('XL\n')

        folds = tuple(key == 'fold_stack_call_saves' for key in TRANSFORMS)
        with patch.object(matcher, 'run_native', side_effect=run):
            self.assertEqual(matcher.compile_listing(self.source, [], 'native', None)[0], asm)
            result = matcher.compile_listing(self.source, [], 'native', None, *folds)
            self.assertEqual(result[0], asm.replace('ld b,a\n', ''))
        for driver in ('lcc', 'sdcc'):
            with self.assertRaisesRegex(ValueError, 'native'):
                matcher.compile_listing(self.source, [], driver, None, *folds)
        argv = ['match_function.py', '--c', str(self.source), '--func', 'f',
                '--driver', 'native', '--fold-stack-call-saves']
        with patch('sys.argv', argv), patch.object(matcher, 'compile_listing',
                                                   side_effect=RuntimeError) as compile_unit:
            with self.assertRaises(RuntimeError):
                matcher.main()
            self.assertEqual(compile_unit.call_args.args[4:], folds)

    def test_missing_native_tool_is_not_silent_windows_fallback(self):
        with patch.object(matcher, 'NATIVE_GBDK', self.root / 'missing-native'), \
                patch.object(matcher, 'run_native') as native, \
                patch.object(matcher, 'run_exe') as wine:
            with self.assertRaisesRegex(SystemExit, 'native GBDK'):
                matcher.compile_listing(self.source, [], 'native', None)
        native.assert_not_called()
        wine.assert_not_called()


if __name__ == '__main__':
    unittest.main()
