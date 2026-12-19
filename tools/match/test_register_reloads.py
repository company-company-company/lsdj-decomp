import unittest

from a_reloads import (fold_cleanup_reloads, fold_dead_saves, fold_register_reloads,
                       fold_stack_forwards, fold_stack_index_reloads, fold_stack_updates)


BARRIERS = ('00102$:', '_entry::', 'other: nop', '.db 0', 'call _run',
            'jp nz,00102$', 'jp 00102$', 'jr z,00102$', 'ret', 'unknown')


class SelectiveReloadTests(unittest.TestCase):
    def test_assignment_staging_only(self):
        for reg in 'bcd':
            save = f'ld {reg},a\n'
            reload = f'ld a,{reg}\n'
            prefix = 'ld a,(hl)\n' + save
            for pair in ('bc', 'de', 'hl'):
                store = f'ld ({pair}),a\n'
                result = f'; result\nld e,{reg}\n'
                source = prefix + reload + 'push af\n' + reload + store + result
                expected = prefix + 'push af\n' + reload + store + result
                self.assertEqual(fold_register_reloads(source), expected.replace(reload, ''))
                for asm in (source, expected):
                    self.assertEqual(fold_register_reloads(asm, keep_assignment_copies=True),
                                     expected)
                for tail in (store, store + 'ld e,a\n', store + 'inc hl\n' + result,
                             'ld (hl),c\n' + result, 'ld (de),a\n_label:\n' + result):
                    self.assertEqual(fold_register_reloads(prefix + reload + tail,
                                                           keep_assignment_copies=True),
                                     prefix + tail)

    def test_assignment_mode_requires_proven_equality_for_deletion(self):
        for gap in BARRIERS + ('cpl', 'ld c,(hl)', 'pop bc', 'srl c', 'ld a,(de)'):
            source = f'ld c,a\n{gap}\nld a,c\nld (de),a\nld e,b\n'
            self.assertEqual(fold_register_reloads(source, keep_assignment_copies=True), source)

    def test_dead_save_across_complement(self):
        for reg, other in (('b', 'c'), ('c', 'b')):
            save = f'ld {reg},a\n'
            prefix = 'add a,a\n'
            body = '; invert\n\tcpl\n'
            for kill in (save, 'pop bc\n', f'ld {reg},(hl)\n'):
                self.assertEqual(fold_dead_saves(prefix + save + body + kill),
                                 prefix + body + kill)
            for tail in ('', f'ld {other},a\n'):
                source = save + body + tail
                self.assertEqual(fold_dead_saves(source), source)
            for gap in BARRIERS + ('push bc', 'ld a,(bc)', f'ld e,{reg}', 'cpl a'):
                for middle in (body + gap + '\n', gap + '\n' + body):
                    source = save + middle + save
                    self.assertEqual(fold_dead_saves(source), source)

    def test_register_staging_and_arithmetic_in_one_block(self):
        for reg in 'bcde':
            copy = f'ld {reg},a\n'
            reload = f'ld a,{reg}\n'
            for pair in ('bc', 'de', 'hl'):
                load = f'ld a,({pair})\n' + copy + '; argument\n'
                store = f'ld ({pair}),a\n'
                negate = 'xor a,a\nlda hl,2(sp)\nld a,#0x00\nsbc a,(hl)\n' + copy
                source = load + reload + 'push af\n' + negate + reload + 'push af\n' + reload + store
                folded = negate.replace('ld a,#0x00\n', '')
                expected = load + reload + 'push af\n' + folded + 'push af\n' + reload + store
                self.assertEqual(fold_register_reloads(source, keep_transfer_copies=True), expected)
                self.assertEqual(fold_register_reloads(source), expected.replace(reload, ''))

    def test_no_register_proof_across_barriers(self):
        for gap in BARRIERS + ('ld c,(hl)', 'ld a,(bc)', 'inc c', 'pop af', 'srl a', 'pop bc'):
            source = f'ld c,a\n{gap}\nld a,c\npush af\n'
            self.assertEqual(fold_register_reloads(source, keep_transfer_copies=True), source)

    def test_keep_only_accumulator_rereads_before_immediate_compare(self):
        spill = 'lda hl,13(sp)\nld (hl),a\n'
        read = 'ld a,(hl)\n'
        for test in ('cp a,#0x03', 'cp #0xFF'):
            prefix = spill + read + '; test\n' + test + '\n'
            for use in ('push af', 'cp a,c', 'cp a,(hl)', 'or a,a'):
                source = prefix + spill + read + use
                self.assertEqual(fold_stack_forwards(source, keep_compare_reads=True),
                                 prefix + spill + use)
                self.assertEqual(fold_stack_forwards(source), source.replace(read, ''))

    def test_guarded_reload_of_surviving_spill(self):
        for reg in 'bcde':
            for jump in ('jp nz,001$', 'jp z, 002$'):
                prefix = f'lda hl,3(sp)\nld (hl),{reg}\nadd sp,#1\nlda sp,2(sp)\n'
                branch = jump + '\n; fallthrough\n'
                tail = 'push af\n001$:\nld a,(hl)\n002$:\n'
                source = prefix + 'xor a,a\nor a,(hl)\n' + branch + 'ld a,(hl)\n' + tail
                copy = f'\tld\ta,{reg}\n'
                expected = prefix + copy + f'\tor\ta,{reg}\n' + branch + copy + tail
                self.assertEqual(fold_stack_forwards(source), expected)
                self.assertEqual(fold_stack_forwards(expected), expected)
                discarded = source.replace('3(sp)', '2(sp)')
                self.assertEqual(fold_stack_forwards(discarded), discarded)

    def test_guarded_reload_requires_uninterrupted_fallthrough(self):
        ops = ['lda hl,3(sp)', 'ld (hl),e', 'lda sp,3(sp)', 'xor a,a',
               'or a,(hl)', 'jp z,001$', 'ld a,(hl)']
        for pos in range(1, len(ops)):
            clobbers = ('inc hl', 'ld e,a', 'inc (hl)') if pos > 1 else ()
            for gap in BARRIERS + clobbers + ('pop de', 'inc sp'):
                source = '\n'.join(ops[:pos] + [gap] + ops[pos:])
                self.assertTrue(fold_stack_forwards(source).endswith('ld a,(hl)'), source)
        for jump in ('jp 001$', 'jr z,001$', 'jp c,001$', 'jp z,_other', 'ret z'):
            source = '\n'.join(ops[:-2] + [jump, ops[-1]])
            self.assertTrue(fold_stack_forwards(source).endswith('ld a,(hl)'), source)


