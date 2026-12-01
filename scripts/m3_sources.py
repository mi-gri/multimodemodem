"""Shared reader for the source checks: MainWindow is implemented in mainwindow.cpp and the files split off it."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SKIP = ('third_party', 'tests', 'tools', 'scripts')
DEF = re.compile(r'^[A-Za-z_][^;{}()\n]*\bMainWindow::~?[A-Za-z_][A-Za-z0-9_]*\(', re.M)


def mainwindow_files():
    """mainwindow.cpp first, then every other .cpp of the source tree that defines MainWindow members."""
    files = [ROOT / 'mainwindow.cpp']
    for f in sorted(ROOT.rglob('*.cpp')):
        rel = f.relative_to(ROOT).as_posix()
        top = rel.split('/')[0]
        if rel == 'mainwindow.cpp' or top in SKIP or top.startswith('build') or f.name.startswith('moc_'):
            continue
        if DEF.search(f.read_text(encoding='utf-8', errors='replace')):
            files.append(f)
    return files


def mainwindow_sources():
    """All MainWindow sources as one text (checks that look for a statement anywhere), with the shared helpers of
    MainWindowDetail.h (moved there from the anonymous namespace of mainwindow.cpp)."""
    files = mainwindow_files() + [ROOT / 'MainWindowDetail.h']
    return '\n'.join(f.read_text(encoding='utf-8', errors='replace') for f in files if f.exists())


def function_body(signature_start):
    """Text of the one MainWindow definition starting with signature_start, up to its closing brace; '' if absent."""
    text = mainwindow_sources()
    a = text.find(signature_start)
    if a < 0:
        return ''
    b = text.find('\n}\n', a)
    return text[a:b + 3] if b > a else ''


def split_files():
    """mainwindow.cpp and the files split off it by the refactoring (marked "Split off mainwindow.cpp" at the top)."""
    out = [ROOT / 'mainwindow.cpp']
    for f in mainwindow_files()[1:]:
        if 'Split off mainwindow.cpp' in '\n'.join(f.read_text(encoding='utf-8', errors='replace').split('\n')[:4]):
            out.append(f)
    return out


def function_bodies(*names):
    """Bodies of the MainWindow member functions with these names (all overloads), wherever they live now."""
    import re as _re
    text = mainwindow_sources()
    parts = []
    for name in names:
        for m in _re.finditer(r'^[A-Za-z_][^;{}()\n]*\bMainWindow::' + _re.escape(name) + r'\(', text, _re.M):
            end = text.find('\n}\n', m.start())
            parts.append(text[m.start():end + 3] if end > 0 else '')
    return '\n'.join(parts)


if __name__ == '__main__':
    # for shell checks: all MainWindow sources on stdout
    print(mainwindow_sources())
