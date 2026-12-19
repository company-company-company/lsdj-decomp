import re
import unittest

from branch_patterns import fold_conditional_trampolines, fold_unsigned_word_limits
from test_speed_peepholes import rules


def branch_result(source, zero, carry):
    """Execute the test's branch-only control flow and return its chosen byte."""
    code = [re.sub(r'\s+', ' ', line.split(';', 1)[0].strip())
            for line in source.splitlines() if line.split(';', 1)[0].strip()]
    labels = {line[:-1]: i for i, line in enumerate(code) if line.endswith(':')}
    conditions = {'z': zero, 'nz': not zero, 'c': carry, 'nc': not carry}
    pc, result = 0, None
    for _ in range(30):
        line = code[pc]
        if line == 'ret':
            return result
        if line.startswith('ld a,#'):
            result = int(line[6:])
        elif line.startswith(('jp ', 'jr ')):
            operands = line[3:].split(',')
            if len(operands) == 1 or conditions[operands[0]]:
                pc = labels[operands[-1]]
                continue
        pc += 1
    raise AssertionError('unexpected loop')


class UnsignedWordLimitTests(unittest.TestCase):
    register = 'xor a,a\nld a,#0x01\nsbc a,c ; 2\nld a,#0x00\nsbc a,b\n'
    memory = ('xor a,a\nld a,#0xF0\nld hl,#_word + 0\nsbc a,(hl)\n'
              'ld a,#0x7F\ninc hl\nsbc a,(hl)\n')
    fall = 'lda hl,3(sp)\nld a,(hl)\nld de,#0x1234\n'
    taken = 'ld de,#_next\nxor a,a\nld hl,#0x1234\n'
    tail = 'jp nc,001$\n' + fall + 'ret\n001$:\n' + taken + 'ret\n'
    symbols = {'word': 0xc000}

    def unchanged(self, source):
        self.assertEqual(fold_unsigned_word_limits(source, self.symbols), source)

    def test_carry_matches_bytewise_borrow(self):
        for limit in (0, 1, 0xff, 0x100, 0x7ff0, 0x8000, 0xfffe, 0xffff):
            lo, hi = limit & 255, limit >> 8
            for pair, condition in (('bc', 'c'), ('de', 'nc')):
                compare = (f'xor a,a\nld a,#0x{lo:02x}\nsbc a,{pair[1]} ; 2\n'
                           f'; high\nld a,#0x{hi:02X}\nsbc a,{pair[0]}\n')
                tail = self.tail.replace('jp nc', 'jp ' + condition).replace(
                    'ld de,#0x1234\n', '').replace('ld de,#_next\n', '')
                folded = fold_unsigned_word_limits(compare + tail, {})
                self.assertEqual(folded, f'; high\n\tld\thl,#0x{65535-limit:04X}\n'
                                 f'\tadd\thl,{pair}\n' + tail)
                self.unchanged(folded)
            addend = int(re.search(r'hl,#0x([0-9A-F]+)', folded)[1], 16)
            for word in range(65536):
                borrow = hi - (lo < (word & 255)) < (word >> 8)
                if borrow != (word + addend > 65535):
                    self.fail((limit, word))

    def test_fixed_word_keeps_both_reads_in_order(self):
        for symbols in (self.symbols, {'_word': 0xcffe}):
            folded = fold_unsigned_word_limits(self.memory + self.tail, symbols)
            self.assertEqual(folded, 'ld hl,#_word + 0\n\tld\te,(hl)\ninc hl\n'
                             '\tld\td,(hl)\n\tld\thl,#0x800F\n\tadd\thl,de\n' + self.tail)
            self.unchanged(folded)

    def test_requires_unambiguous_fixed_word(self):
        asm = self.memory + self.tail
        for symbols in ({}, {'word': 0xbfff}, {'word': 0xcfff}, {'word': 0xd000},
                        {'word': 0xff80}, {'word': 0xc000, '_word': 0xc001}):
            self.assertEqual(fold_unsigned_word_limits(asm, symbols), asm)
        for definition in ('_word:', '_word = 0xc000', '_word .equ 0xc000'):
            self.unchanged(definition + '\n' + asm)
        for old, new in (('+ 0', '+ 1'), ('inc hl', 'dec hl'), ('(hl)', '(hl+)'),
                         ('ld hl,#_word + 0', 'lda hl,3(sp)')):
            self.unchanged(asm.replace(old, new, 1))

    def test_requires_exact_subtraction_and_local_carry_edge(self):
        asm = self.register + self.tail
        for old, new in (('xor a,a', 'or a,a'), ('0x01', '0x101'), ('0x00', '<_sym'),
                         ('sbc a,c', 'sub a,c'), ('sbc a,b', 'sbc a,d'),
                         ('jp nc', 'jp z'), ('jp nc', 'jr nc'), ('001$:', '002$:'),
                         ('001$:', '001$: inc a'), ('001$', '_dest')):
            self.unchanged(asm.replace(old, new))
        for suffix in ('1$:\n', '_g:\n001$:\n'):
            self.unchanged(asm + suffix)
        for body in (self.register, self.memory):
            ops = body.splitlines(True)
            for i in range(1, len(ops) + 1):
                for gap in ('2$:', 'call _f', 'ld h,a', 'inc sp', 'scf', 'jp 1$', '.db 0'):
                    self.unchanged(''.join(ops[:i] + [gap + '\n'] + ops[i:]) + self.tail)
            for i in range(len(body)):
                self.unchanged(body[:i])

    def test_requires_full_overwrites_on_each_path(self):
        for path in (self.fall, self.taken):
            for body in (self.register, self.memory):
                asm = body + self.tail
                for use in ('ld a,(hl)', 'push hl', 'push af', 'ld b,a', 'jp z,42$',
                            'daa', 'call _f', 'jr 9$', '2$:', 'ret', 'unknown', '.db 0'):
                    self.unchanged(asm.replace(path, use + '\n' + path))
                for partial in ('ld hl,#0x1234\nld a,#0x00\n', 'xor a,a\n', 'lda hl,0(sp)\n'):
                    self.unchanged(asm.replace(path, partial + 'ld de,#0x0000\n'))
            for use in ('push de', 'ld b,e', 'ld a,(de)', 'inc d'):
                self.unchanged(self.memory + self.tail.replace(path, use + '\n' + path))
            self.unchanged(self.memory + self.tail.replace(path, 'xor a,a\nld hl,#_buf\n'))


