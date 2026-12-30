#!/usr/bin/env python3
"""Rebuild the offline utilities of Excalibur! from source and compare them with the released files.

    ./build.py                everything, from clean
    ./build.py RDMS1 PLED95   only these targets
    ./build.py --keep ...     leave build/ as it is for a look at the listings

The exit status is 0 only if every target is byte for byte the vendor's file."""
import calendar
import concurrent.futures
import hashlib
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dos

HERE = Path(__file__).resolve().parent
SRC, KITS = HERE / 'src', Path.home().joinpath('agent/dedos/reconstructions/games/excalibur-utils/toolchain')
BUILD, OUT, REF = HERE / 'build', HERE / 'out', HERE / 'ref'
GAMES = Path(os.environ.get('EXCALIBUR_ARCHIVES', '/home/retroreverse/Claude/ibw/bbs/software/'
                            'MAJORBBS-WORLDGROUP/2 Modules/Games/Excalibur'))
A211 = 'Excalibur 2.11 DOS [2b1e9f].zip'       # Worldgroup copy, March 1996
A211B = 'Excalibur 2.11 DOS [542a23].zip'      # The Major BBS 6 copy, April 1996
A20 = 'Excalibur 6.2x DOS.zip'                 # 1.9.2, July 1995

# --- the source files: DOS path -> (file in src, time stamp).  The debug tables hold the times.
BTRV90 = ('INCLUDE/TURCBTRV.C', (1990, 2, 10, 15, 23, 38))
FIEFS_H = ('INCLUDE/XCLFIEFS.H', (1995, 12, 25, 17, 23, 18))
LIBR_FEB = ('INCLUDE/9602/XCLIBR.H', (1996, 2, 24, 19, 35, 58))
LIBR_MAR = ('INCLUDE/9603/XCLIBR.H', (1996, 3, 31, 12, 8, 40))
LIBR_APR = ('INCLUDE/9603/XCLIBR.H', (1996, 4, 10, 21, 0, 46))
HEADERS45 = (1995, 8, 29, 4, 52, 0)            # Borland's own files of 4.52
HEADERS31 = (1992, 6, 10, 3, 10, 0)            # ... of 3.1
SOURCES30 = (1991, 11, 11, 3, 0, 0)            # the library sources of 3.0


def bc45(archive, member, sha, module, source, when, extra, options='-v -R', model='l', libs='EMU MATHL CL',
         cwd='D:\\XCLIBUR', path='', link='/v /c /x', include='D:\\BC45\\INCLUDE'):
    """A program of the Borland C++ 4.52 IDE, large model, 80286 code."""
    main = f'{path}{module}.{source.rsplit(".", 1)[1]}'
    files = {f'D:\\XCLIBUR\\{module}.{source.rsplit(".", 1)[1]}': (source, when), **extra}
    return dict(archive=archive, member=member, sha=sha, kit='BC452', files=files,
                headers=('D:\\BC45\\INCLUDE\\', HEADERS45), cwd=cwd, module=module, objs=[module],
                compile=f'bcc -c -m{model} -2 {options} -I{include} {main}',
                link=f'tlink {link} T:\\LIB\\C0{model}.OBJ C:\\{module}.OBJ,C:\\OUT.EXE,,'
                     + ' '.join(f'T:\\LIB\\{x}.LIB' for x in libs.split()))


def bc31(archive, member, sha, module, source, when, extra, first=()):
    """A program of the Borland C++ 3.1 command line, small model, no debug tables.
    first: modules that come before the main one."""
    mods = (*first, module)
    return dict(archive=archive, member=member, sha=sha, kit='BC31', module=module, cwd='D:\\XCLIBUR',
                files={f'D:\\XCLIBUR\\{module}.C': (source, when), **extra},
                headers=('D:\\BORLANDC\\INCLUDE\\', HEADERS31), objs=[*mods],
                compile='bcc -c -ms -ID:\\BORLANDC\\INCLUDE ' + ' '.join(f'{m}.C' for m in mods),
                link='tlink /c /x /n T:\\LIB\\C0S.OBJ ' + ' '.join(f'C:\\{m}.OBJ' for m in mods)
                     + ',C:\\OUT.EXE,,T:\\LIB\\CS.LIB')


def ide31(archive, member, sha, module, source, when, extra, model='l', library=()):
    """A program of the Borland C++ 3.1 IDE, BC.EXE, with its own compiler and linker.
    library: C files that replace their modules in the run-time library first."""
    return dict(archive=archive, member=member, sha=sha, kit='BC31', module=module, cwd='D:\\XCLIBUR',
                files={f'D:\\XCLIBUR\\{module}.C': (source, when), 'D:\\XCLIBUR\\TURCBTRV.C': BTRV90, **extra},
                headers=('D:\\BORLANDC\\INCLUDE\\', HEADERS31), project=member.split('.')[0], library=library,
                options=[f'-m{model}', '-v', '-ID:\\BORLANDC\\INCLUDE', '-LC:\\LIB' if library else '-LT:\\LIB'])


