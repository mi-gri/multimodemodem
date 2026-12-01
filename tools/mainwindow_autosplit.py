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


# Classes that went to headers of their own (widgets/*.h) and helpers removed on purpose.
NOT_IN_DETAIL = {'LedVuMeterWidget', 'Ft8SlotClockWidget', 'FtDecodeRowDelegate', 'kFtLogbookStatusCacheLimit'}
# Lines of the header that did not come from mainwindow.cpp, placed after the line they follow.
DETAIL_EXTRA_AFTER = {
    'constexpr int kFtContinentRole = Qt::UserRole + 437;       // cty.dat continent of the station':
        'constexpr int kFtLogKeyRole = Qt::UserRole + 440;          // logbook query key of the row\'s station (FtLogbookLookup)',
}
NAME_PATTERNS = [
    re.compile(r'^(?:template\s*<[^>\n]*>\s*)?(?:static[ \t]+|inline[ \t]+|constexpr[ \t]+|const[ \t]+)*'
               r'[A-Za-z_][\w:<>,\*& \t]*?[ \t\*&](\w+)[ \t]*(?:\(|=|\{|;|\[)', re.M),
    re.compile(r'^(?:struct|class|enum(?: class)?|union)[ \t]+(\w+)', re.M),
    re.compile(r'^using[ \t]+(\w+)[ \t]*=', re.M),
]


def _origin():
    return subprocess.run(['git', '-C', str(ROOT), 'show', f'{ORIGIN_REV}:mainwindow.cpp'], check=True,
                          capture_output=True, text=True).stdout


def rebuild_detail():
    """The header body is rebuilt from the original mainwindow.cpp: every helper of it that is no longer in
    mainwindow.cpp, in the original order (a valid declaration order), functions and constants made inline."""
    origin = _origin()
    current = MAIN.read_text(encoding='utf-8')
    names = set()
    for pattern in NAME_PATTERNS:
        for m in pattern.finditer(origin):
            line = origin[m.start():origin.find('\n', m.start())]
            if 'MainWindow::' in line or line.startswith(('return', 'namespace', 'using namespace')):
                continue
            names.add(m.group(1))
    spans = []
    for name in sorted(names - NOT_IN_DETAIL):
        found = find_helper(origin, name)
        if not found or find_helper(current, name):
            continue
        for start, end, kind in found:
            spans.append((start, end, kind))
    blocks = {}
    last_end = -1
    for start, end, kind in sorted(spans):
        if start < last_end:
            continue   # inside a block taken already (several names on one definition)
        blocks[start] = adapt(origin[start:end], kind)
        last_end = end
    body = '\n'.join(blocks[k] for k in sorted(blocks))
    for after, extra in DETAIL_EXTRA_AFTER.items():
        body = body.replace(after + '\n', after + '\n' + extra + '\n', 1)
    detail = DETAIL.read_text(encoding='utf-8')
    head = detail.split('namespace m3mw {\n', 1)[0]
    DETAIL.write_text(head + 'namespace m3mw {\n\n' + body + '\n' + DETAIL_END, encoding='utf-8')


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
    """Start of the comment directly above: // lines and a /** ... */ block."""
    lines = text[:start].split('\n')[:-1]
    while lines and lines[-1].lstrip().startswith('//'):
        start -= len(lines.pop()) + 1
    if lines and lines[-1].rstrip().endswith('*/'):
        k = len(lines) - 1
        while k >= 0 and not lines[k].lstrip().startswith('/*'):
            k -= 1
        if k >= 0:
            start -= sum(len(l) + 1 for l in lines[k:])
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
                if re.sub(r'\s*//.*$', '', text[end:nl]).rstrip().endswith(';'):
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
        i = next(k for k, l in enumerate(lines) if l and not l.lstrip().startswith(('//', '/*', '*')))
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
        i = next(k for k, l in enumerate(lines) if l and not l.lstrip().startswith(('//', '/*', '*')))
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
    rebuild_detail()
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