class NativeMemoryLimitTests(unittest.TestCase):
    source = ('extern void fail(void) nonbanked;\n'
              'void check(unsigned int value) nonbanked { if (value > 42) fail(); }')
    header = '.globl _fail\n___check_start:\n_check:\n'
    test_op = ('; genCmpGt\nxor a,a\nld a,#0x2A\nlda hl,2(sp)\nsbc a,(hl)\n'
               'ld a,#0x00\ninc hl\nsbc a,(hl)\njp nc,001$\n')
    call = '; genCall\ncall _fail\n'
    tail = '001$:\nret\n___check_end:\n'
    asm = header + test_op + call + tail

    def fold(self, asm, source=source):
        return fold_unsigned_word_limits(asm, {'word': 0xc123}, source)

    def test_keep_order_and_condition(self):
        expected = (self.header + '; genCmpGt\nlda hl,2(sp)\n\tld\te,(hl)\ninc hl\n'
                    '\tld\td,(hl)\n\tld\thl,#0xFFD5\n\tadd\thl,de\njp nc,001$\n'
                    + self.call + self.tail)
        self.assertEqual(self.fold(self.asm), expected)
        self.assertEqual(self.fold(expected), expected)

    def test_reconstruct_cached_address(self):
        for operand in ('lda hl,2(sp)', 'ld hl,#_word + 0'):
            asm = self.asm.replace('lda hl,2(sp)', operand).replace(
                self.call, 'dec hl\nld a,(hl)\n')
            folded = self.fold(asm)
            self.assertIn('add\thl,de', folded)
            self.assertIn(operand + '\nld a,(hl)', folded.replace('\t', ' '))
            self.assertNotIn('dec hl', folded)

    def test_compare_from_high_byte_and_follow_branch_paths(self):
        prefix = 'lda hl,1(sp)\nld (hl),c\ninc hl\nld (hl),#0x00\n'
        compare = self.test_op.replace('lda hl,2(sp)', 'dec hl')
        switch = 'ld a,c\ncp a,#0x02\njp z,002$\n' + self.call + '002$:\n'
        asm = self.header + prefix + compare + switch + self.tail
        self.assertIn('dec hl\n\tld\te,(hl)', self.fold(asm))
        for variant in (asm.replace('002$:\n', '002$:\nld c,e\n'),
                        asm.replace('1(sp)', '127(sp)'),
                        asm.replace('ld (hl),c', 'inc hl')):
            self.assertEqual(self.fold(variant), variant)

    def test_forward_only_live_private_spill(self):
        store = 'lda hl,6(sp)\nld (hl),d\ndec hl\nld (hl),e\nlda sp,4(sp)\n'
        asm = (self.header + store + self.test_op.replace('lda hl,2(sp)\n', '')
               + 'dec hl\nld c,(hl)\n' + self.tail)
        folded = self.fold(asm)
        self.assertIn('inc hl\n\tld\td,(hl)', folded)
        self.assertIn('lda\thl,1(sp)', folded)
        self.assertNotIn('ld\te,(hl)', folded)
        self.assertEqual(self.fold(asm, 'volatile ' + self.source), asm)
        for variant in (asm.replace('4(sp)', '6(sp)'), asm.replace('(hl),e', '(hl),c')):
            self.assertEqual(self.fold(variant), variant)

    def test_reject_live_scratch_on_either_edge(self):
        for use in ('ld b,e', 'ld c,d', 'ld c,a', 'push hl', 'jp z,001$',
                    'ld a,#0x00\ndec a\njp c,001$', 'call _unknown', '.db 1'):
            for marker in (self.call, 'ret\n'):
                asm = self.asm.replace(marker, use + '\n' + marker)
                self.assertEqual(self.fold(asm), asm, use)

    def test_require_native_provenance_and_valid_word(self):
        for source in ('', self.source.replace('extern', 'static'), self.source + ' __asm;'):
            self.assertEqual(self.fold(self.asm, source), self.asm)
        for variant in ('lda hl,127(sp)', 'ld hl,#_unknown', 'dec hl'):
            asm = self.asm.replace('lda hl,2(sp)', variant)
            self.assertEqual(self.fold(asm), asm)
        for asm in (self.asm + '01$:\n', self.asm.replace('; genCmpGt', '; genCmpLt'),
                    self.asm.replace('inc hl', 'dec hl'), self.asm.replace('jp nc', 'jp nz')):
            self.assertEqual(self.fold(asm), asm)