class SelectiveStackTests(unittest.TestCase):
    def test_cleanup_keeps_immediate_reads_and_destination(self):
        immediate = 'lda hl,0(sp)\nld (hl),a\nld a,(hl)\n'
        for step in ('lda sp,3(sp)', 'add sp,3', 'add sp,#1\nadd sp,2'):
            for dst in 'ac':
                prefix = immediate + f'lda hl,3(sp)\nld (hl),e\n{step}\n; keep\n'
                source = prefix + f'ld {dst},(hl)\n'
                expected = prefix + f'\tld\t{dst},e\n'
                self.assertEqual(fold_cleanup_reloads(source), expected)
                self.assertEqual(fold_cleanup_reloads(expected), expected)
                discarded = source.replace('hl,3(sp)', 'hl,2(sp)')
                self.assertEqual(fold_cleanup_reloads(discarded), discarded)

    def test_cleanup_across_nibble_extraction(self):
        prefix = 'lda hl,5(sp)\nld (hl),e\nlda sp,3(sp)\n'
        body = 'rl a\n' * 4 + 'and a,#0xF0\nld c,a\n'
        read = 'ld a,(hl)\n'
        for first in (read, 'ld a,e\n'):
            self.assertEqual(fold_cleanup_reloads(prefix + first + body + read),
                             prefix + first.replace(read, '\tld\ta,e\n') + body + '\tld\ta,e\n')
        for holder in 'ac':
            source = prefix.replace('(hl),e', '(hl),' + holder) + body + 'ld b,(hl)\n'
            self.assertEqual(fold_cleanup_reloads(source), source)

    def test_cleanup_requires_live_slot_and_holder(self):
        prefix = 'lda hl,127(sp)\nld (hl),e\n'
        for gap in ('', 'add sp,0', 'add sp,-1', 'add sp,#128', 'lda sp,01(sp)',
                    'add sp,126\nadd sp,2', 'add sp,3\nld e,a', 'add sp,3\npop de',
                    'add sp,3\nld de,#0x1234', 'add sp,3\ninc e'):
            source = prefix + gap + '\nld a,(hl)\n'
            self.assertEqual(fold_cleanup_reloads(source), source)

    def test_index_after_direct_and_stepped_spills(self):
        for setup in ('lda hl,2(sp)', 'lda hl,126(sp)\nadd a,(hl)\ninc hl'):
            for base in ('_table + 0', '_data', '0xC0fe'):
                prefix = f'{setup}\nld (hl),a\n; base\n\tld\tde,#{base}\n'
                tail = 'ld h,#0x00\nadd hl,de\n'
                source = prefix + 'ld l,(hl)\n' + tail
                self.assertEqual(fold_stack_index_reloads(source), prefix + '\tld\tl,a\n' + tail)
                for before, after in (('(hl),a', '(hl),e'), ('de,#', 'hl,#'),
                                      ('l,(hl)', 'a,(hl)'), ('de,#' + base, 'de,#. + 2')):
                    other = source.replace(before, after)
                    self.assertEqual(fold_stack_index_reloads(other), other)

    def test_no_unknown_address_or_intervening_effect(self):
        for fold, ops in (
                (fold_cleanup_reloads, ['ld (hl),e', 'add sp,1', 'ld c,(hl)']),
                (fold_stack_index_reloads, ['ld (hl),a', 'ld de,#_base', 'ld l,(hl)'])):
            for setup in ('ld hl,#_port', 'lda hl,-1(sp)', 'lda hl,01(sp)',
                          'lda hl,128(sp)', 'lda hl,127(sp)\ninc hl'):
                source = '\n'.join([setup] + ops)
                self.assertEqual(fold(source), source)
            for gap in BARRIERS + ('ld h,a', 'ld (de),a', 'pop hl', 'push af',
                                   'inc (hl)', 'ldh (_port+0),a', 'dec sp'):
                for pos in range(3):
                    source = '\n'.join(['lda hl,2(sp)'] + ops[:pos] + [gap] + ops[pos:])
                    self.assertEqual(fold(source), source, source)


