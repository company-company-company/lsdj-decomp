"""Execute the actual native peephole bodies, including flags and stack writes."""
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parent


def rules(filename):
    return re.findall(r'replace\s*\{(.*?)\}\s*by\s*\{(.*?)\}',
                      (ROOT / filename).read_text(), re.S)


def execute(source, initial, memory):
    r, mem = dict(initial), dict(memory)
    for line in source.strip().splitlines():
        op = line.strip()
        if not op:
            continue
        if op.startswith('lda '):
            match = re.fullmatch(r'lda (hl|sp),(\d+)\(sp\)', op)
            target, amount = match.group(1), int(match.group(2))
            sp = r['sp']
            r['f'] = (0x20 if (sp & 15) + amount > 15 else 0)
            r['f'] |= 0x10 if (sp & 255) + amount > 255 else 0
            r[target] = (sp + amount) & 65535
        elif op.startswith('ldh '):
            match = re.fullmatch(r'ldh \((\d+)\),a', op)
            if not match:
                raise AssertionError('unmodeled instruction: ' + op)
            mem[0xff00 | (int(match.group(1)) & 255)] = r['a']
        elif op.startswith('ld '):
            dest, src = op[3:].split(',')
            value = (mem.get(r['hl'], 0) if src == '(hl)' else
                     int(src[1:].removesuffix(' + 0'), 0) if src.startswith('#') else r[src])
            if dest == '(hl)':
                mem[r['hl']] = value
            elif dest == '(de)':
                mem[r['de']] = value
            elif dest == 'bc':
                r['b'], r['c'] = (value >> 8) & 255, value & 255
            elif dest == 'l':
                r['hl'] = (r['hl'] & 0xff00) | value
            else:
                r[dest] = value
        elif op in ('or a,c', 'or a,b', 'or a,a', 'or a,(hl)'):
            r['a'] |= mem.get(r['hl'], 0) if op == 'or a,(hl)' else r[op[-1]]
            r['f'] = 0 if r['a'] else 0x80
        elif op == 'xor a,a':
            r['a'], r['f'] = 0, 0x80
        elif op == 'and a,#0x3F':
            r['a'] &= 0x3f
            r['f'] = 0x20 | (0x80 if r['a'] == 0 else 0)
        elif op == 'and a,#0x80':
            r['a'] &= 0x80
            r['f'] = 0x20 | (0x80 if r['a'] == 0 else 0)
        elif op in ('add a,#0x40', 'add a,#0x18'):
            a = r['a']
            amount = int(op.split('#')[1], 0)
            r['a'] = (a + amount) & 255
            r['f'] = (0x80 if r['a'] == 0 else 0) | (0x10 if a + amount > 255 else 0)
            r['f'] |= 0x20 if (a & 15) + (amount & 15) > 15 else 0
        elif op in ('sub a,c', 'sub a,(hl)'):
            a = r['a']
            c = mem.get(r['hl'], 0) if op == 'sub a,(hl)' else r['c']
            r['a'] = (a - c) & 255
            r['f'] = 0x40 | (0x80 if r['a'] == 0 else 0)
            r['f'] |= 0x20 if (a & 15) < (c & 15) else 0
            r['f'] |= 0x10 if a < c else 0
        elif op in ('sbc a,c', 'sbc a,b'):
            a, c, carry = r['a'], r[op[-1]], bool(r['f'] & 0x10)
            r['a'] = (a - c - carry) & 255
            r['f'] = 0x40 | (0x80 if r['a'] == 0 else 0)
            r['f'] |= 0x20 if (a & 15) < (c & 15) + carry else 0
            r['f'] |= 0x10 if a < c + carry else 0
        elif op in ('push af', 'push bc'):
            mem[(r['sp'] - 1) & 65535] = r[op[-2]]
            mem[(r['sp'] - 2) & 65535] = r[op[-1]]
            r['sp'] = (r['sp'] - 2) & 65535
        elif op == 'inc hl':
            r['hl'] = (r['hl'] + 1) & 65535
        elif op == 'inc sp':
            r['sp'] = (r['sp'] + 1) & 65535
        else:
            raise AssertionError('unmodeled instruction: ' + op)
    return r, mem


