#!/usr/bin/env python3
"""Local publication metadata and portable updater integration checks; no network."""
from pathlib import Path
import hashlib
import importlib.util
import os
import re
import shlex
import subprocess
import sys
import tarfile
import tempfile
import zipfile
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('stamp', ROOT/'scripts/stamp_release_notes.py')
stamp=importlib.util.module_from_spec(spec);spec.loader.exec_module(stamp)
legacy=stamp.stamp('Notes\n<!-- MadModem build: 112 -->\n<!-- MadModem commit: '+'c'*40+' -->\n',114,'a'*40)  # m3-compat
assert 'MadModem' not in legacy and legacy.count('MultiModeModem build:')==1 and '112' not in legacy
notes=stamp.stamp('Custom operator notes\n<!-- MultiModeModem build: 113 -->\n',115,'a'*40)
assert 'Custom operator notes' in notes and '113' not in notes and notes.count('MultiModeModem build:')==1
notes2=stamp.stamp(notes,116,'b'*40)
assert '115' not in notes2 and '116' in notes2 and notes2.count('MultiModeModem build:')==1
assert '<!-- MultiModeModem commit: '+'b'*40+' -->' in notes2
print('PASS release-note identity refresh preserves operator notes')
native_spec=importlib.util.spec_from_file_location('native_package', ROOT/'scripts/package_linux_installer.py')
native=importlib.util.module_from_spec(native_spec);native_spec.loader.exec_module(native)
with tempfile.TemporaryDirectory(prefix='mm-native-id-') as t:
    build=Path(t);(build/'generated').mkdir()
    header=build/'generated/M3BuildInfo.h'
    header.write_text('#define M3_BUILD_NUMBER "115"\n')
    assert native.distribution_release(build,'7','115')=='115'
    header.write_text('#define M3_BUILD_NUMBER "116"\n')
    assert native.distribution_release(build,'7','116')=='116'
    try:native.distribution_release(build,'7','115')
    except SystemExit:pass
    else:raise AssertionError('mixed executable/package build accepted')
    header.write_text('#define M3_BUILD_NUMBER "0"\n')
    assert native.distribution_release(build,'7')=='7'
print('PASS native package build ordering, local fallback and mixed-build rejection')
with tempfile.TemporaryDirectory(prefix='mm-update-check-') as t:
    base=Path(t)
    for label,actual,expected in [('same-build',115,115),('wrong-build',114,115),('zip-same-build',115,115),('zip-wrong-build',114,115)]:
        case=base/label;target=case/'portable copy';source=case/'stage/package'
        (target/'bin').mkdir(parents=True);(source/'bin').mkdir(parents=True)
        old='#!/bin/bash\necho "old installation"\n'
        (target/'bin/MultiModeModem').write_text(old);(target/'bin/MultiModeModem').chmod(0o755)
        (target/'settings.mad').write_text('fixture user state\n')
        new=f'''#!/bin/bash
if [[ "${{1:-}}" == --version ]]; then echo 'MultiModeModem 0.6.4'; exit; fi
if [[ "${{1:-}}" == --build-info ]]; then printf 'MultiModeModem 0.6.4\\nBuild {actual}\\nCommit aaaa\\n'; exit; fi
exit 0
'''
        (source/'bin/MultiModeModem').write_text(new);(source/'bin/MultiModeModem').chmod(0o755)
        archive=case/('release.zip' if label.startswith('zip-') else 'release.tar.gz')
        if label.startswith('zip-'):
            with zipfile.ZipFile(archive,'w') as z:
                for f in source.rglob('*'):z.write(f,Path('package')/f.relative_to(source))
        else:
            with tarfile.open(archive,'w:gz') as tar:tar.add(source,arcname='package')
        sha=hashlib.sha256(archive.read_bytes()).hexdigest()
        p=subprocess.run(['bash',str(ROOT/'updates/apply_portable.sh'),'2147483647',str(target),str(archive),sha,'0.6.4','linux',str(expected)],capture_output=True,text=True,timeout=25)
        assert (target/'settings.mad').read_text()=='fixture user state\n'
        if actual==expected:
            assert p.returncode==0,(p.stdout,p.stderr)
            assert (target/'bin/MultiModeModem').read_text()==new
        else:
            assert p.returncode!=0
            assert (target/'bin/MultiModeModem').read_text()==old
        assert list(case.glob('portable copy.update.*/backup')) or list(case.glob('portable copy.update.*/failed-update'))
        print('PASS portable',label,'state preservation', 'and rollback' if actual!=expected else 'and install')

# The real program (argument 1) through the same update: the fixture above only repeats what the helper expects.
if len(sys.argv)>1:
    program=str(Path(sys.argv[1]).resolve())
    with tempfile.TemporaryDirectory(prefix='mm-update-real-') as t:
        base=Path(t)
        env=dict(os.environ,QT_QPA_PLATFORM='offscreen',M3_CONFIG_DIR=str(base/'config'),XDG_CONFIG_HOME=str(base/'config'),XDG_DATA_HOME=str(base/'data'))
        def probe(argument):
            return subprocess.run([program,argument],capture_output=True,text=True,timeout=20,env=env,check=True).stdout.splitlines()
        plain=probe('--version')[0];match=re.fullmatch(r'MultiModeModem (\S+) \(based on MadModem\)',plain)
        assert match,plain
        version=match.group(1);info=probe('--build-info')
        assert info[0]==f'MultiModeModem {version}' and re.fullmatch(r'Build [0-9]+',info[1]),info
        number=info[1].split()[1]
        for label,expected,ok in [('real program',number,True),('real program, other build',str(int(number)+1),False),('real program, no build number','0',True)]:
            case=base/label.replace(' ','-').replace(',','');target=case/'portable';source=case/'stage/package'
            (target/'bin').mkdir(parents=True);(source/'bin').mkdir(parents=True)
            # Only the two probes reach the program: the helper starts the updated copy at the end, that must not open a window.
            wrapper='#!/bin/bash\ncase "${1:-}" in --version|--build-info) QT_QPA_PLATFORM=offscreen exec '+shlex.quote(program)+' "$1";; esac\nexit 0\n'
            old='#!/bin/bash\necho old\n'
            for folder,text in ((target,old),(source,wrapper)):
                (folder/'bin/MultiModeModem').write_text(text);(folder/'bin/MultiModeModem').chmod(0o755)
            archive=case/'release.tar.gz'
            with tarfile.open(archive,'w:gz') as tar:tar.add(source,arcname='package')
            p=subprocess.run(['bash',str(ROOT/'updates/apply_portable.sh'),'2147483647',str(target),str(archive),hashlib.sha256(archive.read_bytes()).hexdigest(),version,'linux',expected],capture_output=True,text=True,timeout=40,env=env)
            assert (p.returncode==0)==ok,(label,p.stdout,p.stderr,[f.read_text() for f in case.glob('portable.update.*/*.txt')])
            assert (target/'bin/MultiModeModem').read_text()==(wrapper if ok else old)
            print('PASS',label,'installed' if ok else 'rolled back')
        powershell=(ROOT/'updates/apply_portable.ps1').read_text()
        assert '-contains "MultiModeModem $Version"' in powershell and '-contains "Build $BuildNumber"' in powershell
