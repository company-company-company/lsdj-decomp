"""Dead copies require both the native stack ABI and a register-use proof."""
import unittest

from a_reloads import fold_stack_call_saves


class StackCallSaveTests(unittest.TestCase):
    source = ('#line 3 "unit.c"\n'
              'extern void sink(unsigned char x, unsigned char y) nonbanked;\n'
              'void caller(void) nonbanked { sink(1, 2); }\n')
    returning = source.replace('void sink', 'unsigned char sink').replace(
        'void caller', 'unsigned char caller').replace('{ sink', '{ return sink')
    header = '.globl _sink\n___caller_start:\n_caller:\npush bc\n'
    push = 'push af\ninc sp\n'
    call = '; genCall\ncall _sink\n'
    footer = 'lda sp,2(sp)\n003$:\npop bc\nret\n___caller_end:\n'
    pair = 'ld d,h\nld e,l\n'
    loop = (header + '001$:\nlda hl,4(sp)\nld (hl+),a\n' + pair
            + 'ld a,(hl)\nadd a,#0xFF\nld b,a\nlda hl,7(sp)\nld a,(hl)\n'
            'cp b\njp nz,002$\nld a,#0x01\njr 004$\n002$:\nxor a,a\n004$:\n'
            'or a,a\njp z,003$\n' + push + 'inc hl\nld a,(hl)\n' + push + call
            + 'lda sp,2(sp)\njp 001$\n003$:\npop bc\nret\n___caller_end:\n')
    wrapper = (header + 'ldh a,(_input+0)\nld c,a\n' + push * 2
               + call + 'ld c,e\n' + footer)

    def test_void_loop_all_paths_and_original_loads(self):
        expected = self.loop.replace(self.pair, '')
        self.assertEqual(fold_stack_call_saves(self.loop, self.source), expected)
        self.assertEqual(fold_stack_call_saves(expected, self.source), expected)

    def test_either_half_live_on_any_path_or_unknown_effect_keeps_pair(self):
        for at in ('001$:', 'jp nz,002$', '002$:', '004$:', 'lda sp,2(sp)', '003$:'):
            for op in ('ld a,d', 'ld (hl),e', 'push de', 'ld a,(de)', 'add hl,de',
                       'ld e,a', 'inc d', 'pop de', 'call _other', 'jp (hl)',
                       'jp nc,009$', 'jr 2$', '2$:', '_other:', 'ret', '.db 0', 'unknown'):
                with self.subTest(at=at, op=op):
                    changed = self.loop.replace(at, at + '\n' + op)
                    self.assertEqual(fold_stack_call_saves(changed, self.source), changed)
        for pair in ('ld e,l\n', 'ld d,h\n', 'ld d,h\n005$:\nld e,l\n', 'ld d,h\nld e,a\n'):
            changed = self.loop.replace(self.pair, pair)
            self.assertEqual(fold_stack_call_saves(changed, self.source), changed)
        for source in (self.source.replace('void caller', 'unsigned char caller'),
                       self.source.replace('void sink', 'unsigned char sink')):
            self.assertEqual(fold_stack_call_saves(self.loop, source), self.loop)

    def test_byte_result_kills_only_the_same_saved_register(self):
        for reg in 'bc':
            for n in (1, 2, 4):
                args = ', '.join(f'unsigned char p{i}' for i in range(n))
                source = self.returning.replace('unsigned char x, unsigned char y', args)
                source = source.replace('1, 2', ', '.join(map(str, range(n))))
                asm = self.wrapper.replace('ld c,', f'ld {reg},').replace(
                    self.push * 2, self.push * n).replace('2(sp)', f'{n}(sp)')
                expected = asm.replace(f'ld {reg},a\n', '')
                self.assertEqual(fold_stack_call_saves(asm, source), expected)
                self.assertEqual(fold_stack_call_saves(expected, source), expected)
        for result in ('ld b,e', 'ld c,d', 'ld a,c', 'ld c,(hl)', 'push bc', 'ld e,c'):
            asm = self.wrapper.replace('ld c,e', result)
            self.assertEqual(fold_stack_call_saves(asm, self.returning), asm)

    def test_no_crossing_labels_uses_or_calls_in_argument_sequence(self):
        block = 'ld c,a\n' + self.push * 2 + self.call + 'ld c,e\n'
        lines = block.splitlines(True)
        for pos in range(1, len(lines)):
            for gap in ('005$:', 'jp nz,003$', 'call _sink', 'ld c,b', 'ld a,c',
                        'push bc', 'ld (bc),a', 'inc sp', 'ret', '.db 1', 'unknown'):
                with self.subTest(pos=pos, gap=gap):
                    changed = ''.join(lines[:pos] + [gap + '\n'] + lines[pos:])
                    asm = self.wrapper.replace(block, changed)
                    self.assertEqual(fold_stack_call_saves(asm, self.returning), asm)

    def test_require_unambiguous_external_stack_call_and_function_bounds(self):
        for asm, source in ((self.loop, self.source), (self.wrapper, self.returning)):
            for before, after in (
                    ('extern ', ''), ('nonbanked;', 'banked;'), ('nonbanked {', '{'),
                    ('unsigned char x', 'unsigned int x'), (', unsigned char y', ''),
                    ('sink(', 'other('), ('{ ', '{ _asm nop _endasm; '),
                    ('extern ', '#pragma callee_saves sink\nextern '),
                    ('extern ', 'extern void sink(unsigned char x) nonbanked;\nextern ')):
                with self.subTest(before=before, after=after):
                    other = source.replace(before, after)
                    self.assertEqual(fold_stack_call_saves(asm, other), asm)
            for before, after in (
                    ('.globl _sink', ''), ('_caller:', '_other:'), ('___caller_start:', ''),
                    ('___caller_end:', ''), ('___caller_end:', '___caller_end:\n_sink:'),
                    ('.globl _sink', '.globl _sink\n_sink = 0'),
                    ('; genCall', '; genPcall'), ('call _sink', 'call _other'),
                    ('call _sink', 'call nz,_sink'), ('call _sink', 'call banked_call'),
                    ('push af', 'push hl'), ('inc sp', 'dec sp'), ('lda sp,2(sp)', 'lda sp,3(sp)'),
                    ('ret\n', 'reti\n')):
                with self.subTest(before=before, after=after):
                    changed = asm.replace(before, after)
                    self.assertEqual(fold_stack_call_saves(changed, source), changed)