class ByteLimitPathTests(unittest.TestCase):
    source = ('#line 3 "unit.c"\nextern void draw(unsigned char arg) nonbanked;\n'
              'unsigned char check(void) nonbanked { draw(7); return 1; }\n')
    header = '.globl _draw\n___check_start:\n_check:\npush bc\nlda sp,-5(sp)\n'
    exit = '008$:\nld e,#0x01\n009$:\nlda sp,5(sp)\npop bc\nret\n___check_end:\n'
    argument = ('ld a,#0x07\npush af\ninc sp\n; genCall\ncall _draw\n'
                'lda sp,1(sp)\nld hl,#_field + 0\n')
    register = (header + UnsignedWordLimitTests.register + 'jp c,008$\n'
                + argument + exit)
    early = 'ld e,#0x00\njp 009$\n'
    initialize = ('lda hl,4(sp)\nld (hl),#0x00\n005$:\nlda hl,4(sp)\nld a,(hl)\n'
                  'cp #0x10\njp nc,008$\ndec hl\ndec hl\nld (hl+),a\nld (hl),#0x00\n'
                  'ld hl,#_word + 0\nld e,(hl)\ninc hl\nld d,(hl)\n')
    memory = (header + UnsignedWordLimitTests.memory + 'jp nc,002$\n' + early
              + '002$:\n' + initialize + 'add hl,de\njp 005$\n' + exit)

    def fold(self, asm, source=source):
        return fold_unsigned_word_limits(asm, {'word': 0xc123}, source)

    def test_native_byte_argument_and_loop_reload(self):
        for asm, before, after in (
                (self.register, UnsignedWordLimitTests.register, '\tld\thl,#0xFFFE\n\tadd\thl,bc\n'),
                (self.memory, UnsignedWordLimitTests.memory, 'ld hl,#_word + 0\n\tld\te,(hl)\n'
                 'inc hl\n\tld\td,(hl)\n\tld\thl,#0x800F\n\tadd\thl,de\n')):
            for n in (5, 12, 127):
                variant = asm.replace('5(sp)', f'{n}(sp)').replace('008$', '0142$')
                expected = variant.replace(before, after)
                self.assertEqual(self.fold(variant), expected)
                self.assertEqual(self.fold(expected), expected)
                self.assertEqual(fold_unsigned_word_limits(variant, {}), variant)

    def test_requires_byte_abi_and_unique_closed_epilogue(self):
        for asm in (self.memory, self.register):
            for source in ('', self.source.replace('char check', 'int check'),
                           self.source.replace('check(void)', 'other(void)'),
                           self.source.replace('nonbanked {', 'banked {'),
                           self.source.replace('{', '{ _asm nop _endasm;'),
                           '#pragma callee_saves draw\n' + self.source):
                self.assertEqual(self.fold(asm, source), asm)
            for old, new in (
                    ('_check:', '_other:'), ('___check_start:', ''), ('___check_end:', ''),
                    ('push bc', 'push de'), ('-5(sp)', '-4(sp)'), ('sp,5(sp)', 'sp,4(sp)'),
                    ('pop bc', 'pop hl'), ('ret\n', 'reti\n'), ('ld e,#0x01', 'ld e,h'),
                    ('009$:', '9$:\n009$:'), ('008$:', '008$:\n8$:'),
                    ('009$:', 'ld a,d\n009$:'), ('pop bc', 'push af\npop bc')):
                changed = asm.replace(old, new)
                self.assertEqual(self.fold(changed), changed)

    def test_push_requires_a_verified_single_byte_call(self):
        for old, new in (
                ('extern ', ''), ('draw(', 'paint('), ('void draw', 'unsigned char draw'),
                ('char arg', 'int arg'), ('arg)', 'arg, unsigned char y)'),
                ('nonbanked;', 'banked;'), ('extern ', 'extern void draw(void);\nextern ')):
            self.assertEqual(self.fold(self.register, self.source.replace(old, new)), self.register)
        for old, new in (
                ('.globl _draw', ''), ('.globl _draw', '.globl _draw\n_draw = 1'),
                ('ld a,#0x07', 'ld a,h'), ('push af', 'push hl'), ('inc sp', 'dec sp'),
                ('; genCall', '; genPcall'), ('call _draw', 'call _unknown'),
                ('call _draw', 'call z,_draw'), ('lda sp,1(sp)', 'lda sp,2(sp)'),
                ('ld hl,#_field + 0', 'ld b,(hl)')):
            changed = self.register.replace(old, new)
            self.assertEqual(self.fold(changed), changed)

    def test_requires_full_reload_and_both_known_return_edges(self):
        for old, new in (
                ('jp 009$', 'jp 006$'), ('jp 009$', 'jp z,009$'), ('ld e,#0x00', 'ld e,d'),
                ('4(sp)', '128(sp)'), ('4(sp)', '-1(sp)'), ('005$:', '5$:\n005$:'),
                ('ld a,(hl)', 'ld a,e'), ('jp nc,008$', 'jp nc,007$'),
                ('ld e,(hl)', 'ld c,(hl)'), ('ld d,(hl)', 'ld b,(hl)'),
                ('ld (hl+),a', 'ld (hl+),d'), ('ld (hl),#0x00', 'ld (hl),a')):
            changed = self.memory.replace(old, new)
            self.assertEqual(self.fold(changed), changed)

    def test_no_unknown_intervening_effects(self):
        for asm, path in ((self.register, self.argument), (self.memory, self.early),
                          (self.memory, self.initialize)):
            steps = path.splitlines(True)
            for i in range(len(steps)):
                for gap in ('042$:', '_entry:', 'call _draw', 'jp 042$', 'jr nz,005$',
                            'push af', 'pop hl', 'ld a,d', 'ld b,e', 'adc a,l', '.db 0', 'ret'):
                    with self.subTest(path=path, i=i, gap=gap):
                        changed = asm.replace(path, ''.join(steps[:i] + [gap + '\n'] + steps[i:]))
                        self.assertEqual(self.fold(changed), changed)


