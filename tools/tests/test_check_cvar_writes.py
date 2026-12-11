"""Tests for tools/check_cvar_writes.py: where the layer writes cvars, where their names come from, the lists.

Run from the repository root: python -m unittest discover -s tools/tests
"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import check_cvar_writes as cw  # noqa: E402
from check_scope import code_lines  # noqa: E402

SEQ = 'namespace s {\nconst std::vector<CvarExpectation> held{{"r_held", "0"}, {"r_shared", "1"}};\n}\n'
FORCED = '# comment\nr_forced | 1\nitem | not a cvar\n'


class Tree:
    """A repository with the two lists and the given source files."""

    def __init__(self, files):
        self.dir = tempfile.TemporaryDirectory()
        self.root = self.dir.name
        self.write('src/stereo_seq/seq_settings.cpp', SEQ)
        self.write('launcher/data/forced-cvars.txt', FORCED)
        for rel, text in files.items():
            self.write(rel, text)

    def write(self, rel, text):
        path = os.path.join(self.root, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'w', encoding='utf-8') as f:
            f.write(text)

    def check(self, sites=None, strays=None):
        return cw.check(self.root, sites or {}, strays or {})

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.dir.cleanup()


class WriteCallTests(unittest.TestCase):
    def test_book_writes_and_setter_calls_with_their_first_argument(self):
        lines = code_lines('using SetStringFn = void (*)(void*, const char*, bool);\n'
                           'SetStringFn g_set = nullptr;\n'
                           'void f() {\n'
                           '    cvar_book::write("r_a", obj, g_set, "1");\n'
                           '    g_set(g_cvars[i], v.c_str(), true);\n'
                           '    // g_set(commented, "0", true);\n'
                           '}\n')
        self.assertEqual(cw.write_calls(lines), [(4, 'cvar_book::write', '"r_a"'), (5, 'g_set', 'g_cvars[i]')])

    def test_a_wrapper_given_its_own_parameter_is_followed_to_its_callers(self):
        lines = code_lines('bool setCvar(std::string_view name, const char* value) {\n'
                           '    return cvar_book::write(name, cvarByName(name), g_setCvar, value);\n'
                           '}\n'
                           'void g() {\n'
                           '    setCvar("r_x", "0");\n'
                           '    setCvar(c.name, value.c_str());\n'
                           '}\n')
        self.assertEqual(cw.write_calls(lines), [(5, 'setCvar', '"r_x"'), (6, 'setCvar', 'c.name')])

    def test_the_first_argument_skips_nested_calls_and_strings(self):
        line = 'write(std::string(a, b), "x,y")'
        self.assertEqual(cw.first_argument(line, line.index('(')), 'std::string(a, b)')
        line = 'write("a,b", c)'
        self.assertEqual(cw.first_argument(line, line.index('(')), '"a,b"')


class CheckTests(unittest.TestCase):
    def test_literals_and_constants_on_the_lists_pass_others_are_findings(self):
        with Tree({'src/vkcore/w.cpp': 'constexpr std::string_view kOff = "r_off";\nvoid f() {\n'
                                       '    cvar_book::write("r_held", o, s, "0");\n'
                                       '    cvar_book::write("r_forced", o, s, "1");\n'
                                       '    cvar_book::write(kOff, o, s, "1");\n}\n'}) as t:
            findings, unnamed, stale_sites, stale_strays, known, writers = t.check()
        self.assertEqual(findings, [('r_off', 'src/vkcore/w.cpp:5')])
        self.assertEqual((unnamed, stale_sites, stale_strays, known), ([], [], [], {}))
        self.assertEqual(writers, ['src/vkcore/w.cpp'])

    def test_an_expression_needs_a_site_entry_and_its_sources_are_checked(self):
        files = {'src/vkcore/w.cpp': 'void f() {\n    cvar_book::write(h.name, o, s, "0");\n'
                                     '    Held h{"r_held_lit", "1"};\n    x.name = "r_assigned";\n}\n',
                 'src/feat/t.hpp': 'inline constexpr std::array<C, 2> kTable{{{"r_shared", "0"}, {"r_table", "1"}}};\n'
                                   'inline constexpr const char* kLater = "r_not_in_table";\n',
                 'launcher/data/extra.txt': 'r_data | 1\n'}
        with Tree(files) as t:
            findings, unnamed, *_ = t.check()
            self.assertEqual(findings, [])
            self.assertEqual(unnamed, [('src/vkcore/w.cpp', 2, 'cvar_book::write', 'h.name')])
            sites = {('src/vkcore/w.cpp', 'h.name'): ['seq', 'holds:src/vkcore/w', 'table:src/feat/t.hpp:kTable',
                                                      'data:launcher/data/extra.txt', 'knob:ETERNALVR_DEBUG_CVARS']}
            findings, unnamed, stale_sites, *_ = t.check(sites)
        self.assertEqual(unnamed, [])
        self.assertEqual(stale_sites, [])
        self.assertEqual(findings, [('r_assigned', 'src/vkcore/w.cpp'), ('r_held_lit', 'src/vkcore/w.cpp'),
                                    ('r_table', 'src/feat/t.hpp kTable')])

    def test_a_known_stray_is_reported_not_failed_and_stale_entries_fail(self):
        with Tree({'src/vkcore/w.cpp': 'void f() {\n    cvar_book::write("r_stray", o, s, "0");\n}\n'}) as t:
            findings, _, stale_sites, stale_strays, known, _ = t.check(
                {('src/vkcore/gone.cpp', 'h.name'): ['seq']}, {'r_stray': 'a fault', 'r_fixed': 'was a fault'})
        self.assertEqual(findings, [])
        self.assertEqual(known, {'r_stray': ['src/vkcore/w.cpp:2']})
        self.assertEqual(stale_sites, [('src/vkcore/gone.cpp', 'h.name')])
        self.assertEqual(stale_strays, ['r_fixed'])

    def test_a_site_whose_table_is_gone_is_stale(self):
        with Tree({'src/vkcore/w.cpp': 'void f() {\n    g_set(g_cvars[i], v, true);\n}\nSetStringFn g_set;\n'}) as t:
            _, unnamed, stale_sites, *_ = t.check({('src/vkcore/w.cpp', 'g_cvars[i]'): ['table:src/feat/t.hpp:kGone']})
        self.assertEqual(unnamed, [])
        self.assertEqual(stale_sites, [('src/vkcore/w.cpp', 'g_cvars[i]')])

    def test_the_lists(self):
        with Tree({}) as t:
            self.assertEqual(cw.data_names(os.path.join(t.root, 'launcher/data/forced-cvars.txt')), {'r_forced'})
            with open(os.path.join(t.root, 'src/stereo_seq/seq_settings.cpp'), encoding='utf-8') as f:
                self.assertEqual(cw.cvar_literals(f.read()), {'r_held', 'r_shared'})


class ConfigTests(unittest.TestCase):
    def test_site_and_stray_lines(self):
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, 'c.txt')
            with open(path, 'w', encoding='utf-8') as f:
                f.write('# c\nsite src/a.cpp g_cvars[i] <- table:src/b.hpp:kT seq: why\nstray r_x: a fault\n')
            sites, strays = cw.read_config(path)
            self.assertEqual(sites, {('src/a.cpp', 'g_cvars[i]'): ['table:src/b.hpp:kT', 'seq']})
            self.assertEqual(strays, {'r_x': 'a fault'})
            with open(path, 'w', encoding='utf-8') as f:
                f.write('site src/a.cpp h.name: no arrow\n')
            with self.assertRaises(ValueError):
                cw.read_config(path)


if __name__ == '__main__':
    unittest.main()
