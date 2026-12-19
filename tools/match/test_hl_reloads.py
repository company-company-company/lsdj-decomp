import re
import unittest

from hl_reloads import fold_conditional_hl_reloads


def execute_comparison(source, value):
    """Small LR35902 model for the load/compare/branch/store rule's test case."""
    code = [re.sub(r'\s+', ' ', line.split(';', 1)[0].strip())
            for line in source.splitlines() if line.split(';', 1)[0].strip()]
    labels = {line[:-1]: index for index, line in enumerate(code) if line.endswith(':')}
    memory = {'#_Instrument + 0': value}
    accumulator, hl, pc = 0, None, 0
    zero = subtract = half = carry = False
    for _ in range(30):
        line = code[pc]
        if line == 'ret':
            return accumulator, hl, (zero, subtract, half, carry), memory
        if line.startswith('ld hl,'):
            hl = line[6:]
        elif line == 'ld a,(hl)':
            accumulator = memory[hl]
        elif line.startswith('cp a,#'):
            operand = int(line[6:], 0)
            zero, subtract = accumulator == operand, True
            half, carry = (accumulator & 15) < (operand & 15), accumulator < operand
        elif line.startswith('jp '):
            condition, target = line[3:].split(',')
            if {'z': zero, 'nz': not zero, 'c': carry, 'nc': not carry}[condition]:
                pc = labels[target]
                continue
        elif line == 'inc (hl)':
            value = memory[hl]
            memory[hl] = (value + 1) & 255
            zero, subtract, half = memory[hl] == 0, False, (value & 15) == 15
        elif not line.endswith(':'):
            raise AssertionError('unsupported instruction: ' + line)
        pc += 1
    raise AssertionError('unexpected loop')


class HlReloadTests(unittest.TestCase):
    def test_self_or_and_register_compare_keep_both_reads(self):
        for test in ('or a,a', 'or a', 'cp c', 'cp a,c', 'cp a,h'):
            for address in ('#_field + 0', '#_byte', '#0xABCD'):
                load = f'ld hl,{address}\n'
                read = 'ld a,(hl)\n'
                prefix = load + read + test + '\njp z,001$\n'
                for use in (read, 'inc (hl)\n'):
                    source = prefix + load + use
                    self.assertEqual(fold_conditional_hl_reloads(source), prefix + use)

    def test_register_compare_with_unused_fallthrough_label(self):
        source = self.source().replace('cp a,#0x40', 'cp a,c')
        expected = source.replace('ld hl,#_Instrument + 0\ninc (hl)', 'inc (hl)')
        self.assertEqual(fold_conditional_hl_reloads(source), expected)
        for ref in ('jp 109$', 'call 00109$', '00109$:', '.dw 0109$'):
            self.assertEqual(fold_conditional_hl_reloads(source + ref), source + ref)

    def test_register_test_requires_fixed_address_and_direct_fallthrough(self):
        for test in ('or a,a', 'cp a,c'):
            source = self.source(label='').replace('cp a,#0x40', test)
            for change in ('#.', '#_value + .', '#001$ - .'):
                changed = source.replace('#_Instrument + 0', change)
                self.assertEqual(fold_conditional_hl_reloads(changed), changed)
            for op in ('00104$:', '_entry:', 'call _f', 'jp 002$', 'jr nz,002$',
                       'pop hl', 'ld l,a', 'inc hl', '.db 0', 'ret'):
                lines = source.splitlines(True)
                for i in range(1, 5):
                    changed = ''.join(lines[:i] + [op + '\n'] + lines[i:])
                    self.assertEqual(fold_conditional_hl_reloads(changed), changed)

    def source(self, condition='z', label='00109$:\n'):
        return ('ld hl,#_Instrument + 0\nld a,(hl) ; 2\ncp a,#0x40\n'
                f'jp {condition},00104$\n{label}ld hl,#_Instrument + 0\ninc (hl)\n')

    def test_each_condition_with_and_without_unused_label(self):
        for condition in ('z', 'nz', 'c', 'nc'):
            for label in ('00109$:\n', ''):
                source = self.source(condition, label)
                result = fold_conditional_hl_reloads(source)
                self.assertEqual(result.count('ld hl,'), 1)
                self.assertEqual(result, fold_conditional_hl_reloads(result))
                self.assertIn(f'jp {condition},00104$', result)
                # LD HL does not affect flags; the comparison and branch stay.
                self.assertIn('cp a,#0x40', result)

    def test_incoming_references_and_reused_labels_are_barriers(self):
        for extra in ('jp 00109$', 'call 00109$', '.dw 00109$',
                      'ld hl,#00109$', '00109$:'):
            source = self.source() + extra + '\n'
            self.assertEqual(fold_conditional_hl_reloads(source), source)

    def test_other_effects_are_barriers(self):
        for operation in ('inc hl', 'ld h,a', 'call _helper', 'ld (hl),a',
                          'jp 00109$', '.db 0'):
            source = self.source().replace('00109$:', operation + '\n00109$:')
            self.assertEqual(fold_conditional_hl_reloads(source), source)

    def test_different_address_is_not_folded(self):
        source = self.source().replace('00109$:\nld hl,#_Instrument',
                                       '00109$:\nld hl,#_Other')
        self.assertEqual(fold_conditional_hl_reloads(source), source)

    def test_nonlocal_label_is_a_barrier(self):
        source = self.source(label='_public:\n')
        self.assertEqual(fold_conditional_hl_reloads(source), source)

    def test_comments_do_not_introduce_references(self):
        source = self.source() + '; 00109$ is unused\n'
        self.assertEqual(fold_conditional_hl_reloads(source).count('ld hl,'), 1)

    def test_register_memory_and_flag_equivalence(self):
        for condition in ('z', 'nz', 'c', 'nc'):
            for comparison in (0, 1, 0x40, 0xff):
                source = self.source(condition).replace('#0x40', '#' + hex(comparison))
                source += '00104$:\nret\n'
                folded = fold_conditional_hl_reloads(source)
                self.assertEqual(folded.count('ld hl,'), 1)
                for value in range(256):
                    self.assertEqual(execute_comparison(source, value),
                                     execute_comparison(folded, value))


if __name__ == '__main__':
    unittest.main()