class BranchPatternTests(unittest.TestCase):
    stack_low = 'ld a,(hl)\nlda hl,4(sp)\ncp (hl)\n'
    stack_high = 'lda hl,2(sp)\nld a,(hl)\nlda hl,5(sp)\ncp (hl)\n'

    def test_stack_word_comparison_keeps_both_flag_producers(self):
        direct = '\tjp\tnz,00103$\n'
        tail = self.source().split('jp 00103$\n')[1]
        for first in ('jp', 'jr'):
            for second in ('jp', 'jr'):
                for rhs in (0, 47, 126):
                    low = self.stack_low.replace('4(sp)', f'{rhs}(sp)')
                    high = '; high\n' + self.stack_high.replace('5(sp)', f'{rhs + 1}(sp)')
                    source = (low + first + ' nz,00101$\n' + high
                              + self.source().replace('jp nz', second + ' nz'))
                    expected = low + direct + high + direct + tail
                    for selective in (False, True):
                        folded = fold_conditional_trampolines(source, relative_skips_only=selective)
                        self.assertEqual(folded, expected)
                        self.assertEqual(fold_conditional_trampolines(folded), folded)

    def test_stack_word_requires_closed_pair(self):
        source = self.stack_low + 'jr nz,00101$\n' + self.stack_high + self.source()
        lines = source.splitlines(True)
        for pos in range(1, 9):
            for gap in ('other:', '00199$:', 'call _f', 'jr 00103$', 'ret', 'inc hl',
                        'ld (hl),a', 'pop af', 'push de', 'ld a,c', '.db 0'):
                changed = ''.join(lines[:pos] + [gap + '\n'] + lines[pos:])
                self.assertEqual(fold_conditional_trampolines(changed), changed)
        for old, new in (('5(sp)', '6(sp)'), ('2(sp)', '-1(sp)'), ('2(sp)', '128(sp)'),
                         ('2(sp)', '02(sp)'), ('jr nz', 'jr z'), ('jp nz', 'jp nc'),
                         ('jp 00103$', 'jp 101$'), ('jp 00103$', 'jp 102$')):
            changed = source.replace(old, new)
            self.assertEqual(fold_conditional_trampolines(changed), changed)
        for use in ('.dw 101$', 'call 00101$', 'jr c,00101$', '_other:\n101$:'):
            self.assertEqual(fold_conditional_trampolines(source + use), source + use)

    def test_relative_skip_mode_leaves_absolute_skip_intact(self):
        absolute = self.source().replace('jr 00102$', 'jp 00102$').replace('jp nz', 'jr nz')
        relative = self.source().replace('0010', '0020')
        mixed = absolute + relative
        selective = fold_conditional_trampolines(mixed, relative_skips_only=True)
        self.assertEqual(selective, absolute + fold_conditional_trampolines(relative))
        self.assertEqual(fold_conditional_trampolines(selective, relative_skips_only=True),
                         selective)
        self.assertNotIn('00101$', fold_conditional_trampolines(mixed))

    def word_source(self):
        return ('cp (hl)\njp nz,00101$\nld a,#>_symbol\ninc hl\ncp (hl)\n'
                + self.source())

    def test_shared_word_comparison(self):
        for first in ('jp', 'jr'):
            for second in ('jp', 'jr'):
                for high in ('ld a,#>_symbol\ninc hl\ncp (hl)',
                             'ld a,b\nor a,a', 'ld a,d\ncp a,#0x32'):
                    with self.subTest(first=first, second=second, high=high):
                        prefix = 'cp a,(hl)\n'
                        middle = '; high byte\n' + high + '\n'
                        source = (prefix + first + ' nz,00101$\n' + middle
                                  + self.source().replace('jp nz', second + ' nz'))
                        direct = '\tjp\tnz,00103$\n'
                        tail = source[source.index('00102$:'):]
                        folded = fold_conditional_trampolines(source)
                        self.assertEqual(folded, prefix + direct + middle + direct + tail)
                        self.assertEqual(fold_conditional_trampolines(folded), folded)

    def test_shared_edges_require_closed_comparison(self):
        for barrier in ('other:', '00199$:', 'call _helper', 'jp 00102$',
                        'jr c,00102$', 'ret', '.db 0', 'inc a', 'pop af',
                        'ld (hl),a', 'dec hl', 'unknown'):
            for position in range(1, 6):
                with self.subTest(barrier=barrier, position=position):
                    lines = self.word_source().splitlines(keepends=True)
                    lines.insert(position, barrier + '\n')
                    source = ''.join(lines)
                    self.assertEqual(fold_conditional_trampolines(source), source)

    def test_shared_edges_reject_other_users_and_unrelated_branches(self):
        pair = self.word_source()
        for extra in ('jp nz,00101$', 'call 00101$', '.dw 00101$', '.dw 101$',
                      'ld hl,#00101$', '_other:\n00101$:'):
            source = pair + extra + '\n'
            self.assertEqual(fold_conditional_trampolines(source), source)
        for source in (pair.replace('nz,', 'z,', 1), pair.replace('nz,', 'nc,'),
                       pair.replace('cp (hl)', 'inc b', 1), pair.replace('cp (hl)', 'nop'),
                       pair.replace('jp 00103$', 'jp 00101$'),
                       pair.replace('jp 00103$', 'jp 00102$')):
            self.assertEqual(fold_conditional_trampolines(source), source)

    def test_nibble_absolute_branch_rule(self):
        _, pair, _ = rules('nibble_controls.peep')
        self.assertEqual(tuple(body.strip() for body in pair),
                         ('jr nz,%1', 'jp nz,%1'))
        tail = '\nld a,#2\nret\n00101$:\nld a,#1\nret\n'
        for zero in (False, True):
            for carry in (False, True):
                before, after = (body.strip().replace('%1', '00101$') + tail
                                 for body in pair)
                self.assertEqual(branch_result(before, zero, carry),
                                 branch_result(after, zero, carry))

    def source(self, condition='nz'):
        return (f'jp {condition},00101$\njr 00102$\n00101$:\n'
                'jp 00103$\n00102$:\nld a,#2\nret\n'
                '00103$:\nld a,#1\nret\n')

    def test_all_conditions_and_flags(self):
        for condition in ('z', 'nz', 'c', 'nc'):
            source = self.source(condition)
            folded = fold_conditional_trampolines(source)
            self.assertNotIn('00101$', folded)
            self.assertEqual(fold_conditional_trampolines(folded), folded)
            for zero in (False, True):
                for carry in (False, True):
                    self.assertEqual(branch_result(source, zero, carry),
                                     branch_result(folded, zero, carry))

    def test_other_references_are_retained(self):
        for reference in ('jp 00101$', 'call 00101$', 'ld hl,#00101$',
                          '.dw 00101$', '00101$:'):
            source = self.source() + reference + '\n'
            self.assertEqual(fold_conditional_trampolines(source), source)

    def test_short_and_long_branch_forms(self):
        for conditional in ('jp', 'jr'):
            for skip in ('jp', 'jr'):
                for condition in ('z', 'nz', 'c', 'nc'):
                    source = self.source(condition).replace('jp ' + condition, conditional + ' ' + condition)
                    source = source.replace('jr 00102$', skip + ' 00102$')
                    folded = fold_conditional_trampolines(source)
                    self.assertNotIn('00101$', folded)
                    for zero in (False, True):
                        for carry in (False, True):
                            self.assertEqual(branch_result(source, zero, carry),
                                             branch_result(folded, zero, carry))

    def test_reused_local_labels_are_retained(self):
        source = '_first:\n' + self.source() + '_second:\n' + self.source()
        self.assertEqual(fold_conditional_trampolines(source), source)

    def test_intervening_effect_is_retained(self):
        for operation in ('inc a', 'call _helper', 'ld (de),a', '.db 0'):
            source = self.source().replace('jp 00103$', operation + '\njp 00103$')
            self.assertEqual(fold_conditional_trampolines(source), source)

    def test_self_loop_is_retained(self):
        source = self.source().replace('jp 00103$', 'jp 00101$')
        self.assertEqual(fold_conditional_trampolines(source), source)

    def test_comment_preservation(self):
        source = self.source().replace('jr 00102$', '; branch\njr 00102$ ; skip')
        folded = fold_conditional_trampolines(source)
        self.assertIn('; branch', folded)
        self.assertNotIn('00101$', folded)


if __name__ == '__main__':
    unittest.main()
