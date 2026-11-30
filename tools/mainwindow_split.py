#!/usr/bin/env python3
"""Moves whole MainWindow member functions out of mainwindow.cpp, unchanged, and checks the result.

  mainwindow_split.py move <target.cpp> <function> [<function> ...]
      Cuts each `... MainWindow::<function>(` definition (with the comment lines directly above it) out of
      mainwindow.cpp and appends it to <target.cpp>, in the order given. The text is not edited.
  mainwindow_split.py verify <git revision>
      Every MainWindow function definition of <revision> must exist exactly once in the working tree, with
      exactly the same text, and no new one may appear (all MainWindow sources: mainwindow.cpp and *Ui.cpp).
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEF = re.compile(r'^[A-Za-z_][^;{}()]*\bMainWindow::(~?[A-Za-z_][A-Za-z0-9_]*)\(', re.M)


def sources_in_tree():
    files = [ROOT / 'mainwindow.cpp'] + sorted(ROOT.glob('*Ui.cpp'))
    return {f.name: f.read_text(encoding='utf-8') for f in files}


def sources_at(rev):
    names = subprocess.run(['git', '-C', str(ROOT), 'ls-tree', '--name-only', rev], check=True,
                           capture_output=True, text=True).stdout.split()
    names = [n for n in names if n == 'mainwindow.cpp' or n.endswith('Ui.cpp')]
    return {n: subprocess.run(['git', '-C', str(ROOT), 'show', f'{rev}:{n}'], check=True,
                              capture_output=True, text=True).stdout for n in names}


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
        if len(found) != 1:
            sys.exit(f'{func}: {len(found)} definitions in mainwindow.cpp (need exactly one)')
        _, start, end = found[0]
        moved.append(text[start:end])
        if text[end:end + 1] == '\n':
            end += 1   # the blank line after the function goes with it
        text = text[:start] + text[end:]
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


if __name__ == '__main__':
    if len(sys.argv) >= 4 and sys.argv[1] == 'move':
        move(sys.argv[2], sys.argv[3:])
    elif len(sys.argv) == 3 and sys.argv[1] == 'verify':
        verify(sys.argv[2])
    else:
        sys.exit(__doc__)