class StackForwardTests(unittest.TestCase):
    def test_pointer_store_then_fresh_stack_spill(self):
        for pair in ('de', 'bc'):
            prefix = (f'lda hl,124(sp)\nld {pair[1]},(hl)\ninc hl\nld {pair[0]},(hl)\n'
                      f'ld a,#0xA7\nld ({pair}),a\ninc hl\ninc hl\nld a,(hl)\n'
                      + 'srl a\n' * 4 + 'ld (hl),a\n; argument\n')
            source = prefix + 'ld a,(hl)\npush af\n'
            expected = prefix + 'push af\n'
            self.assertEqual(fold_stack_forwards(source), expected)
            self.assertEqual(fold_stack_forwards(expected), expected)
            self.assertEqual(fold_stack_forwards(source.replace('124', '125')),
                             source.replace('124', '125'))
            for gap in BARRIERS + ('ld h,a', 'ld l,b', 'add hl,de', 'inc sp', 'push af'):
                other = source.replace('ld a,#', gap + '\nld a,#')
                self.assertEqual(fold_stack_forwards(other), other, gap)

    def test_indirect_store_can_alias_prior_spill(self):
        for pair in ('bc', 'de'):
            for gap in ('', 'ld a,#0x1F\n'):
                source = f'lda hl,3(sp)\nld (hl),c\n{gap}ld ({pair}),a\nld a,(hl)\n'
                self.assertEqual(fold_stack_forwards(source), source)

    def test_cleaned_spill_zero_test(self):
        for reg in 'bcde':
            for cleanup in ('lda sp,3(sp)', 'add sp,#3', 'add sp,2\nadd sp,1'):
                prefix = f'lda hl,3(sp)\nld (hl),{reg}\n{cleanup}\n'
                tail = 'dec hl\ndec hl\n'
                source = prefix + 'xor a,a\n; test\nor a,(hl)\n' + tail
                expected = prefix + f'\tld\ta,{reg}\n; test\n\tor\ta,{reg}\n' + tail
                self.assertEqual(fold_stack_forwards(source), expected)
                self.assertEqual(fold_stack_forwards(expected), expected)
                for offset in ('2', '-1', '128', '03'):
                    other = source.replace('hl,3(sp)', f'hl,{offset}(sp)')
                    self.assertEqual(fold_stack_forwards(other), other)

    def test_cleaned_test_requires_continuous_proof(self):
        ops = ['lda hl,4(sp)', 'ld (hl),e', 'add sp,3', 'xor a,a', 'or a,(hl)']
        for gap in range(1, len(ops)):
            clobbers = ('ld e,a', 'inc hl') if gap > 1 else ()
            for barrier in BARRIERS + clobbers + ('pop de', 'ld (de),a', 'ld h,b',
                                                  'push af', 'add sp,#128'):
                source = '\n'.join(ops[:gap] + [barrier] + ops[gap:])
                self.assertEqual(fold_stack_forwards(source), source, source)
        for step in ('ld (hl),b', 'ld (hl+),a', 'lda hl,0(sp)', 'inc e'):
            source = '\n'.join(ops[:3] + [step] + ops[3:])
            self.assertEqual(fold_stack_forwards(source), source)

    def test_fresh_store_after_pointer_steps_and_shifts(self):
        for body in ('ld a,(hl+)\ninc hl\n', 'rl a\n' * 4 + 'and a,#0x0F\n',
                     'srl a\n' * 4, 'ld a,(hl)\ninc hl\n'):
            prefix = 'lda hl,125(sp)\n' + body + 'ld (hl),a\n; keep\n'
            tail = 'push af\n'
            self.assertEqual(fold_stack_forwards(prefix + 'ld a,(hl)\n' + tail),
                             prefix + tail)

    def test_guarded_stack_walk_needs_a_fresh_store(self):
        guard = ('lda hl,4(sp)\nor a,(hl)\njp z,007$\ndec hl\nld a,(hl)\n'
                 'and a,#0x80\nld b,a\nor a,b\njp nz,008$\n')
        walk = ('inc hl\nld a,(hl)\nadd a,#0xFF\ndec hl\ndec hl\n'
                'ld (hl),a\nld a,(hl+)\ninc hl\n')
        store = 'ld (hl),a\n'
        reload = 'ld a,(hl)\n'
        tail = 'push af\n007$:\n008$:\nret\n'
        prefix = guard + walk + store
        self.assertEqual(fold_stack_forwards(prefix + reload + tail), prefix + tail)
        for gap in BARRIERS + ('pop hl', 'ld h,a', 'dec sp', 'add hl,de', 'inc (hl)'):
            source = guard + gap + '\n' + walk + store + reload + tail
            self.assertEqual(fold_stack_forwards(source), source, gap)
        for prefix in (guard + walk, guard.replace('4(sp)', '1(sp)') + walk + store,
                       'lda hl,0(sp)\n' + store + 'or a,b\njp z,007$\n',
                       guard + walk + store + 'add a,#0x01\n'):
            source = prefix + reload + tail
            self.assertEqual(fold_stack_forwards(source), source)

    def test_forward_only_surviving_slots(self):
        for cleanup in ('add sp,3', 'add sp,#3', 'lda sp,3(sp)', 'add sp,1\nadd sp,2'):
            prefix = f'lda hl,3(sp)\nld (hl),e\n{cleanup}\n'
            for dst in 'ac':
                source = prefix + f'ld {dst},(hl)\n'
                self.assertEqual(fold_stack_forwards(source), prefix + f'\tld\t{dst},e\n')
                discarded = source.replace('hl,3(sp)', 'hl,2(sp)')
                self.assertEqual(fold_stack_forwards(discarded), discarded)

    def test_boolean_spill(self):
        prefix = 'lda hl,0(sp)\nsbc a,(hl)\nld a,#0x00\nrla\ninc hl\nld (hl),a\n'
        test = 'xor a,a\nor a,(hl)\n'
        self.assertEqual(fold_stack_forwards(prefix + test), prefix + '\tor\ta,a\n')
        for gap in BARRIERS + ('inc hl', 'ld a,b', 'srl a', 'ld (de),a'):
            for source in (prefix + gap + '\n' + test,
                           prefix + test.replace('or a,(hl)', gap + '\nor a,(hl)')):
                self.assertEqual(fold_stack_forwards(source), source)
        other = prefix.replace('(hl),a', '(hl),e') + test
        self.assertEqual(fold_stack_forwards(other), other)

    def test_no_unproven_address_or_stale_value(self):
        for setup in ('ld hl,#_port', 'lda hl,-1(sp)', 'lda hl,01(sp)', 'lda hl,128(sp)',
                      'lda hl,127(sp)\ninc hl', 'lda hl,126(sp)\nld a,(hl+)\ninc hl'):
            source = setup + '\nld (hl),a\nld a,(hl)\n'
            self.assertEqual(fold_stack_forwards(source), source)
        for gap in BARRIERS + ('ld h,a', 'pop hl', 'add hl,de', 'ld (de),a',
                               'push af', 'ldh (_port+0),a', 'add sp,#255'):
            for pos in (1, 2):
                ops = ['lda hl,1(sp)', 'ld (hl),a', 'ld c,(hl)']
                ops.insert(pos, gap)
                source = '\n'.join(ops)
                self.assertEqual(fold_stack_forwards(source), source)
        for gap in ('rl a', 'rla', 'srl a', 'and a,#0xff', 'sbc a,(hl)', 'inc hl',
                    'ld a,(hl+)', 'ld a,#0x00', 'lda hl,0(sp)', 'inc (hl)'):
            source = f'lda hl,1(sp)\nld (hl),a\n{gap}\nld c,(hl)'
            self.assertEqual(fold_stack_forwards(source), source)


