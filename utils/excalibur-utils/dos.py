"""Run a DOS batch file headless in DOSBox Staging.

C: and D: are directories of the work directory, T: is the compiler's kit (read only).
The clock of DOSBox is the host's in UTC, so file times come out as they were set."""
import os
import subprocess
from pathlib import Path

CONF = """[sdl]
output=texture
[dosbox]
memsize=16
startup_verbosity=quiet
[cpu]
core=dynamic
cputype=386
cpu_cycles=max
cpu_cycles_protected=max
[mixer]
nosound=true
[dos]
ver=6.0
"""


def run(work, lines, kit, timeout=600):
    """lines: the batch file's lines; it starts in C:\\. Programs log to files in work/C."""
    work = Path(work).resolve()
    state = work / 'DBX'
    state.mkdir(exist_ok=True)
    conf = state / 'dosbox.conf'
    conf.write_text(CONF)
    (work / 'C/RUN.BAT').write_bytes(('@echo off\r\npath t:\\bin\r\nset TEMP=C:\\\r\nset TMP=C:\\\r\n'
                                      + '\r\n'.join(lines) + '\r\n').encode('ascii'))
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', TZ='UTC')
    env.pop('DISPLAY', None)
    env.pop('WAYLAND_DISPLAY', None)
    for kind in ('CONFIG', 'STATE', 'CACHE', 'DATA'):
        q = state / ('xdg-' + kind.lower())
        q.mkdir(exist_ok=True)
        env['XDG_' + kind + '_HOME'] = str(q)
    args = ['timeout', str(timeout), 'dosbox-staging', '-conf', str(conf), '-noprimaryconf',
            '-c', f'mount t "{Path(kit).resolve()}" -ro', '-c', f'mount d "{work}/D"',
            '-c', f'mount c "{work}/C"', '-c', 'c:', '-c', 'call run.bat', '-c', 'exit']
    with (state / 'dosbox.log').open('w') as f:
        return subprocess.run(args, env=env, stdout=f, stderr=subprocess.STDOUT).returncode
