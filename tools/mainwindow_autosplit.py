#!/usr/bin/env python3
"""Moves a group of MainWindow member functions from mainwindow.cpp into a new or existing topic file.

  mainwindow_autosplit.py <target.cpp> "<one-line description>" <function> [<function> ...]

The functions are moved unchanged (tools/mainwindow_split.py). The target file gets the include list of
mainwindow.cpp. Then the target is compiled alone; every file-local helper of mainwindow.cpp it misses
(free function, struct/class, constant, alias of the anonymous namespace) is moved unchanged to
MainWindowDetail.h (namespace m3mw; functions and constants become inline), and the compile is repeated
until it succeeds. Classes with Q_OBJECT are never moved (the run stops and says so).
"""
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mainwindow_split  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / 'build'
MAIN = ROOT / 'mainwindow.cpp'
DETAIL = ROOT / 'MainWindowDetail.h'
DETAIL_END = '} // namespace m3mw\n'

MISSING = [
    r"‘([A-Za-z_]\w*)’ was not declared in this scope",
    r"‘([A-Za-z_]\w*)’ does not name a type",
    r"‘([A-Za-z_]\w*)’ has not been declared",
    r"there are no arguments to ‘([A-Za-z_]\w*)’",
    r"‘([A-Za-z_]\w*)’ is not a member of ‘m3mw’",
    r"variable ‘(?:const )?([A-Za-z_]\w*)[^’]*’ has initializer but incomplete type",
    r"‘([A-Za-z_]\w*)’ (?:is )?not declared",
]


ORIGIN_REV = 'e824b1c'   # mainwindow.cpp before the refactoring: its order is a valid declaration order


def _units(body):
    """Top-level units of the header body (comment lines above a definition belong to it)."""
    units, cur, depth, i = [], [], 0, 0
    lines = body.split('\n')
    pending_comments = []
    for line in lines:
        if depth == 0:
            if not line.strip():
                if cur:
                    units.append('\n'.join(cur)); cur = []
                continue
            if line.startswith('//') and not cur:
                pending_comments.append(line); continue
            if not cur:
                cur = pending_comments + [line]; pending_comments = []
            else:
                cur.append(line)
        else:
            cur.append(line)
        k, n = 0, len(line)
        while k < n:
            c = line[k]
            if line.startswith('//', k):
                break
            if c in '"\'':
                q = c; k += 1
                while k < n and line[k] != q:
                    k += 2 if line[k] == '\\' else 1
            elif c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
            k += 1
        if depth == 0 and cur and (line.rstrip().endswith(';') or line.rstrip() == '}'):
            units.append('\n'.join(cur)); cur = []
    if cur:
        units.append('\n'.join(cur))
    if pending_comments:
        units.append('\n'.join(pending_comments))
    return units


def normalize_detail():
    """Sorts the header units by their position in the original mainwindow.cpp (declaration order)."""
    origin = subprocess.run(['git', '-C', str(ROOT), 'show', f'{ORIGIN_REV}:mainwindow.cpp'], check=True,
                            capture_output=True, text=True).stdout
    detail = DETAIL.read_text(encoding='utf-8')
    head, rest = detail.split('namespace m3mw {\n', 1)
    body, tail = rest.rsplit(DETAIL_END, 1)
    keyed = []
    for idx, unit in enumerate(_units(body)):
        first = next((l for l in unit.split('\n') if l and not l.startswith('//')), unit.split('\n')[0])
        probe = first
        for prefix in ('inline const ', 'inline '):
            if probe.startswith(prefix):
                probe = probe[len('inline '):]
                break
        pos = origin.find('\n' + probe + '\n')
        if pos < 0:
            pos = origin.find('\n' + probe)
        if pos < 0 and first.startswith('inline '):
            pos = origin.find('\nstatic ' + first[len('inline '):])
        keyed.append((pos if pos >= 0 else 10**9, idx, unit))
    keyed.sort()
    DETAIL.write_text(head + 'namespace m3mw {\n\n' + '\n\n'.join(u for _, _, u in keyed) + '\n' + DETAIL_END + tail,
                      encoding='utf-8')


def create_target(target, description):
    path = ROOT / target
    if path.exists():
        return
    main = MAIN.read_text(encoding='utf-8')
    head = main[:main.index('\nusing namespace m3mw;')]
    includes = [l for l in head.split('\n') if l.startswith('#')]   # includes with their #if/#else/#endif
    # MainWindowDetail.h stays last (its helpers use the other includes)
    path.write_text('// ' + description + '\n'
                    '// Split off mainwindow.cpp unchanged (refactoring of mainwindow.cpp, see tools/mainwindow_split.py).\n\n'
                    + '\n'.join(includes) + '\n\nusing namespace m3mw;\n\n', encoding='utf-8')
    cmake = (ROOT / 'CMakeLists.txt').read_text(encoding='utf-8')
    anchor = '    FtDecodeTableUi.cpp\n'
    if f'    {target}\n' not in cmake:
        cmake = cmake.replace(anchor, anchor + f'    {target}\n', 1)
        (ROOT / 'CMakeLists.txt').write_text(cmake, encoding='utf-8')


def compile_target(target):
    subprocess.run(['cmake', str(BUILD)], cwd=BUILD, capture_output=True, check=True)
    obj = f'CMakeFiles/MultiModeModem.dir/{target}.o'
    r = subprocess.run(['make', '-f', 'CMakeFiles/MultiModeModem.dir/build.make', obj], cwd=BUILD,
                       capture_output=True, text=True)
    return r.returncode == 0, r.stdout + r.stderr