WG = 'D:\\BC45\\INCLUDE;D:\\WGSERV\\SRC'
V6 = 'D:\\BC45\\INCLUDE;C:\\BBSV6\\SRC'
FIE95 = {'D:\\XCLIBUR\\XCLFIE95.H': ('INCLUDE/XCLFIE95.H', (1995, 1, 24, 22, 0, 0))}
REC95 = {f'D:\\XCLIBUR\\{f}': ('1995/' + f, (1995, 1, 1, 0, 0, 0))
         for f in ('BTRV.C', 'BTRV.H', 'XCLRECS.H', 'XCLPLEDT.H', 'XCLRDMSG.H')}
NFILE = {'D:\\BORLANDC\\INCLUDE\\_NFILE.H': ('1994/_NFILE.H', (1994, 1, 1, 0, 0, 0)),
         **{f'D:\\XCLIBUR\\{f}': ('1994/' + f, SOURCES30) for f in ('FILES.C', 'FILES2.C')}}
LOCAL = {'D:\\XCLIBUR\\TURCBTRV.C': BTRV90}
SHARED = {'D:\\BTRIEVE\\TURCBTRV.C': BTRV90}
V6H = {'C:\\BBSV6\\SRC\\XCLIBR.H': LIBR_APR, 'C:\\BBSV6\\SRC\\XCLFIEFS.H': FIEFS_H}
WGH = {'D:\\WGSERV\\SRC\\XCLIBR.H': LIBR_FEB, 'D:\\WGSERV\\SRC\\XCLFIEFS.H': FIEFS_H}