class StackUpdateTests(unittest.TestCase):
    signed_mask = ('lda hl,7(sp)\nld (hl),e\nlda sp,1(sp)\nld c,e\nld a,c\n'
                   'rla\nsbc a,a ; extend\nld b,a\nld a,c\nand a,#0xBF\n'
                   'ld c,a\nld b,#0x00\nld (hl),c\n')

    def test_forwarded_mask_discards_only_the_first_store(self):
        for cleanup in ('lda sp,1(sp)', 'add sp,#7', 'add sp,2'):
            for mask in ('BF', 'DF', '01'):
                asm = self.signed_mask.replace('lda sp,1(sp)', cleanup).replace('BF', mask)
                if mask == 'DF':
                    asm = asm.replace('ld b,a\n', '')
                raw = asm.replace('ld c,e', 'ld c,(hl)')
                self.assertEqual(fold_stack_updates(raw), raw)
                forwarded = fold_stack_forwards(raw)
                expected = forwarded.replace('ld (hl),e\n', '')
                self.assertEqual(fold_stack_updates(forwarded), expected)
                self.assertEqual(fold_stack_updates(expected), expected)

    def test_mask_requires_a_surviving_slot_and_unobserved_overwrite(self):
        for setup in ('ld hl,#_byte', 'lda hl,0(sp)', 'lda hl,-1(sp)',
                      'lda hl,128(sp)', 'lda hl,07(sp)'):
            asm = self.signed_mask.replace('lda hl,7(sp)', setup)
            self.assertEqual(fold_stack_updates(asm), asm)
        for end in ('', 'ld (de),a', 'ld (hl+),c', 'ld (hl),h'):
            asm = self.signed_mask.replace('ld (hl),c', end)
            self.assertEqual(fold_stack_updates(asm), asm)
        ops = self.signed_mask.splitlines(True)
        for i in range(1, len(ops)):
            # An immediate read before cleanup is itself forwardable.
            reads = ('ld a,(hl)', 'ld c,(hl)') if i > 2 else ()
            for gap in BARRIERS + reads + ('inc hl', 'ld h,b', 'ld l,#0x00', 'inc sp',
                                           'ld (de),a', 'push bc', 'pop hl', 'sbc a,(hl)',
                                           'ld (hl+),e'):
                asm = ''.join(ops[:i] + [gap + '\n'] + ops[i:])
                with self.subTest(i=i, gap=gap):
                    self.assertEqual(fold_stack_updates(asm), asm)

    def test_sign_extension_and_literal_invalidate_the_changed_holder(self):
        for reg, change in (('a', 'rla'), ('a', 'sbc a,a'), ('b', 'ld b,#0x00')):
            asm = f'lda hl,2(sp)\nld (hl),{reg}\n{change}\nld c,(hl)\n'
            self.assertEqual(fold_stack_updates(asm), asm)

    def test_prune_only_after_forwarding_both_reads(self):
        setup = 'lda hl,3(sp)\n'
        for reg in 'bde':
            spill = f'ld (hl),{reg}\n'
            for cleanup in ('add sp,#3\n', 'lda sp,2(sp)\n'):
                calc = 'ld a,(hl)\nrl a\nand a,#0xF0\nld c,a\nld a,(hl)\nor a,c\n'
                source = setup + spill + cleanup + calc + 'ld (hl),a\n'
                forwarded = fold_cleanup_reloads(source)
                expected = setup + cleanup + calc.replace('ld a,(hl)', f'\tld\ta,{reg}') + 'ld (hl),a\n'
                self.assertEqual(fold_stack_updates(forwarded), expected)
                self.assertEqual(fold_stack_updates(expected), expected)
                self.assertEqual(fold_stack_updates(source), source)

    def test_cleanup_store_needs_unobserved_overwrite(self):
        prefix = 'lda hl,3(sp)\nld (hl),e\nadd sp,3\nld a,e\n'
        self.assertEqual(fold_stack_updates(prefix), prefix)
        for gap in BARRIERS + ('ld a,(hl)', 'xor a,(hl)', 'ld (de),a', 'dec hl',
                               'inc hl', 'push bc', 'pop hl', 'ld l,a', 'ld (hl+),a'):
            source = prefix + gap + '\nld (hl),a\n'
            self.assertEqual(fold_stack_updates(source), source, source)
        for offset in ('2', '128', '-1', '03'):
            source = prefix.replace('3(sp)', offset + '(sp)') + 'ld (hl),a\n'
            self.assertEqual(fold_stack_updates(source), source)

    def test_rotate_then_store_result(self):
        setup = 'lda hl,5(sp)\nld (hl),e\nlda sp,3(sp)\nld a,e\n'
        calc = 'rl a\n' * 4 + 'and a,#0xF0\nld c,a\nld a,e\nor a,c\n'
        prefix = setup + calc + 'ld (hl),a\n'
        pruned = prefix.replace('ld (hl),e\n', '')
        self.assertEqual(fold_stack_updates(prefix + 'ld a,(hl)\npush af'), pruned + 'push af')
        for gap in ('rl a', 'rl (hl)', 'rl h', 'call _f', '001$:'):
            source = prefix + gap + '\nld a,(hl)\npush af'
            self.assertEqual(fold_stack_updates(source), source.replace(prefix, pruned))

    def test_adjacent_stack_updates(self):
        for body in ('ld a,(hl)\nadd a,a\nadd a,a\ndec hl\n',
                     'ld a,(hl)\nand a,#0x0f\ndec hl\ndec hl\n',
                     'ld a,(hl)\nor a,b\n'):
            prefix = 'lda hl,2(sp)\n' + body + 'ld (hl),a\nld b,c\nsrl b\n'
            for dst, result in [('a', ''), ('c', '\tld\tc,a\n')]:
                self.assertEqual(fold_stack_updates(prefix + f'ld {dst},(hl)\npush af'),
                                 prefix + result + 'push af')
            for op in BARRIERS + ('ld h,b', 'inc hl', 'ld (de),a', 'pop hl', 'or a,(hl)'):
                asm = prefix.replace(body, body + op + '\n') + 'ld a,(hl)\n'
                self.assertEqual(fold_stack_updates(asm), asm, asm)

    def test_cleanup_must_leave_the_lower_slot_live(self):
        tail = 'ld a,e\nand a,#0x0f\ndec hl\nld (hl),a\n'
        test = 'xor a,a\nor a,(hl)\n'
        for cleanup in ('lda sp,3(sp)', 'add sp,3', 'add sp,#3'):
            prefix = f'lda hl,4(sp)\nld (hl),e\n{cleanup}\n' + tail
            self.assertEqual(fold_stack_updates(prefix + test), prefix + '\tor\ta,a\n')
            for offset in (0, 2, 3, 128):
                asm = prefix.replace('4(sp)', f'{offset}(sp)') + test
                self.assertEqual(fold_stack_updates(asm), asm)
        for step in ('dec hl', 'add sp,1', 'lda sp,1(sp)'):
            prefix = f'lda hl,2(sp)\nld (hl),a\n{step}\n'
            for end in ('ld (hl),c', 'ld a,(hl)'):
                self.assertEqual(fold_stack_updates(prefix + end), prefix + end)

    def test_forward_private_byte_into_zero_test(self):
        prefix = 'lda hl,2(sp)\nld (hl),b\nxor a,(hl)\nld (hl),a\n'
        tail = 'xor a,a\n; test\nor a,(hl)\n'
        self.assertEqual(fold_stack_updates(prefix + tail), prefix + '; test\n\tor\ta,a\n')
        other = prefix.replace('ld (hl),a', 'ld (hl),c') + tail
        self.assertEqual(fold_stack_updates(other), other)
        for op in BARRIERS + ('inc hl', 'inc (hl)', 'srl a', 'ld a,e'):
            source = prefix + op + '\n' + tail
            self.assertEqual(fold_stack_updates(source), source)
        for op in BARRIERS + ('inc hl', 'inc (hl)', 'srl a', 'ld a,e'):
            source = prefix + 'xor a,a\n' + op + '\nor a,(hl)'
            self.assertEqual(fold_stack_updates(source), source)

    def test_overwritten_private_store(self):
        for offset in (0, 11, 127):
            for step in ('srl a', 'and a,#0xF0\nadd a,#0x88'):
                setup = f'lda hl,{offset}(sp)\n'
                tail = f'; keep\n{step}\nld (hl),a\njp c,00102$'
                self.assertEqual(fold_stack_updates(setup + 'ld (hl),a\n' + tail),
                                 setup + tail)

    def test_forward_store_preserving_flags(self):
        for middle, src, gap, dst in (
                ('ld a,(hl)\nand a,#0x07\n', 'a', '', 'a'),
                ('ld a,(hl)\nand a,c\n', 'a', '', 'a'),
                ('and a,#0x1F\n', 'a', '', 'c'),
                ('', 'b', '', 'a'),
                ('', 'a', 'ld b,c\nsrl b\n', 'a')):
            prefix = f'lda hl,2(sp)\n{middle}ld (hl),{src}\n{gap}'
            copy = '' if src == dst else f'\tld\t{dst},{src}\n'
            self.assertEqual(fold_stack_updates(prefix + f'ld {dst},(hl)\npush af'),
                             prefix + copy + 'push af')

    def test_require_known_private_slot(self):
        for setup in ('', 'ld hl,#_port', 'lda hl,-1(sp)', 'lda hl,128(sp)',
                      'lda hl,01(sp)', 'lda hl,1(sp)\ninc hl'):
            source = setup + '\nld (hl),a\nsrl a\nld (hl),a\nld b,(hl)'
            self.assertEqual(fold_stack_updates(source), source)

    def test_no_crossing_memory_or_control_flow(self):
        for op in BARRIERS + ('inc hl', 'ld l,a', 'add hl,de', 'ld (de),a',
                              'ld (hl+),a', 'inc (hl)', 'or a,(hl)', 'push af',
                              'pop de', 'add sp,1', 'lda hl,3(sp)', 'ldh (_port+0),a'):
            for end in ('ld (hl),a', 'ld c,(hl)'):
                source = f'lda hl,1(sp)\nld (hl),a\n{op}\n{end}'
                self.assertEqual(fold_stack_updates(source), source, source)

    def test_no_stale_holder_or_lost_read(self):
        for op in ('ld a,c', 'srl a', 'and a,c', 'and a,#0x01', 'add a,#0x80', 'xor a,#0xFF', 'or a,b'):
            source = f'lda hl,0(sp)\nld (hl),a\n{op}\nld c,(hl)\nld (hl),b'
            self.assertEqual(fold_stack_updates(source), source)


