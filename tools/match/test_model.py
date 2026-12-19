"""The compiler model: one pipeline, no per-function choices."""
import inspect
import json
from collections import defaultdict
from pathlib import Path
import unittest

import match_function
import model
import verify_manifest

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = json.loads((ROOT / 'tools/match/functions.json').read_text())


def upstream_names(source):
    """Vendored upstream C, and our 9.4.2 edits of it, use upstream's names."""
    return source.startswith('vendor/') or Path(source).name.startswith('v942_')


class ModelTests(unittest.TestCase):
    def test_pipeline_takes_no_function_specific_argument(self):
        self.assertEqual(list(inspect.signature(model.optimise).parameters), ['asm', 'stock'])
        self.assertEqual(list(inspect.signature(match_function.compile_listing).parameters),
                         ['c_path', 'func', 'capture_dir'])

    def test_trim_keeps_only_the_named_function(self):
        asm = '\n'.join(['\t.area _CODE', '___A_start:', '_A:', '\tret', '___A_end:',
                         '___B_start:', '_B:', '\tnop', '\tret', '___B_end:', ''])
        trimmed = model.trim_to_function(asm, 'B')
        self.assertNotIn('_A:', trimmed)
        self.assertIn('___B_start:', trimmed)
        self.assertIn('\tnop', trimmed)

    def test_allocator_directives_come_only_from_source_comments(self):
        source = '/* lsdj-alloc(Foo): BUSYC=1-17 SPILLAT=iTemp0:28\n */\nvoid Foo(void) {}'
        self.assertEqual(model.alloc_directives(source), 'Foo:BUSYC=1-17 Foo:SPILLAT=iTemp0:28')
        self.assertEqual(model.alloc_directives('void Foo(void) {}'), '')

    def test_redundant_accumulator_reload_is_removed(self):
        lines = ['\tld\ta,c', '\tld\t(hl),a', '\tld\ta,c', '\tinc\ta', '\tret']
        result = model.optimise('\n'.join(lines) + '\n')
        self.assertEqual(result.count('ld\ta,c'), 1)

    def test_model_is_deterministic(self):
        asm = '\n'.join(['\tld\ta,c', '\tld\t(hl),a', '\tld\ta,c', '\tret', ''])
        self.assertEqual(model.optimise(asm), model.optimise(asm))


class CompilerTests(unittest.TestCase):
    @unittest.skipUnless((match_function.NATIVE_GBDK / 'bin/sdcc').is_file(), 'compiler not built')
    def test_negative_literals_survive_a_64_bit_host(self):
        # The 2000-era source converts a negative double straight to unsigned,
        # which gave 0 on arm64: `s < -16` compiled as `s < 0`.
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / 'neg.c'
            source.write_text('extern int g;\nvoid Neg(int s) { if (s == -16) g = -2; }\n')
            asm, _, _ = match_function.compile_listing(source, 'Neg')
        self.assertIn('#0xF0', asm)
        self.assertIn('#0xFE', asm)


class InventoryTests(unittest.TestCase):
    def test_entries_carry_no_options(self):
        for entry in MANIFEST:
            self.assertLessEqual(set(entry), verify_manifest.KEYS, entry['function'])

    def test_sources_exist(self):
        for entry in MANIFEST:
            self.assertTrue((ROOT / entry['source']).is_file(), entry['source'])

    def test_a_symbol_has_one_address_within_each_naming_family(self):
        # Our own sources and the vendored upstream sources name things
        # independently; within each family a name means one address.
        for vendored in (False, True):
            seen = defaultdict(set)
            for entry in MANIFEST:
                if upstream_names(entry['source']) == vendored:
                    for name, address in entry.get('symbols', {}).items():
                        seen[name].add(int(str(address), 0))
            conflicts = {name: sorted(values) for name, values in seen.items() if len(values) > 1}
            self.assertEqual(conflicts, {})

    def test_only_source_comments_steer_the_allocator(self):
        steered = set()
        for source in {entry['source'] for entry in MANIFEST}:
            text = (ROOT / source).read_text(errors='replace')
            steered.update(name for name, _ in model.ALLOC_MARK.findall(text))
        used = steered & {entry['function'] for entry in MANIFEST}
        self.assertLessEqual(len(used), 6, sorted(used))


if __name__ == '__main__':
    unittest.main()
