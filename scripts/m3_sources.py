"""Shared reader for the source checks: MainWindow is implemented in mainwindow.cpp and the split-off *Ui.cpp files."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def mainwindow_sources():
    """mainwindow.cpp followed by every *Ui.cpp, as one text (checks that look for a statement anywhere)."""
    files = [ROOT / 'mainwindow.cpp'] + sorted(ROOT.glob('*Ui.cpp'))
    return '\n'.join(f.read_text(encoding='utf-8') for f in files)


def function_body(signature_start):
    """Text of the one MainWindow definition starting with signature_start, up to its closing brace; '' if absent."""
    text = mainwindow_sources()
    a = text.find(signature_start)
    if a < 0:
        return ''
    b = text.find('\n}\n', a)
    return text[a:b + 3] if b > a else ''
