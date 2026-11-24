#!/usr/bin/env python3
"""Optional integration test. Requires a disposable, initialized prefix under /tmp.
Usage: python3 tests/integration.py RUNTIME PREFIX rosetta|fex
FEX prefix must contain plugin-pt3's npload.so and use its patched ntdll.
"""
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
runtime, prefix = (Path(x).resolve() for x in sys.argv[1:3])
mode = sys.argv[3]
assert mode in ('rosetta', 'fex')
assert prefix.is_relative_to(Path('/private/tmp')), 'Use only a disposable /tmp prefix'
assert (prefix / 'system.reg').exists(), 'Initialize the test prefix first'
subprocess.run(['make', 'build'], cwd=root, check=True)
work = root / 'build' / ('integration-' + mode)
work.mkdir(parents=True, exist_ok=True)
launcher = work / 'launcher.exe'
subprocess.run(['x86_64-w64-mingw32-gcc', str(root / 'tests/probe.c'), '-ld3d11', '-o', str(launcher)], check=True)
shutil.copy2(launcher, work / 'game.exe')
fex = mode == 'fex'
loader = runtime / ('lib/wine/aarch64-unix/wine.app/Contents/MacOS/wine' if fex else 'lib/wine/x86_64-unix/wine')
server = runtime / ('bin/wineserver-arm64' if fex else 'bin/wineserver')
arch = 'aarch64-windows' if fex else 'x86_64-windows'

def image_size(backend, dll):
    file = runtime / 'lib' / ('wine' if backend == 'wined3d' else backend) / arch / dll
    b = file.read_bytes()
    pe = struct.unpack_from('<I', b, 60)[0]
    return f'{struct.unpack_from("<I", b, pe + 80)[0]:08x}'

for label, default, override, target, expected in [
    ('forward', 'dxmt', 'wined3d', str(launcher), ('wined3d', 'dxmt')),
    ('reverse', 'wined3d', 'dxmt', str(launcher), ('dxmt', 'wined3d')),
    ('automatic', 'dxmt', '', str(launcher), ('dxmt', 'dxmt')),
    ('missing-context', 'dxmt', 'wined3d', '', ('dxmt', 'dxmt')),
]:
    env = dict(os.environ, WINEPREFIX=str(prefix), CX_ROOT=str(runtime),
               CX_HOME=str(work / 'cxhome'), WINESERVER=str(server), WINELOADER=str(loader),
               CX_GRAPHICS_BACKEND=default, NOTPROTON_LAUNCHER_GRAPHICS=override,
               NOTPROTON_LAUNCH_EXECUTABLE=target, WINEDEBUG='+loaddll', WINEDLLOVERRIDES='mscoree,mshtml=')
    env.pop('DYLD_INSERT_LIBRARIES', None)
    env.pop('NOTPROTON_PLUGIN_LIBS', None)
    key = 'NOTPROTON_PLUGIN_LIBS' if fex else 'DYLD_INSERT_LIBRARIES'
    env[key] = str(root / 'build/launcher-graphics.dylib')
    log = work / (label + '.log')
    with log.open('w') as out:
        subprocess.run([str(loader), str(launcher)], env=env, stdout=out, stderr=out, timeout=60, check=True)
    text = log.read_text()
    for role, backend in zip(('parent', 'child'), expected):
        for dll in ('dxgi.dll', 'd3d11.dll'):
            match = re.search(r'^' + role + ' ' + re.escape(dll) + r'=.*image=([0-9a-f]+)', text, re.M | re.I)
            assert match and match[1] == image_size(backend, dll), (label, role, dll, str(log))
    print(f'PASS {mode} {label}: launcher={expected[0]}, child={expected[1]}')