class DeadAccumulatorTests(unittest.TestCase):
    literal = 'ld a,#0x03\n'
    read = 'ldh a,(_input+0)\n'
    extend = 'rla\nsbc a,a\n'

    def test_literal_before_hram_read_keeps_read_and_carry(self):
        tail = '; input\n' + self.read + 'sbc a,a\n'
        self.assertEqual(fold_dead_saves(self.literal + tail), tail)
        for op in ('ldh (_input+0),a', 'ld a,(hl)', 'adc a,c', 'push af'):
            source = self.literal + op + '\n'
            self.assertEqual(fold_dead_saves(source), source)
        for op in ('ld a,(hl)', 'ldh a,(_other+0)', 'xor a,a'):
            source = op + '\n' + self.read
            self.assertEqual(fold_dead_saves(source), source)

    def test_sign_extension_requires_both_a_and_flag_overwrites(self):
        for reg in 'bcdehl':
            tail = f'ld a,#0xFF\n; mask\nxor a,{reg}\npush af\n'
            self.assertEqual(fold_dead_saves(self.extend + tail), tail)
        for tail in ('', 'xor a,b', 'ld a,b\nxor a,c', self.literal,
                     self.literal + 'adc a,b', self.literal + 'sbc a,b',
                     self.literal + 'inc a', self.literal + 'push af'):
            source = self.extend + tail
            self.assertEqual(fold_dead_saves(source), source)

    def test_no_crossing_barriers_or_uses(self):
        for source in (self.literal + self.read, self.extend + self.literal + 'xor a,b\n'):
            ops = source.splitlines(True)
            for gap in range(1, len(ops)):
                for op in BARRIERS + ('push af', 'ld (de),a', 'inc a', 'scf'):
                    asm = ''.join(ops[:gap] + [op + '\n'] + ops[gap:])
                    self.assertEqual(fold_dead_saves(asm), asm, asm)