TARGETS = {
    'XCLUPD21': bc45(A211, 'XCLUPD21.EXE', '6d9fa76247385bdea021b30ce7e8c6437ee5cde01fee41852838d1fc1282da9c',
                     'XCLUPD21', 'WGSERV/XCLUPD21.C', (1996, 2, 27, 18, 30, 40), {**WGH, **SHARED},
                     cwd='D:\\BC45\\BIN', path='..\\..\\XCLIBUR\\', include=WG + ';D:\\BTRIEVE'),
    'RDMS1': bc45(A211, 'XCLRDMSG.EXE', '7ef1917202687579f2cfca86c3b1a35ea441e9268288a8ee194dfb196b516dae',
                  'XCLRDMSG', 'WGSERV/XCLRDMSG.C', (1996, 2, 27, 21, 40, 50), {**WGH, **LOCAL}, include=WG),
    'RDMS2': bc45(A211B, 'XCLRDMSG.EXE', 'a33fe1a26b24595df7a39b85e009ff743d31407ff27f213efdad1e0885d350b3',
                  'XCLRDMSG', 'BBSV6/XCLRDMSG.C', (1996, 4, 29, 18, 26, 32), {**V6H, **LOCAL}, include=V6),
    'XCLEDCTY': bc45(A211B, 'XCLEDCTY.EXE', '437a9f3df6bff3ed41b694b43de77d2303480dd204e30750b2984150163ddc33',
                     'EDITCITY', 'BBSV6/EDITCITY.C', (1996, 4, 29, 19, 28, 54), {**V6H, **LOCAL}, include=V6),
    'XCLEFIEF': bc45(A211B, 'XCLEFIEF.EXE', '7aefadca9e3e5cc9c9463a54eb0834670e9baadf4d38123840c095bc4f4f6088',
                     'EDITFIEF', 'BBSV6/EDITFIEF.C', (1996, 4, 29, 19, 37, 48), {**V6H, **SHARED},
                     include=V6 + ';D:\\BTRIEVE'),
    'FIEF96': bc45(A211, 'EDITFIEF.EXE', 'dcb37d9889359f3a33e3906b65151fff1a22c6578e5bbd934814790f3c15ddfe',
                   'EDITFIEF', 'WGSERV/EDITFIEF.C', (1995, 12, 28, 12, 0, 0), {**WGH, **LOCAL},
                   include=WG, options='', model='s', libs='EMU MATHS CS', link='/c /x'),
    'NEWFIEF': bc45(A211, 'NEWFIEF.EXE', '1a12af2a871fec39270830bc701654699914d9ca459b758e48dcc1a18967a84f',
                    'NEWFIEF', 'WGSERV/NEWFIEF.CPP', (1996, 1, 15, 21, 44, 32), SHARED,
                    include='D:\\BC45\\INCLUDE;D:\\BTRIEVE'),
    'QMAP96': bc45(A211, 'QUICKMAP.EXE', '4226cf4320843aab2225f9a47eae13a71b3ea6c467f43fbddbea9e76c1fc232c',
                   'QUICKMAP', 'WGSERV/QUICKMAP.C', (1996, 1, 11, 22, 57, 12), {**WGH, **LOCAL}, include=WG,
                   libs='GRAPHICS EMU MATHL CL'),
    'PLED1': bc45(A211, 'XCLPLEDT.EXE', '793cf77e15297a7b1562191e38a36dfdf4507c623df8bb311d63a4765415e82d',
                  'XCLPLEDT', 'WGSERV/XCLPLEDT.C', (1996, 3, 31, 13, 51, 8),
                  {'C:\\WGSERV\\SRC\\XCLIBR.H': LIBR_MAR, **SHARED},
                  include='D:\\BC45\\INCLUDE;C:\\WGSERV\\SRC;D:\\BTRIEVE'),
    'PLED2': bc45(A211B, 'XCLPLEDT.EXE', 'a95ebfc8f1f4f48eec218d49c77fca36883f3311073cbd6adbb3e8b2a039a301',
                  'XCLPLEDT', 'BBSV6/XCLPLEDT.C', (1996, 4, 29, 18, 24, 34),
                  {'C:\\BBSV6\\SRC\\XCLIBR.H': LIBR_APR, **SHARED}, include=V6 + ';D:\\BTRIEVE'),
    'EDITCITY': ide31(A211, 'EDITCITY.EXE', '75eb4ba901bc4fcba9c484a028f02d7885a77b293374cc8cd71180398a873d04',
                     'EDITCITY', '1995/EDITCITY.C', (1995, 1, 24, 23, 41, 46), FIE95),
    'FIEF95': ide31(A20, 'EDITFIEF.EXE', '283127bfe90488b3516f5fb6b7353f691acf1438afe98d53ca879de9e7fdb5e3',
                   'EDITFIEF', '1995/EDITFIEF.C', (1995, 1, 29, 23, 42, 36), FIE95),
    'QMAP94': ide31(A20, 'QUICKMAP.EXE', 'f9afcf687bb1def012d0b673d13a454c3583c75d693edda3f384f00f8af3c7e8',
                   'MANMAP', '1994/MANMAP.C', (1994, 10, 18, 21, 46, 22), {**FIE95, **NFILE}, model='h',
                    library=['FILES', 'FILES2']),
    'PLED95': bc31(A20, 'XCLPLEDT.EXE', '19d39a0c8a8be15da7f4575cfc9243a86db2943765a044ecf1d4e5954ff8aff0',
                   'XCLPLEDT', '1995/XCLPLEDT.C', (1995, 1, 1, 0, 0, 0), REC95, first=['BTRV']),
    'RDMS95': bc31(A20, 'XCLRDMSG.EXE', '8e792d0b7d77b5635aa86b6a8d77580b138e99c343440cd5b683e64dd4a837d2',
                   'XCLRDMSG', '1995/XCLRDMSG.C', (1995, 1, 1, 0, 0, 0), REC95, first=['BTRV']),
}


def dospath(root, name):
    return root / name[0] / name[3:].replace('\\', '/')


def put(root, name, data, when):
    p = dospath(root, name)
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(data)
    t = calendar.timegm(when)
    os.utime(p, (t, t))


def source(name):
    """A text of src/ as DOS had it: code page 437, CR LF."""
    return (SRC / name).read_text('utf-8').encode('cp437').replace(b'\n', b'\r\n')


def upper_name(obj):
    """THEADR, the first record of an object module, holds the source name BCC was given.  BCC.EXE 4.52
    writes it in lower case; the vendor's debug tables have it in capitals, as the IDE leaves it (the 3.1
    IDE does, see ide()).  This changes the letters of that name before the link and nothing else."""
    d = bytearray(obj.read_bytes())
    assert d[0] == 0x80
    n = d[3]
    d[4:4 + n] = bytes(d[4:4 + n]).upper()
    end = 3 + int.from_bytes(d[1:3], 'little')
    d[end - 1] = 0
    d[end - 1] = -sum(d[:end]) & 255
    obj.write_bytes(d)