class SpeedPeepholeTests(unittest.TestCase):
    def test_stack_boolean(self):
        (before, after), = rules('stack_test.peep')
        for value in range(256):
            for flags in range(0, 256, 16):
                state = self.state()
                state.update(sp=0xdffe, a=value, f=flags)
                memory = {0xdffe: value ^ 255}
                self.assertEqual(execute(before, state, memory), execute(after, state, memory))

    def test_stack_boolean_requires_adjacent_literal_instructions(self):
        (before, _), = rules('stack_test.peep')
        # Pin the native matcher to literal operands, with no wildcard
        # for arbitrary addresses, other registers or intervening code.
        self.assertEqual(before.strip().splitlines(),
                         ['lda hl,0(sp)', 'ld (hl),a', 'xor a,a', 'or a,(hl)'])

    def test_stack_cursor_byte_forwarding(self):
        before, after = rules('screen.peep')[8]
        for value in range(256):
            for flags in range(0, 256, 16):
                for sp in (0xc000, 0xc00f, 0xc0ff, 0xdffe):
                    state = self.state()
                    state.update(sp=sp, c=value, f=flags)
                    memory = {sp: value ^ 0xff}
                    self.assertEqual(execute(before, state, memory),
                                     execute(after, state, memory))

    def test_stack_or_return_forwarding(self):
        before, after = rules('screen.peep')[7]
        for value in range(256):
            for operand in range(256):
                for sp in (0xc000, 0xc00f, 0xc0ff, 0xdffe):
                    state = self.state()
                    state.update(sp=sp, c=operand)
                    memory = {sp + 1: value}
                    self.assertEqual(execute(before, state, memory),
                                     execute(after, state, memory))

    def test_subtraction_dead_intermediate_copy(self):
        before, after = rules('highlight.peep')[-1]
        before, after = before.replace('%1', '0xc99b'), after.replace('%1', '0xc99b')
        for value in range(256):
            for operand in range(256):
                for flags in range(0, 256, 16):
                    state = self.state()
                    state.update(a=value, c=value ^ 0xff, f=flags)
                    memory = {0xc99b: operand}
                    self.assertEqual(execute(before, state, memory),
                                     execute(after, state, memory))

    def test_implicit_compare_copy_forwarding(self):
        before, after = rules('highlight.peep')[0]
        before_prefix, before_compare = before.split('cp ', 1)
        after_prefix, after_compare = after.split('cp ', 1)
        self.assertEqual(before_compare, after_compare)
        # Prove identical complete machine state before the identical CP;
        # its operand and all subsequent control flow therefore see equal inputs.
        for value in range(256):
            for flags in range(0, 256, 16):
                state = self.state()
                state.update(a=value, c=value ^ 0xff, f=flags)
                self.compare((before_prefix, after_prefix), state)

    def test_cursor_coordinate_intermediate_copies(self):
        for pair in rules('cursor_math.peep'):
            for value in range(256):
                for flags in range(0, 256, 16):
                    state = self.state()
                    state.update(a=value, b=value ^ 0xff, c=value ^ 0x55, f=flags)
                    self.compare(pair, state)

    def test_bookmark_local_stack_forwarding(self):
        for before, after in rules('bookmark_stack.peep'):
            before = before.replace('; 2', '')
            for value in range(256):
                for sp in (0xc000, 0xc00d, 0xc0fe, 0xdff0):
                    for flags in range(0, 256, 16):
                        state = self.state()
                        state.update(a=value, e=value ^ 0xff, sp=sp, f=flags)
                        memory = {sp + 2: 0x91, sp + 5: 0x72}
                        self.assertEqual(execute(before, state, memory),
                                         execute(after, state, memory))

    def test_local_byte_forwarded_into_pointer_low(self):
        before, after = rules('screen.peep')[6]
        for value in range(256):
            for sp in (0xc000, 0xc0ff, 0xc1fe, 0xcffd):
                for base in (0, 0x40f4, sp, 0xffff):
                    state = self.state()
                    state.update(a=value, sp=sp)
                    self.assertEqual(execute(before.replace('%1', str(base)), state, {}),
                                     execute(after.replace('%1', str(base)), state, {}))

    def test_constant_forwarding_across_hardware_write(self):
        before, after = rules('hardware_literals.peep')[0]
        for value in range(256):
            for port in range(256):
                args = {'%1': str(value), '%2': '(' + str(port) + ')'}
                source, target = before, after
                for name, replacement in args.items():
                    source, target = source.replace(name, replacement), target.replace(name, replacement)
                self.assertEqual(execute(source, self.state(), {}),
                                 execute(target, self.state(), {}))

    def test_saved_return_across_unsigned_compare(self):
        before, after = rules('return_byte.peep')[3]
        # There is no entry label between the compare and copy. The taken
        # branch skips the copy in both forms; check the stronger case where
        # the fallthrough copy executes for every possible threshold/byte.
        before = before.replace('jp c,%2', '').replace('; 2', '')
        after = after.replace('jp c,%2', '').replace('; 2', '')
        for threshold in range(256):
            for value in range(256):
                state = self.state()
                state['e'] = value
                self.assertEqual(execute(before.replace('%1', str(threshold)), state, {}),
                                 execute(after.replace('%1', str(threshold)), state, {}))

    def test_stack_byte_forwarded_across_same_byte_store(self):
        before, after = rules('screen.peep')[4]
        for value in range(256):
            for sp in (0xc000, 0xc00d, 0xc0fe, 0xcffd):
                for dest in (sp + 4, sp + 5, 0xc935):
                    for flags in range(0, 256, 16):
                        state = self.state()
                        state.update(sp=sp, de=dest, f=flags)
                        memory = {(sp + 4) & 65535: value}
                        self.assertEqual(execute(before, state, memory),
                                         execute(after, state, memory))

    def test_relocated_word_literal(self):
        before, after = rules('word_literals.peep')[0]
        for value in range(65536):
            source = before.replace('#<%1', '#' + str(value & 255))
            source = source.replace('#>%1', '#' + str(value >> 8))
            target = after.replace('#%1', '#' + str(value))
            self.assertEqual(execute(source, self.state(), {}),
                             execute(target, self.state(), {}))

    def test_screen_stack_return_and_or_forwarding(self):
        pairs = rules('screen.peep')[1:3] + rules('screen.peep')[5:6]
        self.assertEqual(len(pairs), 3)
        for before, after in pairs:
            for value in range(256):
                for sp in (0xc000, 0xc00d, 0xc0fe, 0xcffd):
                    for flags in range(0, 256, 16):
                        state = self.state()
                        state.update(a=value, e=value ^ 0xa5, sp=sp, f=flags)
                        self.assertEqual(execute(before, state, {}),
                                         execute(after, state, {}))

    def test_screen_repeated_or(self):
        before, after = rules('screen.peep')[3]
        for a in range(256):
            for value in range(256):
                state = self.state()
                state['a'] = a
                memory = {state['hl']: value}
                self.assertEqual(execute(before, state, memory),
                                 execute(after, state, memory))

    def state(self):
        return dict(a=19, b=37, c=53, e=71, hl=0x1234, sp=0xcffd, f=0xf0)

    def compare(self, pair, state, memory=None):
        self.assertEqual(execute(pair[0], state, memory or {}),
                         execute(pair[1], state, memory or {}))

    def test_equal_or_operands(self):
        for pair in rules('field_values.peep')[1:]:
            for value in range(256):
                state = self.state()
                state.update(a=value, c=255 - value)
                self.compare(pair, state)

    def test_literal_across_pointer_push(self):
        pair = rules('hardware_literals.peep')[1]
        for value in range(256):
            code = [op.replace('%1', str(value)).replace('%2', '(141)')
                    .replace('%3', '#0x34').replace('%4', '#0x12') for op in pair]
            self.compare(code, self.state())

    def test_stack_argument_forwarding_all_byte_pairs(self):
        pair, _ = rules('speed_mode.peep')
        for value in range(256):
            for mask in range(256):
                state = self.state()
                state['c'] = mask
                self.compare(pair, state, {(state['sp'] + 4) & 65535: value})

    def test_return_forwarding_stack_edges_and_flags(self):
        _, pair = rules('speed_mode.peep')
        for sp in (0, 1, 14, 15, 254, 255, 0xcfff, 65535):
            for value in range(256):
                for flags in range(0, 256, 16):
                    state = self.state()
                    state.update(sp=sp, e=value, f=flags)
                    self.compare(pair, state)

    def test_negation_all_accumulator_and_operand_values(self):
        pair, _ = rules('signed_byte.peep')
        for a in range(256):
            for c in range(256):
                state = self.state()
                state.update(a=a, c=c)
                self.compare(pair, state)

    def test_push_copy_all_values_and_flags(self):
        _, pair = rules('signed_byte.peep')
        for value in range(256):
            for flags in range(0, 256, 16):
                state = self.state()
                state.update(a=value, f=flags)
                self.compare(pair, state)

    def test_duplicate_stack_constants_all_values_and_flags(self):
        pair, = rules('stack_literals.peep')
        for value in range(256):
            expanded = tuple(body.replace('%1', str(value)) for body in pair)
            for sp in (0, 1, 255, 0xcfff, 65535):
                for flags in range(0, 256, 16):
                    state = self.state()
                    state.update(sp=sp, f=flags)
                    self.compare(expanded, state)

    def test_kit_stack_forwarding(self):
        for pair in rules('kit_controls.peep')[:2]:
            for offset in (0, 1, 127):
                expanded = tuple(body.replace('%1', str(offset)) for body in pair)
                for value in range(256):
                    for sp in (0, 255, 65535):
                        state = self.state()
                        state.update(b=value, c=value, sp=sp)
                        self.compare(expanded, state)

    def test_kit_push_copies(self):
        for pair in rules('kit_controls.peep')[2:4] + rules('nibble_controls.peep')[2:]:
            for value in range(256):
                for flags in range(0, 256, 16):
                    state = self.state()
                    state.update(a=value, f=flags)
                    self.compare(pair, state)

    def test_kit_loop_test_fallthrough(self):
        before, after = rules('kit_controls.peep')[4]
        prefix = 'ld a,c\ncp #0x02\njp nc,%1\n'
        self.assertTrue(before.strip().startswith(prefix))
        self.assertTrue(after.strip().startswith(prefix))
        # For C >= 2 the identical branch exits before either changed tail.
        # For C < 2, CP leaves A == C and both OR tails set identical flags.
        for value in (0, 1):
            for flags in range(0, 256, 16):
                state = self.state()
                state.update(a=value, c=value, f=flags)
                self.compare((before.strip()[len(prefix):],
                              after.strip()[len(prefix):]), state)

    def test_length_subtract_mask_all_byte_pairs(self):
        pair = rules('length_controls.peep')[0]
        for a in range(256):
            for c in range(256):
                state = self.state()
                state.update(a=a, c=c)
                self.compare(pair, state)

    def test_length_reload_removal(self):
        for condition, pair in zip(('z', 'nz'), rules('length_controls.peep')[1:3]):
            prefix = f'ld a,c\nbit 6,a\njp {condition},%1'
            self.assertEqual(pair[0].strip(), prefix + '\nld a,c')
            self.assertEqual(pair[1].strip(), prefix)
            # BIT and JP cannot change A or C. Only the fallthrough loses a copy.
            for c in range(256):
                for flags in range(0, 256, 16):
                    state = self.state()
                    state.update(a=c, c=c, f=flags)
                    self.compare(('ld a,c', ''), state)

    def test_length_comparison_copy_and_push(self):
        for before, after in rules('length_controls.peep')[3:5]:
            self.assertTrue(before.strip().endswith('cp a,%1'))
            self.assertTrue(after.strip().endswith('cp a,%1'))
            pair = tuple(body.strip().rsplit('\n', 1)[0].replace(' ; 2', '')
                         for body in (before, after))
            for value in range(256):
                state = self.state()
                state['a'] = value
                self.compare(pair, state)
        for value in range(256):
            for flags in range(0, 256, 16):
                state = self.state()
                state.update(a=value, f=flags)
                self.compare(rules('length_controls.peep')[5], state)

    def test_length_enable_mask_add_and_comparison(self):
        for value in range(256):
            for flags in range(0, 256, 16):
                state = self.state()
                state.update(a=value, f=flags)
                self.compare(rules('length_controls.peep')[6], state)
        before, after = rules('length_controls.peep')[7]
        self.assertTrue(before.strip().endswith('cp #0x30'))
        self.assertTrue(after.strip().endswith('cp #0x30'))
        pair = tuple(body.strip().rsplit('\n', 1)[0] for body in (before, after))
        for value in range(256):
            state = self.state()
            state['a'] = value
            self.compare(pair, state)

    def test_local_word_return_reload(self):
        pair = tuple(body.replace('%1:', '') for body in rules('return_byte.peep')[0])
        for value in range(256):
            for sp in (0, 255, 65535):
                for flags in range(0, 256, 16):
                    state = self.state()
                    state.update(e=value, hl=sp, sp=sp, f=flags)
                    self.compare(pair, state)

    def test_two_and_three_byte_return_cleanup(self):
        for pair in rules('return_byte.peep')[1:3]:
            for value in range(256):
                for sp in (0, 14, 15, 254, 255, 65535):
                    for flags in range(0, 256, 16):
                        state = self.state()
                        state.update(e=value, sp=sp, f=flags)
                        self.compare(pair, state)


if __name__ == '__main__':
    unittest.main()
