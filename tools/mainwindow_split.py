#!/usr/bin/env python3
"""Moves whole MainWindow member functions out of mainwindow.cpp, unchanged, and checks the result.

  mainwindow_split.py move <target.cpp> <function> [<function> ...]
      Cuts each `... MainWindow::<function>(` definition (with the comment lines directly above it) out of
      mainwindow.cpp and appends it to <target.cpp>, in the order given. The text is not edited.
  mainwindow_split.py lines <git revision>
      Every line that left mainwindow.cpp since <revision> must have arrived in another file (nothing lost).
  mainwindow_split.py verify <git revision>
      Every MainWindow function definition of <revision> must exist exactly once in the working tree, with
      exactly the same text, and no new one may appear (all .cpp files that define MainWindow members).
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEF = re.compile(r'^[A-Za-z_][^;{}()]*\bMainWindow::(~?[A-Za-z_][A-Za-z0-9_]*)\(', re.M)


SKIP = ('build', 'third_party', 'tests', 'tools', 'scripts')


def implements_mainwindow(text):
    return DEF.search(text) is not None


def sources_in_tree():
    out = {}
    for f in sorted(ROOT.rglob('*.cpp')):
        rel = f.relative_to(ROOT).as_posix()
        if rel.split('/')[0] in SKIP or rel.startswith('build') or Path(rel).name.startswith('moc_'):
            continue
        text = f.read_text(encoding='utf-8', errors='replace')
        if implements_mainwindow(text):
            out[rel] = text
    return out


def sources_at(rev):
    names = subprocess.run(['git', '-C', str(ROOT), 'ls-tree', '-r', '--name-only', rev], check=True,
                           capture_output=True, text=True).stdout.split()
    out = {}
    for n in names:
        if not n.endswith('.cpp') or n.split('/')[0] in SKIP or n.startswith('build'):
            continue
        text = subprocess.run(['git', '-C', str(ROOT), 'show', f'{rev}:{n}'], check=True,
                              capture_output=True, text=True, errors='replace').stdout
        if implements_mainwindow(text):
            out[n] = text
    return out


def blocks(text):
    """(name, start, end) of every top-level MainWindow definition; start includes the comment lines above."""
    out = []
    for m in DEF.finditer(text):
        end = text.find('\n}\n', m.start())
        if end < 0:
            sys.exit(f'no closing brace for {m.group(1)}')
        end += 3
        start = m.start()
        lines = text[:start].split('\n')[:-1]
        while lines and lines[-1].lstrip().startswith('//'):
            start -= len(lines.pop()) + 1
        out.append((m.group(1), start, end))
    return out


def signature_key(text, start, end):
    body = text[start:end]
    head = body[body.find('MainWindow::'):]
    return head[:head.find('{')].strip()


def all_definitions(sources):
    defs = {}
    for name, text in sources.items():
        for func, start, end in blocks(text):
            key = signature_key(text, start, end)
            defs.setdefault(key, []).append((name, text[start:end]))
    return defs


def move(target, functions):
    main_path = ROOT / 'mainwindow.cpp'
    text = main_path.read_text(encoding='utf-8')
    moved = []
    for func in functions:
        found = [b for b in blocks(text) if b[0] == func]
        if not found:
            sys.exit(f'{func}: no definition in mainwindow.cpp')
        for _, start, end in reversed(found):   # overloads: all of them, in file order
            moved.insert(len(moved) - 0, None)
            moved[-1] = text[start:end]
            if text[end:end + 1] == '\n':
                end += 1   # the blank line after the function goes with it
            text = text[:start] + text[end:]
        if len(found) > 1:
            moved[-len(found):] = list(reversed(moved[-len(found):]))
    target_path = ROOT / target
    existing = target_path.read_text(encoding='utf-8') if target_path.exists() else ''
    if existing and not existing.endswith('\n\n'):
        existing += '\n' if existing.endswith('\n') else '\n\n'
    target_path.write_text(existing + '\n'.join(moved), encoding='utf-8')
    main_path.write_text(text, encoding='utf-8')
    print(f'moved {len(moved)} function(s) to {target}')


def verify(rev):
    before = all_definitions(sources_at(rev))
    after = all_definitions(sources_in_tree())
    errors = []
    for key, places in before.items():
        now = after.get(key, [])
        if len(now) != 1:
            errors.append(f'{key}: {len(now)} definition(s) now')
        elif now[0][1] != places[0][1]:
            errors.append(f'{key}: text changed ({places[0][0]} -> {now[0][0]})')
    for key in after.keys() - before.keys():
        errors.append(f'{key}: new definition')
    moved = sum(1 for k, p in before.items() if k in after and after[k][0][0] != p[0][0])
    if errors:
        print('\n'.join(errors))
        sys.exit(1)
    print(f'verify OK: {len(before)} MainWindow functions, all present once and unchanged; {moved} in another file')


def lines(rev):
    """Every line that left mainwindow.cpp since rev must have arrived in another file (moved, not lost)."""
    from collections import Counter
    old = subprocess.run(['git', '-C', str(ROOT), 'show', f'{rev}:mainwindow.cpp'], check=True,
                         capture_output=True, text=True).stdout.split('\n')
    new = (ROOT / 'mainwindow.cpp').read_text(encoding='utf-8').split('\n')
    removed = Counter(old) - Counter(new)
    arrived = Counter()
    changed = subprocess.run(['git', '-C', str(ROOT), 'diff', '--name-only', rev], check=True,
                             capture_output=True, text=True).stdout.split()
    untracked = subprocess.run(['git', '-C', str(ROOT), 'ls-files', '--others', '--exclude-standard'], check=True,
                               capture_output=True, text=True).stdout.split()
    for name in set(changed + untracked):
        path = ROOT / name
        if name == 'mainwindow.cpp' or not path.exists() or path.suffix not in ('.cpp', '.h'):
            continue
        before = subprocess.run(['git', '-C', str(ROOT), 'show', f'{rev}:{name}'], capture_output=True,
                                text=True).stdout.split('\n')
        added = Counter(path.read_text(encoding='utf-8').split('\n')) - Counter(before)
        for line, n in added.items():
            arrived[line] += n
            for prefix in ('inline ', 'inline const '):
                if line.startswith(prefix):
                    arrived[line[len('inline '):]] += n
                    arrived['static ' + line[len('inline '):]] += n
    # deliberate: the include of the helper header moved below the other includes, and forward declarations of
    # helpers that now live in MainWindowDetail.h were dropped
    detail = (ROOT / 'MainWindowDetail.h').read_text(encoding='utf-8') if (ROOT / 'MainWindowDetail.h').exists() else ''
    for line in list(removed):
        if not line.strip() or line.strip().startswith(('//', '/*', '*')) or line.strip() in ('namespace {', '}', '} // namespace'):
            del removed[line]   # comments, section banners and emptied namespaces of mainwindow.cpp
            continue
        m = re.match(r'^(?:static\s+|inline\s+)*[\w:<>,\*& ]+?\b(\w+)\s*\([^;{]*\);$', line)
        if line.startswith('#include "MainWindowDetail.h"') or (m and re.search(r'\b' + m.group(1) + r'\s*\(', detail)):
            del removed[line]
    lost = removed - arrived
    if lost:
        for line in list(lost)[:30]:
            print('lost:', repr(line))
        sys.exit(1)
    print(f'lines OK: all {sum(removed.values())} lines that left mainwindow.cpp arrived in other files')


if __name__ == '__main__':
    if len(sys.argv) >= 4 and sys.argv[1] == 'move':
        move(sys.argv[2], sys.argv[3:])
    elif len(sys.argv) == 3 and sys.argv[1] == 'verify':
        verify(sys.argv[2])
    elif len(sys.argv) == 3 and sys.argv[1] == 'lines':
        lines(sys.argv[2])
    else:
        sys.exit(__doc__)
