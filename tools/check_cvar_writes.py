#!/usr/bin/env python3
"""Check that the layer sets no cvar outside the lists kept as data (docs/ROADMAP.md M2, DECISIONS T-092).

The mod forces cvars from two lists: the launcher's command line (launcher/data/forced-cvars.txt) and the layer's
run-time holds (src/stereo_seq/seq_settings.cpp). This check finds every place in src/ where the layer writes a
cvar and fails on a cvar that is on neither list.

Where a cvar is written: a call of cvar_book::write, or a call through a variable of the engine's setter type
(`SetStringFn`, `cvar_book::SetStringFn`, `SetCvarFn`); and a call of a wrapper, a function whose own parameter
is the name or object one of those calls is given (taa_hooks.cpp's setCvar). The name at each call is
- a string literal, or a constant (`kName`, `ns::kName`) defined as one: checked directly;
- anything else (`h.name`, `c.object`, `g_cvars[i]`): named in tools/cvar_writes.txt with where its names come
  from, as `site <file> <expression> <- <source>...: <reason>`. A source is
  - `seq`: the run-time hold sets of src/stereo_seq (the list itself);
  - `data:<path>`: a launcher data file the names come from at run time (accepted as a list of its own);
  - `knob:<variable>`: a rig test knob (ETERNALVR_DEBUG_CVARS), never set by the launcher; not checked;
  - `table:<path>:<identifier>`: the string literals in that definition, each checked;
  - `holds:<path prefix>`: in the files whose path starts so, each `Held{"name"`, `Held h{"name"` and
    `.name = "name"` (or `= kName`), checked.
A cvar the check finds that is on neither list fails it, unless tools/cvar_writes.txt lists it as
`stray <cvar>: <reason>`: a known fault, reported on every run and still to be moved onto a list or dropped.
A call whose expression has no `site` line fails, and so does an entry that matches nothing or names a table that
is gone, so the file stays current.

Limits: the lists are taken as one set, so a write in one mode of a cvar listed only for another mode (a
`| mono` line written on the stereo path) passes, and any cvar-shaped literal in seq_settings.cpp counts as
listed; the check catches a cvar on NEITHER list, not a mode mismatch.

Exit codes: 0 no unknown finding (known strays are printed), 1 findings, unnamed calls or stale entries, 2 the
config cannot be read.
"""
import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check_scope import code_lines  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONFIG = os.path.join(ROOT, 'tools', 'cvar_writes.txt')
FORCED = 'launcher/data/forced-cvars.txt'
SEQ = 'src/stereo_seq/seq_settings.cpp'
SOURCE_SUFFIXES = ('.cpp', '.hpp', '.h', '.inl')

CVAR_NAME = re.compile(r'^[a-z][A-Za-z0-9]*_[A-Za-z0-9_]+$')
LITERAL = re.compile(r'"((?:[^"\\]|\\.)*)"')
SETTER_VAR = re.compile(r'\b(?:cvar_book::)?(?:SetStringFn|SetCvarFn)\s+(\w+)\s*(?=[=;,)])')
BOOK_WRITE = re.compile(r'\bcvar_book::write\s*\(')
CONSTANT = re.compile(r'^(?:\w+::)*(k[A-Z]\w*)$')
FUNCTION_DEF = re.compile(r'^[A-Za-z_][\w:<>,*& ]*?\b(\w+)\s*\(([^()]*)\)\s*(?:const\s*)?\{\s*$')
HELD_LITERAL = re.compile(r'\bHeld\s*\w*\s*\{\s*"([^"]+)"')
NAME_ASSIGN = re.compile(r'\.name\s*=\s*("[^"]+"|(?:\w+::)*k[A-Z]\w*)\s*;')


def data_names(path):
    """The first `|` field of each line of a launcher data file that names a cvar (comments, blank lines and the
    CPU Saver's item and tip lines left out)."""
    names = set()
    with open(path, encoding='utf-8') as f:
        for line in f:
            if not line.strip() or line.startswith('#') or '|' not in line:
                continue
            name = line.split('|', 1)[0].strip()
            if name and name not in ('item', 'tip'):
                names.add(name)
    return names


def cvar_literals(text):
    return {m[1] for line in code_lines(text) for m in LITERAL.finditer(line) if CVAR_NAME.match(m[1])}