class RegisterReloadTests(unittest.TestCase):
    def test_only_the_unread_half_of_bc_is_dead(self):
        for saved, other in (('b', 'c'), ('c', 'b')):
            save = f'ld {saved},a\n'
            body = (f'and a,#0x1F\nld (hl),a\nld {other},a\nsrl {other}\n'
                    f'lda hl,1(sp)\nld e,(hl)\ninc hl\nld d,(hl)\nld l,{other}\n'
                    'ld h,#0x00\nadd hl,de\nld a,l\nld d,h\nlda hl,1(sp)\n'
                    f'ld (hl+),a\nld (hl),d\ndec hl\nld {other},(hl)\ninc hl\n')
            kill = f'ld {saved},(hl)\npush bc\n'
            self.assertEqual(fold_dead_saves(save + body + kill), body + kill)
            self.assertEqual(fold_dead_saves(save + body), save + body)
            for gap in BARRIERS + ('push bc', 'ldh a,(c)', 'add hl,bc', f'srl {saved}',
                                   f'ld l,{saved}', f'ld a,{saved}', f'ld {other},{saved}'):
                source = save + body + gap + '\n' + kill
                self.assertEqual(fold_dead_saves(source), source, gap)

    def test_dead_save_across_de_read_and_immediate_io(self):
        for reg in 'bc':
            save = f'ld {reg},a\n'
            body = ('lda hl,2(sp)\nld (hl),e\nld a,(de)\nldh (_port+0),a\n'
                    'ldh a,(_other+0)\n')
            kill = f'ld {reg},a\n'
            self.assertEqual(fold_dead_saves(save + body + kill), body + kill)
            self.assertEqual(fold_dead_saves(save + body), save + body)
            for gap in BARRIERS + ('ldh (c),a', 'ldh a,(c)', 'ld a,(bc)', 'push bc',
                                   f'ld a,{reg}', f'ld (hl),{reg}'):
                source = save + body + gap + '\n' + kill
                self.assertEqual(fold_dead_saves(source), source)

    def test_shift_invalidates_only_its_operand(self):
        prefix = 'ld b,a\n' + 'srl c\n' * 4 + 'ld hl,#_table + 0\npush hl\n'
        self.assertEqual(fold_register_reloads(prefix + 'ld a,b\npush af'), prefix + 'push af')
        for op in BARRIERS + ('srl b', 'srl a', 'pop bc', 'ld a,(hl)'):
            source = prefix + op + '\nld a,b'
            self.assertEqual(fold_register_reloads(source), source)

    def test_dead_saves_across_bc_independent_steps(self):
        for body in ('rl a\n' * 4, 'push af\ninc sp\n',
                     'dec hl\ndec hl\nld e,(hl)\ninc hl\nld d,(hl)\nld (de),a\n',
                     'inc (hl)\nld de,#_table + 0\nld hl,#0x1234\n'):
            for reg in 'bc':
                prefix = f'ld {reg},a\n'
                kill = f'ld {reg},(hl)'
                self.assertEqual(fold_dead_saves(prefix + body + kill), body + kill)
                for use in BARRIERS + ('push bc', 'add hl,bc', f'rl {reg}', f'ld d,{reg}'):
                    source = prefix + body + use + '\n' + kill
                    self.assertEqual(fold_dead_saves(source), source, source)
                self.assertEqual(fold_dead_saves(prefix + body), prefix + body)

    def test_repeated_literals(self):
        for load, middle in (
                ('ld a,#0x01', 'push af\ninc sp\npush bc'),
                ('ld a,#0x01', 'lda hl,2(sp)\nld e,(hl+)\nld d,(hl)'),
                ('ld b,#0x00', 'ld (hl),#0x00\nld c,(hl)'),
                ('ld a,#0x00', 'ldh (_port+0),a\nld (hl),#0x02')):
            prefix = f'{load}\n{middle}\n'
            self.assertEqual(fold_register_reloads(prefix + load + '\nret'), prefix + 'ret')
        source = 'xor a,a\nldh (_port+0),a\nld a,#0\nxor a,a\n'
        self.assertEqual(fold_register_reloads(source), source.replace('ld a,#0\n', ''))

    def test_copy_chains_preserve_writes_and_pushes(self):
        for prefix, reload in (
                ('ld c,a\nld b,c\n', 'ld a,b'),
                ('ld a,c\nldh (_first+0),a\nldh (_second+0),a\n', 'ld a,c'),
                ('ld a,e\npush af\ninc sp\n', 'ld a,e'),
                ('ld c,a\ninc hl\nld (hl),c\ndec hl\n', 'ld a,c'),
                ('ld a,b\nld c,a\nld b,(hl)\n', 'ld a,c')):
            self.assertEqual(fold_register_reloads(prefix + reload + '\npush af'),
                             prefix + 'push af')

    def test_no_stale_values(self):
        for op in BARRIERS + ('pop af', 'pop bc', 'ld bc,#0x0000', 'ld c,(hl+)',
                              'ld a,(hl)', 'ld c,b', 'ld a,#0x01', 'ldh a,(_port+0)',
                              'xor a,a', 'rl c', 'inc a', 'dec bc'):
            source = f'ld a,c\n{op}\nld a,c\n'
            self.assertEqual(fold_register_reloads(source), source, op)
        for op in BARRIERS + ('ld b,(hl)', 'ld b,#0x01', 'ld b,c', 'pop bc', 'srl b'):
            source = f'ld b,#0x00\n{op}\nld b,#0x00\n'
            self.assertEqual(fold_register_reloads(source), source, op)

    def test_no_read_elision_or_expression_reuse(self):
        for op in ('ld a,(hl)', 'ld b,(hl+)', 'ldh a,(_port+0)', 'ld a,#<.',
                   'ld c,#<_symbol', 'ld a,#0x01+1'):
            source = (op + '\n') * 2
            self.assertEqual(fold_register_reloads(source), source)

    def test_dead_save_through_literal_pointer_setup(self):
        body = ('lda sp,2(sp)\nld d,#0x00\nld hl,#0x1234\nadd hl,de\n'
                'ld a,l\nld d,h\nlda hl,1(sp)\nld (hl+),a\nld (hl),d\n')
        for reg in 'bc':
            save, kill = f'ld {reg},e\n', f'ld {reg},(hl)\n'
            self.assertEqual(fold_dead_saves(save + body + kill), body + kill)
            for op in BARRIERS + ('push bc', f'xor a,{reg}', f'ld (hl),{reg}'):
                source = save + body + op + '\n' + kill
                self.assertEqual(fold_dead_saves(source), source)

    def test_forward_store_only_when_copy_dies(self):
        for reg, other in ('bc', 'cb'):
            save, store = f'ld {reg},a\n', f'ld (hl),{reg}\n'
            literal = f'ld {reg},#0x00\n'
            self.assertEqual(fold_dead_saves(save + store + literal),
                             '\tld\t(hl),a\n' + literal)
            kill = f'ld {other},(hl)\ninc hl\nld {reg},(hl)\n'
            body = f'ld a,#0xFF\nxor a,{reg}\n'
            source = save + f'ld {other},#0x00\n' + body + save + '; keep\n' + store + kill
            expected = save + body + '; keep\n\tld\t(hl),a\n' + kill
            self.assertEqual(fold_dead_saves(source), expected)
            self.assertEqual(fold_dead_saves(expected), expected)
            for tail in ('', f'ld {other},(hl)\n', 'push bc\npop bc\n',
                         f'ld e,{reg}\npop bc\n', store + kill):
                source = save + store + tail
                self.assertEqual(fold_dead_saves(source), source)
            for op in BARRIERS + ('inc a', 'ld a,(de)', 'pop af', f'inc {reg}'):
                source = save + op + '\n' + store + kill
                self.assertEqual(fold_dead_saves(source), source)
            for op in BARRIERS + ('ld a,(bc)', 'add hl,bc', f'xor a,{reg}'):
                source = save + store + op + '\n' + kill
                self.assertEqual(fold_dead_saves(source), source)

    def test_dead_saves(self):
        for reg in 'bc':
            for tail in (f'and a,#0x03\nld {reg},a\n',
                         f'ld (hl),a\ninc hl\nadd hl,de\nld {reg},(hl)\n',
                         'pop hl\nsub a,(hl)\npush hl\npop bc\n',
                         'dec a\nld bc,#0x1234\n'):
                source = f'\tld\t{reg},a ; save\n; keep\n' + tail
                self.assertEqual(fold_dead_saves(source), '; keep\n' + tail)

    def test_dead_save_through_pointer_setup_and_spill(self):
        body = ('ld (de),a\ndec hl\ninc (hl)\nld de,#_base + 0\nld l,(hl)\n'
                'ld h,#0x00\nadd hl,de\nld a,l\nld d,h\nld hl,#_ptr\n'
                'ld (hl+),a\nld (hl),d\nlda hl,2(sp)\nld (hl),e\n')
        for reg in 'bc':
            save = f'ld {reg},a\n'
            kill = f'ld {reg},(hl)\n'
            self.assertEqual(fold_dead_saves(save + body + kill), body + kill)
            self.assertEqual(fold_dead_saves(save + body), save + body)
            for op in BARRIERS + ('push bc', 'add hl,bc', 'ld (bc),a', f'ld l,{reg}',
                                  f'ld (hl),{reg}', f'ld d,{reg}', f'ld {reg},{reg}'):
                source = save + body + op + '\n' + kill
                self.assertEqual(fold_dead_saves(source), source)

    def test_dead_register_and_literal_saves_across_cleanup(self):
        for reg in 'bc':
            for value in ('e', 'd', '#0x00', '#0xAF'):
                save = f'ld {reg},{value}\n'
                for cleanup in ('lda sp,2(sp)', 'add sp,#3', 'add sp,1'):
                    body = cleanup + '\nlda hl,4(sp)\nld e,(hl)\n'
                    kill = f'ld {reg},(hl)\n'
                    self.assertEqual(fold_dead_saves(save + body + kill), body + kill)
                    self.assertEqual(fold_dead_saves(save + body), save + body)
                    for op in BARRIERS + ('push bc', 'ld a,(bc)', 'add hl,bc',
                                          f'ld a,{reg}', f'ld (hl),{reg}', f'inc {reg}',
                                          f'ld {reg},{reg}', 'call _callee'):
                        source = save + body + op + '\n' + kill
                        self.assertEqual(fold_dead_saves(source), source, source)
            for value in ('(hl)', '(hl+)', '(bc)', '#<_symbol'):
                source = f'ld {reg},{value}\nlda sp,2(sp)\npop bc\n'
                self.assertEqual(fold_dead_saves(source), source)

    def test_live_or_unproven_saves(self):
        for reg in 'bc':
            for op in BARRIERS + ('push bc', 'add hl,bc', 'ld (bc),a', 'inc bc',
                                  'ld a,(bc)', f'ld (hl),{reg}\nld a,{reg}', f'ld e,{reg}',
                                  f'sub a,{reg}', f'ld {reg},{reg}', f'bit 0,{reg}'):
                source = f'ld {reg},a\n{op}\nld {reg},#0x00\n'
                self.assertEqual(fold_dead_saves(source), source, op)
        for source in ('ld c,a\nld b,(hl)\n', 'ld b,a\nand a,#0x01\n',
                       'ld c,(hl)\nld c,a\n', 'ld b,a\nld c,b\npop bc\n'):
            self.assertEqual(fold_dead_saves(source), source)

    def test_copy_removal_exposes_dead_save(self):
        source = 'ld c,a\nld b,#0x00\nld a,c\nor a,#0x01\nld c,a\n'
        self.assertEqual(fold_dead_saves(source), source)
        self.assertEqual(fold_dead_saves(fold_register_reloads(source)),
                         'ld b,#0x00\nor a,#0x01\nld c,a\n')