def block_end(text, start, closer):
    end = text.find(closer, start)
    if end < 0:
        sys.exit('no end for block at ' + text[start:start + 60])
    return end + len(closer)


def with_comment(text, start):
    lines = text[:start].split('\n')[:-1]
    while lines and lines[-1].lstrip().startswith('//'):
        start -= len(lines.pop()) + 1
    return start


def find_helper(text, name):
    """(start, end, kind) of every top-level definition of name outside MainWindow, in file order."""
    found = []
    n = re.escape(name)
    for m in re.finditer(r'^(?:struct|class|enum(?: class)?|union)\s+' + n + r'\b[^;\n]*\n', text, re.M):
        found.append((with_comment(text, m.start()), block_end(text, m.start(), '\n};\n'), 'type'))
    for m in re.finditer(r'^using\s+' + n + r'\s*=[^\n]*;\n', text, re.M):
        found.append((with_comment(text, m.start()), m.end(), 'alias'))
    for m in re.finditer(r'^(?!using\b|return\b|struct\b|class\b|enum\b|namespace\b|#)(?:template\s*<[^\n]*>\s*)?'
                         r'(?:static\s+|inline\s+|constexpr\s+|const\s+)*[A-Za-z_][\w:<>,\s\*&]*?[\s\*&]' + n +
                         r'\s*(\(|=|\{|;|\[)', text, re.M):
        line_end = text.find('\n', m.start())
        line = text[m.start():line_end]
        if 'MainWindow::' in line:
            continue
        if m.group(1) == '(' and not re.match(r'(?:static\s+)?const\s', line):
            # function definition (not a declaration): its body follows
            head_end = text.find('\n{', m.start())
            semi = text.find(';', m.start())
            if head_end < 0 or (0 <= semi < head_end and text[semi - 1:semi] == ')'):
                continue   # a forward declaration
            if re.match(r'^(?:static\s+|inline\s+)*(?:const\s+)?\w[\w:<>]*\s+\w+\s*\(', line) and \
               line.rstrip().endswith(');') and '{' not in line:
                continue
            found.append((with_comment(text, m.start()), block_end(text, m.start(), '\n}\n'), 'function'))
        else:
            end = m.start()
            while True:
                nl = text.find('\n', end)
                if text[end:nl].rstrip().endswith(';'):
                    break
                end = nl + 1
            found.append((with_comment(text, m.start()), nl + 1, 'variable'))
    found.sort()
    out = []
    for f in found:
        if not out or f[0] >= out[-1][1]:
            out.append(f)
    return out


def adapt(block, kind):
    if kind == 'function':
        lines = block.split('\n')
        i = next(k for k, l in enumerate(lines) if l and not l.lstrip().startswith('//'))
        l = lines[i]
        if l.startswith('template'):
            return block
        if l.startswith('static '):
            l = 'inline ' + l[len('static '):]
        elif not l.startswith(('inline ', 'constexpr ')):
            l = 'inline ' + l
        lines[i] = l
        return '\n'.join(lines)
    if kind == 'variable':
        lines = block.split('\n')
        i = next(k for k, l in enumerate(lines) if l and not l.lstrip().startswith('//'))
        l = lines[i]
        if l.startswith('static const '):
            l = 'inline const ' + l[len('static const '):]
        elif l.startswith('const '):
            l = 'inline ' + l
        lines[i] = l
        return '\n'.join(lines)
    return block


def share(name):
    text = MAIN.read_text(encoding='utf-8')
    found = find_helper(text, name)
    if not found:
        return False
    detail = DETAIL.read_text(encoding='utf-8')
    blocks = []
    for start, end, kind in reversed(found):
        block = text[start:end]
        if 'Q_OBJECT' in block:
            sys.exit(f'{name}: a Q_OBJECT class cannot move to the header; keep its users in mainwindow.cpp')
        blocks.insert(0, adapt(block, kind))
        if text[end:end + 1] == '\n':
            end += 1
        text = text[:start] + text[end:]
    # forward declarations of a moved function would declare a second, undefined one
    # (column 0, one line: never a call inside a function body)
    text = re.sub(r'^(?=[A-Za-z_])(?:static\s+|inline\s+)*[\w:<>,\*& ]+?\b' + re.escape(name) + r'\s*\([^;{\n]*\);\n', '',
                  text, flags=re.M)
    MAIN.write_text(text, encoding='utf-8')
    anchor = 'namespace m3mw {\n\n'
    detail = detail.replace(anchor, anchor + '\n'.join(blocks) + '\n', 1)
    DETAIL.write_text(detail, encoding='utf-8')
    normalize_detail()
    print(f'  shared {name} ({", ".join(k for _, _, k in found)})')
    return True


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    target, description, functions = sys.argv[1], sys.argv[2], sys.argv[3:]
    create_target(target, description)
    if functions:   # without functions: only the compile-and-share loop (after a manual fix)
        mainwindow_split.move(target, functions)
    for attempt in range(60):
        ok, out = compile_target(target)
        if ok:
            print(f'{target}: compiles')
            return
        names = []
        for pattern in MISSING:
            for name in re.findall(pattern, out):
                if name not in names:
                    names.append(name)
        progress = False
        for name in names:
            if share(name):
                progress = True
        if not progress:
            errors = [l for l in out.split('\n') if 'error' in l][:25]
            print('\n'.join(errors))
            sys.exit(f'{target}: errors without a movable helper')
    sys.exit('too many attempts')


if __name__ == '__main__':
    main()