def source_files(root):
    found = []
    for base, dirs, files in os.walk(os.path.join(root, 'src')):
        dirs.sort()
        for name in sorted(files):
            if name.endswith(SOURCE_SUFFIXES):
                found.append(os.path.relpath(os.path.join(base, name), root).replace(os.sep, '/'))
    return found


def first_argument(line, start):
    """The first argument of the call whose '(' is at `start`, whitespace collapsed; None when it does not close on
    the line."""
    depth, i, n = 0, start + 1, len(line)
    while i < n:
        c = line[i]
        if c == '"':
            m = LITERAL.match(line, i)
            i = m.end() if m else n
            continue
        if c in '([{':
            depth += 1
        elif c in ')]}':
            if depth == 0:
                return ' '.join(line[start + 1:i].split())
            depth -= 1
        elif c == ',' and depth == 0:
            return ' '.join(line[start + 1:i].split())
        i += 1
    return None


def enclosing_function(lines, index):
    """(name, parameter names) of the function whose definition line is the nearest one at or above `index`."""
    for j in range(index, -1, -1):
        m = FUNCTION_DEF.match(lines[j])
        if m:
            params = [p.split('=')[0].split()[-1].lstrip('*&') for p in m[2].split(',') if p.split()]
            return m[1], params
    return None, []


def write_calls(lines):
    """(line number, callee, first argument) of each cvar write in a file's code lines."""
    setters = {m[1] for line in lines for m in SETTER_VAR.finditer(line) if not line.lstrip().startswith('using')}
    calls = []
    for number, line in enumerate(lines, 1):
        for m in BOOK_WRITE.finditer(line):
            calls.append((number, 'cvar_book::write', first_argument(line, m.end() - 1)))
        for name in setters:
            for m in re.finditer(r'(?<![\w.>:])' + name + r'\s*\(', line):
                calls.append((number, name, first_argument(line, m.end() - 1)))
    # A wrapper: the function around a write whose argument is one of its own parameters.
    wrappers = {}
    for number, _, arg in calls:
        fn, params = enclosing_function(lines, number - 1)
        if fn and arg in params:
            wrappers[fn] = (number, params.index(arg))
    sites = [(number, callee, arg) for number, callee, arg in calls
             if not any(number == w[0] for w in wrappers.values())]
    for fn, (def_line, index) in wrappers.items():
        for number, line in enumerate(lines, 1):
            for m in re.finditer(r'(?<![\w.>:])' + fn + r'\s*\(', line):
                if FUNCTION_DEF.match(line):
                    continue
                arg = first_argument(line, m.end() - 1) if index == 0 else None
                sites.append((number, fn, arg))
    return sorted(sites)


def resolve_constant(name, texts, rel):
    """The string a constant is defined as: in its own file first, then anywhere in src/."""
    pattern = re.compile(r'\b' + name + r'\b\s*(?:=|\{)\s*"([^"]+)"')
    for path in [rel] + sorted(p for p in texts if p != rel):
        m = pattern.search('\n'.join(code_lines(texts[path])))
        if m:
            return m[1]
    return None


def definition_literals(text, identifier):
    """The cvar-name literals in the definition of `identifier`: from its first `{` that no `;` comes before, to the
    matching `}`."""
    code = '\n'.join(code_lines(text))
    m = re.search(r'\b' + identifier + r'\b[^;{]*\{', code)
    if not m:
        return None
    depth, i = 0, m.end() - 1
    while i < len(code):
        if code[i] == '{':
            depth += 1
        elif code[i] == '}':
            depth -= 1
            if depth == 0:
                break
        i += 1
    return {x[1] for x in LITERAL.finditer(code[m.end() - 1:i + 1]) if CVAR_NAME.match(x[1])}


def read_config(path):
    sites, strays = {}, {}
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, 1):
            line = line.strip()
            if not line or line.startswith('#'):
                continue
            head, sep, reason = line.partition(': ')
            parts = head.split()
            if parts[:1] == ['site'] and '<-' in parts and parts.index('<-') >= 3 and sep:
                arrow = parts.index('<-')
                sources = parts[arrow + 1:]
                if not sources:
                    raise ValueError(f'{path}:{number}: no source')
                sites[(parts[1], ' '.join(parts[2:arrow]))] = sources
            elif parts[:1] == ['stray'] and len(parts) == 2 and sep:
                strays[parts[1]] = reason
            else:
                raise ValueError(f'{path}:{number}: expected "site <file> <expression> <- <source>...: <reason>" or '
                                 f'"stray <cvar>: <reason>"')
    return sites, strays