def ide(t, work, kit):
    """Build with BC.EXE /b.  Its project file is a header, sections and an end mark; Borland's PRJCFG writes
    one with only the options and PRJCNVT one with only the list of files, so put them together."""
    home, project = dospath(work, t['cwd']), t['project']
    (home / 'FILES.TXT').write_bytes(f"{t['module']}.C\r\n".encode())
    (home / 'OPTIONS.CFG').write_bytes(''.join(x + '\r\n' for x in t['options']).encode())
    go = [t['cwd'][:2], 'cd ' + t['cwd'][2:]]
    lib = []
    if t['library']:                               # huge model: the data must go to DGROUP
        lib = [f"bcc -c -mh -zR_DATA -zTDATA -zSDGROUP -ID:\\BORLANDC\\INCLUDE {' '.join(m + '.C' for m in t['library'])}"
               ' > C:\\CCLIB.LOG', 'md C:\\LIB', 'copy T:\\LIB\\*.* C:\\LIB > nul',
               f"tlib C:\\LIB\\CH.LIB {' '.join(f'-+{m}.OBJ' for m in t['library'])} > C:\\TLIB.LOG"]
    dos.run(work, go + lib + ['prjcnvt FILES.TXT C:\\FILES.PRJ > nul', 'prjcfg OPTIONS.CFG C:\\OPTIONS.PRJ > nul'], kit)
    files, options = ((work / 'C' / f).read_bytes() for f in ('FILES.PRJ', 'OPTIONS.PRJ'))
    assert files[:32] == options[:32] and options[-4:] == b'\xff\xff\0\0'
    (home / (project + '.PRJ')).write_bytes(options[:-4] + files[32:])
    dos.run(work, go + [f'bc /b {project}.PRJ > C:\\BC.LOG', f'copy {project}.EXE C:\\OUT.EXE > nul'], kit, timeout=120)
    return work / 'C/BC.LOG'


def compile_link(t, work, kit):
    dos.run(work, [t['cwd'][:2], 'cd ' + t['cwd'][2:], t['compile'] + ' > C:\\CC.LOG', 'copy *.OBJ C:\\ > nul'], kit)
    for m in t['objs']:
        obj = work / 'C' / (m + '.OBJ')
        if not obj.exists():
            return work / 'C/CC.LOG'
        if ' -v' in t['compile']:                  # debug tables wanted
            upper_name(obj)
    dos.run(work, [t['link'] + ' > LINK.LOG'], kit)
    return work / 'C/LINK.LOG'


def build(name):
    t = TARGETS[name]
    work = BUILD / name
    shutil.rmtree(work, ignore_errors=True)
    (work / 'C').mkdir(parents=True)
    (work / 'D').mkdir()
    for path, (file, when) in t['files'].items():
        put(work, path, source(file), when)
    root, when = t['headers']
    for h in (KITS / t['kit'] / 'INCLUDE').glob('*.H'):
        if root + h.name not in t['files']:
            put(work, root + h.name, h.read_bytes(), when)
    dospath(work, t['cwd']).mkdir(parents=True, exist_ok=True)
    log = (ide if 'project' in t else compile_link)(t, work, KITS / t['kit'])
    exe = work / 'C/OUT.EXE'
    if not exe.exists():
        return log.read_text('latin1')
    out = OUT / name / t['member']
    out.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(exe, out)


def reference(name):
    t = TARGETS[name]
    p = REF / name / t['member']
    p.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(GAMES / t['archive']) as z:
        m, = [i for i in z.namelist() if i.upper().rsplit('/', 1)[-1] == t['member']]
        p.write_bytes(z.read(m))
    return p


def main():
    args = [a for a in sys.argv[1:] if a != '--keep']
    names = args or list(TARGETS)
    if not args:
        for d in (BUILD, OUT, REF):
            shutil.rmtree(d, ignore_errors=True)
    with concurrent.futures.ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        errors = dict(zip(names, pool.map(build, names)))
    good = 0
    for name in names:
        t = TARGETS[name]
        ref, out = reference(name), OUT / name / t['member']
        sha = hashlib.sha256(ref.read_bytes()).hexdigest()
        assert sha == t['sha'], f'{ref}: not the expected release'
        if errors[name]:
            print(f'{name:9} FAILED TO BUILD\n{errors[name]}')
            continue
        same = subprocess.run(['cmp', '-s', str(ref), str(out)]).returncode
        good += same == 0
        mine = hashlib.sha256(out.read_bytes()).hexdigest()
        print(f'{name:9} {t["member"]:13} {ref.stat().st_size:6} {out.stat().st_size:6}  cmp -s: {same}  {mine}'
              + ('' if same == 0 else f'\n{"":24} wanted {"":20} {sha}'))
    print(f'{good} of {len(names)} identical')
    if '--keep' not in sys.argv and not args:
        shutil.rmtree(BUILD, ignore_errors=True)
    return 0 if good == len(names) else 1


if __name__ == '__main__':
    sys.exit(main())
