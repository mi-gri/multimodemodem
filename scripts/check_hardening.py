#!/usr/bin/env python3
"""Looks at the finished program for the hardening of CMakeLists.txt (M3_HARDENING).

  check_hardening.py <program>      Linux (ELF, readelf) or Windows (PE, objdump); anything else is skipped.
"""
import subprocess
import sys
from pathlib import Path


def run(*command):
    return subprocess.run(command, check=True, capture_output=True, text=True, errors='replace', env={'LC_ALL': 'C', 'PATH': __import__('os').environ['PATH']}).stdout


def elf(program):
    header, segments = run('readelf', '-hW', program), run('readelf', '-lW', program)
    dynamic, symbols = run('readelf', '-dW', program), run('readelf', '--dyn-syms', '-W', program)
    stack = next((line for line in segments.splitlines() if 'GNU_STACK' in line), '')
    return {'position independent': 'DYN (' in header,
            'relocations read-only': 'GNU_RELRO' in segments and 'NOW' in dynamic,
            'stack not executable': bool(stack) and ' RWE ' not in stack,
            'stack protector': '__stack_chk_fail' in symbols,
            'checked libc functions': '_chk@' in symbols.replace('__stack_chk_fail', '')}


def pe(program):
    text = run('objdump', '-p', program)
    return {'position independent': 'DYNAMIC_BASE' in text, 'high entropy addresses': 'HIGH_ENTROPY_VA' in text,
            'data not executable': 'NX_COMPAT' in text}


def main():
    program = Path(sys.argv[1])
    magic = program.open('rb').read(4)
    found = elf(program) if magic == b'\x7fELF' else pe(program) if magic[:2] == b'MZ' else None
    if found is None:
        print(f'Hardening check skipped: {program.name} is neither ELF nor PE.')
        return 0
    for name, ok in found.items():
        print(f"[{'OK' if ok else 'MISSING'}] {name}")
    return 0 if all(found.values()) else 1


if __name__ == '__main__':
    sys.exit(main())