def check(root, sites_config, strays):
    """(findings, unnamed calls, stale site entries, stale strays, known strays found, files with writes)."""
    texts = {}
    for rel in source_files(root):
        with open(os.path.join(root, rel), encoding='utf-8', errors='replace') as f:
            texts[rel] = f.read()
    lists = data_names(os.path.join(root, FORCED)) | cvar_literals(texts.get(SEQ, ''))
    written = []  # (cvar, where)
    unnamed, used, writers, broken = [], set(), set(), set()
    for rel, text in texts.items():
        for number, callee, arg in write_calls(code_lines(text)):
            writers.add(rel)
            where = f'{rel}:{number}'
            literal = LITERAL.fullmatch(arg or '')
            constant = CONSTANT.match(arg or '')
            if literal:
                written.append((literal[1], where))
            elif constant and resolve_constant(constant[1], texts, rel):
                written.append((resolve_constant(constant[1], texts, rel), where))
            elif (rel, arg) in sites_config:
                used.add((rel, arg))
            else:
                unnamed.append((rel, number, callee, arg))
    for (rel, arg), sources in sites_config.items():
        if (rel, arg) not in used:
            continue
        for source in sources:
            kind, _, spec = source.partition(':')
            if kind == 'data':
                lists |= data_names(os.path.join(root, spec))
            elif kind == 'table':
                path, _, identifier = spec.rpartition(':')
                names = definition_literals(texts.get(path, ''), identifier)
                if names is None:
                    broken.add((rel, arg))  # the table is gone: the entry names nothing
                    continue
                for name in sorted(names):
                    written.append((name, f'{path} {identifier}'))
            elif kind == 'holds':
                for path in sorted(p for p in texts if p.startswith(spec)):
                    for line in code_lines(texts[path]):
                        for m in HELD_LITERAL.finditer(line):
                            written.append((m[1], path))
                        for m in NAME_ASSIGN.finditer(line):
                            value = m[1].strip('"') if m[1].startswith('"') else \
                                resolve_constant(CONSTANT.match(m[1])[1], texts, path)
                            if value:
                                written.append((value, path))
    findings, known = [], {}
    for name, where in written:
        if name in lists:
            continue
        if name in strays:
            known.setdefault(name, []).append(where)
        else:
            findings.append((name, where))
    stale_sites = sorted(k for k in sites_config if k not in used or k in broken)
    stale_strays = sorted(n for n in strays if n not in known)
    return sorted(set(findings)), unnamed, stale_sites, stale_strays, known, sorted(writers)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--root', default=ROOT, help='the repository root')
    parser.add_argument('--config', default=CONFIG, help='the named write sites and known strays')
    args = parser.parse_args(argv)
    try:
        sites, strays = read_config(args.config)
    except (OSError, ValueError) as e:
        print(e)
        return 2
    findings, unnamed, stale_sites, stale_strays, known, writers = check(args.root, sites, strays)
    for name, where in findings:
        print(f'{where}: writes {name}, which is on neither list (forced-cvars.txt, seq_settings.cpp)')
    for rel, number, callee, arg in unnamed:
        print(f'{rel}:{number}: {callee}({arg}, ...) writes a cvar whose name is not a literal: name its source in '
              f'tools/cvar_writes.txt')
    for rel, arg in stale_sites:
        print(f'tools/cvar_writes.txt: site {rel} {arg} matches no write, or names a table that is gone: fix it')
    for name in stale_strays:
        print(f'tools/cvar_writes.txt: stray {name} is no longer written outside the lists: remove it')
    for name in sorted(known):
        print(f'known stray: {name} ({", ".join(sorted(set(known[name])))}): {strays[name]}')
    print(f'{len(writers)} file(s) write cvars, {len(findings)} cvar(s) off the lists, {len(known)} known stray(s), '
          f'{len(unnamed)} unnamed write(s), {len(stale_sites) + len(stale_strays)} stale entr(ies)')
    return 1 if findings or unnamed or stale_sites or stale_strays else 0


if __name__ == '__main__':
    sys.exit(main())
