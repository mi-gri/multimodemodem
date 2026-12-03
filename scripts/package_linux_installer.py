#!/usr/bin/env python3
"""Build native packages on the target distribution, using its own dependency resolver."""
import argparse
import hashlib
import tarfile
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]

def run(*args, **kwargs):
    try:
        return subprocess.run([str(x) for x in args], check=True, **kwargs)
    except subprocess.CalledProcessError as error:
        if error.stderr:
            print(error.stderr, file=sys.stderr)
        raise

def distribution_release(build_dir: Path, fallback: str, expected: str = '') -> str:
    """Use the compiled build identity for native same-version upgrades."""
    header = build_dir / 'generated/M3BuildInfo.h'
    match = re.search(r'^#define M3_BUILD_NUMBER "([0-9]+)"$', header.read_text(), re.M) if header.exists() else None
    number = int(match[1]) if match else 0
    if number > 2147483647:
        raise SystemExit('Invalid compiled distribution identity')
    if expected and (not expected.isdecimal() or int(expected) != number):
        raise SystemExit('Package build identity does not match the compiled executable')
    return str(number) if number else fallback

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build-dir', type=Path, required=True)
    parser.add_argument('--format', choices=['deb', 'rpm'], required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'dist/packages')
    args = parser.parse_args()
    version = (ROOT / 'M3_VERSION.txt').read_text().strip()
    revision = re.search(r'-r(\d+)(?:-|$)', (ROOT / 'M3_SOURCE_REVISION.txt').read_text())
    if not re.fullmatch(r'\d+\.\d+\.\d+', version) or not revision:
        raise SystemExit('Native installer requires a numeric release and source revision.')
    release = distribution_release(args.build_dir.resolve(), revision.group(1), os.environ.get("M3_BUILD_NUMBER", ""))
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='multimodemodem-package-') as tmp:
        work = Path(tmp)
        payload = work / 'payload'
        private = payload / 'usr/lib/multimodemodem'
        run('cmake', '--install', args.build_dir.resolve(), '--prefix', '/usr/lib/multimodemodem',
            env={**os.environ, 'DESTDIR': str(payload)})
        binary = private / 'bin/MultiModeModem'
        if not binary.is_file():
            raise SystemExit('Installed executable missing')
        # Native packages use system libraries. Never silently ship an untracked
        # private Hamlib shared object that bypasses the package dependency resolver.
        for pattern in ('lib*/libhamlib.so*',):
            for lib in private.glob(pattern):
                lib.unlink()
        (private / 'bin/managed-install.flag').write_text('MultiModeModem managed installation\n')
        (private / 'bin/distribution-platform.txt').write_text(('Ubuntu24.04' if args.format == 'deb' else 'Fedora43') + '\n')
        shared = payload / 'usr/share'
        shutil.move(str(private / 'share'), str(shared))
        bindir = payload / 'usr/bin'
        bindir.mkdir(parents=True)
        launcher = bindir / 'MultiModeModem'
        launcher.write_text('#!/bin/sh\nexec /usr/lib/multimodemodem/bin/MultiModeModem "$@"\n')
        launcher.chmod(0o755)
        documentation = shared / 'doc/multimodemodem'
        documentation.mkdir(parents=True)
        for name in ('COPYING', 'LICENSE.md', 'THIRD_PARTY_NOTICES.md', 'RELEASE_NOTES.md'):
            shutil.copy2(ROOT / name, documentation / name)
        for name in ('rtty_rules', 'cw_rules', 'cty.csv'):
            if not (private / 'bin' / name).is_file():
                raise SystemExit(f'Missing runtime data: {name}')
        # Qt 6 comes from the official Qt release and is shipped privately in
        # /usr/lib/multimodemodem (the distributions' Qt 6 is older or differs);
        # Hamlib, glibc and the graphics stack stay with the distribution.
        run(sys.executable, ROOT / 'scripts/bundle_linux_runtime.py', private, '--system-hamlib')
        real_binary = private / 'bin/MultiModeModem.bin'
        bundled_elves = [real_binary] + [f for f in list((private / 'lib').iterdir()) + list((private / 'plugins').rglob('*.so'))
                                         if f.is_file() and f.read_bytes()[:4] == b'\x7fELF']
        if args.format == 'deb':
            (work / 'debian').mkdir()
            (work / 'debian/control').write_text('Source: multimodemodem\nSection: hamradio\nPriority: optional\nMaintainer: Michael Grigutsch, DO3BOX <do3box-github@migri.de>\n\nPackage: multimodemodem\nArchitecture: any\nDescription: Amateur radio digital modem\n')
            native_env = {key: value for key, value in os.environ.items() if key != 'LD_LIBRARY_PATH'}
            # Everything but the host ABI (glibc, graphics stack) and Hamlib is bundled.
            # dpkg-shlibdeps would map bundled sonames to the distribution's own Qt
            # packages, so the dependencies are taken from the libraries that remain
            # outside the bundle and from the packages that own them.
            bundled = {f.name for f in (private / 'lib').iterdir()}
            external = set()
            for elf_file in bundled_elves:
                dynamic = run('readelf', '-d', elf_file, capture_output=True, text=True, env={**native_env, 'LC_ALL': 'C'}).stdout
                external.update(n for n in re.findall(r'\(NEEDED\)\s+Shared library: \[(.+?)\]', dynamic) if n not in bundled)
            cache = run('ldconfig', '-p', capture_output=True, text=True).stdout
            packages = set()
            for soname in sorted(external):
                match = re.search(r'^\s*' + re.escape(soname) + r'\s+\(libc6,x86-64.*\) => (.+)$', cache, re.M)
                if not match:
                    raise SystemExit(f'Host library not found for the package dependencies: {soname}')
                owner = subprocess.run(['dpkg', '-S', match[1]], capture_output=True, text=True)
                if owner.returncode != 0:
                    owner = subprocess.run(['dpkg', '-S', str(Path(match[1]).resolve())], capture_output=True, text=True)
                if owner.returncode != 0:
                    if os.environ.get('M3_ALLOW_UNOWNED_HOST_LIBS') != '1':
                        raise SystemExit(f'No distribution package owns {match[1]} ({soname})')
                    print(f'WARNING: no package owns {match[1]} ({soname}); not listed as dependency', file=sys.stderr)
                    continue
                packages.add(owner.stdout.split(':', 1)[0].strip())
            glibc = run('dpkg-query', '-W', '-f=${Version}', 'libc6', capture_output=True, text=True).stdout.split('-')[0]
            packages.discard('libc6')
            dependencies = ', '.join([f'libc6 (>= {glibc})'] + sorted(packages) + ['fontconfig'])
            arch = run('dpkg', '--print-architecture', capture_output=True, text=True).stdout.strip()
            control = payload / 'DEBIAN'
            control.mkdir()
            (control / 'control').write_text(f'Package: multimodemodem\nVersion: {version}-{release}\nArchitecture: {arch}\nSection: hamradio\nPriority: optional\nMaintainer: Michael Grigutsch, DO3BOX <do3box-github@migri.de>\nHomepage: https://github.com/mi-gri/MultiModeModem\nDepends: {dependencies}\nDescription: Amateur radio digital modem and logbook (based on MadModem)\n CW, RTTY, FT8/FT4 and other digital modes with CAT control.\n')
            package = output / f'MultiModeModem-{version}-{release}-Ubuntu24.04-{arch}.deb'
            run('dpkg-deb', '--root-owner-group', '--build', payload, package)
            run('dpkg-deb', '--info', package)
        else:
            for name in ('BUILD', 'RPMS', 'SOURCES', 'SPECS', 'SRPMS'):
                (work / name).mkdir()
            spec = work / 'SPECS/multimodemodem.spec'
            # All paths come from a private mkdtemp directory, never user metadata.
            spec.write_text(f'''Name: multimodemodem
Version: {version}
Release: {release}%{{?dist}}
Summary: Amateur radio digital modem and logbook
License: GPL-3.0-only
URL: https://github.com/mi-gri/MultiModeModem
# Qt 6 and its libraries are private (bundled); only distribution ABIs are required.
AutoReqProv: no
Requires: libhamlib.so.4()(64bit), libGL.so.1()(64bit), libEGL.so.1()(64bit), libc.so.6()(64bit), fontconfig
%global debug_package %{{nil}}
%global __os_install_post %{{nil}}
%description
CW, RTTY, FT8/FT4 and other digital modes with CAT control.
%install
mkdir -p %{{buildroot}}
cp -a {payload}/. %{{buildroot}}/
%files
/usr/bin/MultiModeModem
/usr/lib/multimodemodem
/usr/share/applications/MultiModeModem.desktop
/usr/share/icons/hicolor/*/apps/*.png
%doc /usr/share/doc/multimodemodem
''')
            run('rpmbuild', '-bb', '--define', f'_topdir {work}', spec)
            packages = list((work / 'RPMS').rglob('*.rpm'))
            if len(packages) != 1:
                raise SystemExit('Expected exactly one RPM')
            package = output / packages[0].name
            shutil.copy2(packages[0], package)

        license_file = work / 'INSTALLER_LICENSE.txt'
        license_file.write_bytes((ROOT / 'packaging/COPYRIGHT.txt').read_bytes() + (ROOT / 'COPYING').read_bytes())
        payload_archive = work / 'installer.tar.gz'
        with tarfile.open(payload_archive, 'w:gz') as archive:
            archive.add(package, arcname=package.name)
            archive.add(license_file, arcname=license_file.name)
        template = (ROOT / 'packaging/linux-installer.sh.in').read_text()
        template = template.replace('@VERSION@', version).replace('@PACKAGE@', package.name)
        template = template.replace('@SHA256@', hashlib.sha256(payload_archive.read_bytes()).hexdigest())
        installer = output / (package.stem + '-Setup.run')
        installer.write_bytes(template.encode() + payload_archive.read_bytes())
        installer.chmod(0o755)
        print(f'Native package: {package}')
        print(f'Installer (contains the same native package): {installer}')

if __name__ == '__main__':
    main()
