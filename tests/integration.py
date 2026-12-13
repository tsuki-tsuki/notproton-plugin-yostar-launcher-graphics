#!/usr/bin/env python3
"""Real Rosetta/FEX Wine startup-import/child routing test in a disposable prefix.
Usage: python3 tests/integration.py CROSSOVER_ROOT
"""
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
runtime = Path(sys.argv[1]).resolve()
fex = (runtime / 'lib/wine/aarch64-unix/wine.app/Contents/MacOS/wine').is_file()
architecture = 'aarch64' if fex else 'x86_64'
loader = runtime / ('lib/wine/aarch64-unix/wine.app/Contents/MacOS/wine' if fex else 'lib/wine/x86_64-unix/wine')
server = runtime / ('bin/wineserver-arm64' if fex else 'bin/wineserver')
if not server.exists():
    server = runtime / 'bin/wineserver-x86'
metal = next((runtime / x for x in ('lib/apple_gptk3', 'lib64/apple_gptk', 'lib/apple_gptk')
              if (runtime / x / f'wine/{architecture}-windows/d3d11.dll').is_file()), None)
assert metal, 'Runner must supply D3DMetal'
entitlements = subprocess.run(['codesign', '-d', '--entitlements', '-', str(loader)], capture_output=True, text=True, check=True)
assert fex or 'allow-dyld-environment-variables' in entitlements.stdout + entitlements.stderr, 'Use a NotProton-prepared runner with dyld injection enabled'

def image_size(backend, dll):
    folder = metal / 'wine' if backend == 'd3dmetal' else runtime / 'lib/dxmt'
    data = (folder / f'{architecture}-windows' / dll).read_bytes()
    pe = struct.unpack_from('<I', data, 60)[0]
    return f'{struct.unpack_from("<I", data, pe + 80)[0]:08x}'

with tempfile.TemporaryDirectory(prefix='np-yostar-', dir='/private/tmp') as directory:
    work = Path(directory)
    env = {k: v for k, v in os.environ.items() if not k.startswith(('DYLD_', 'NOTPROTON_', 'STEAM_', 'YOSTAR_'))}
    env.update(WINEPREFIX=str(work / 'pfx'), CX_ROOT=str(runtime),
               CX_HOME=str(work / 'cxhome'), WINESERVER=str(server), WINELOADER=str(loader),
               CX_GRAPHICS_BACKEND='d3dmetal', CX_GRAPHICS_BACKEND_VERSION='3' if metal.name.endswith('3') else '2',
               WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree,mshtml=')
    if fex: env['CX_X86_EMULATOR'] = 'fex'
    try:
        boot = subprocess.run([loader, 'wineboot', '-u'], env=env, timeout=90, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        assert boot.returncode == 0, boot.stdout.decode(errors='replace')
        if fex:
            steam = work / 'pfx/drive_c/Program Files (x86)/Steam'
            steam.mkdir(parents=True, exist_ok=True)
            npload = Path(os.environ.get('NP_NPLOAD_PATH', str(Path.home() / 'Library/Application Support/notproton/bridge/npload.so')))
            shutil.copy2(npload, steam / 'npload.so')
        probe = work / 'probe.exe'
        subprocess.run(['x86_64-w64-mingw32-gcc', str(root / 'tests/probe.c'), '-ld3d11', '-o', str(probe)], check=True)
        shutil.copy2(probe, work / 'game.exe')
        env['NOTPROTON_PLUGIN_LIBS' if fex else 'DYLD_INSERT_LIBRARIES'] = str(root / 'build/launcher-graphics.dylib')
        env['WINEDEBUG'] = '+loaddll'
        cases = [
            ('StellaSora_JP_Gamelauncher.exe', '1', 'd3dmetal', ('dxmt', 'd3dmetal')),
            ('BlueArchive_JP_Gamelauncher.exe', '1', 'd3dmetal', ('dxmt', 'd3dmetal')),
            ('AZUPRO_JP_Gamelauncher.exe', '1', 'd3dmetal', ('dxmt', 'd3dmetal')),
            ('Future_JP_Gamelauncher.exe', '1', 'd3dmetal', ('dxmt', 'd3dmetal')),
            ('BlueArchive_JP_Gamelauncher.exe', '0', 'd3dmetal', ('d3dmetal', 'd3dmetal')),
            ('BlueArchive.exe', '1', 'd3dmetal', ('d3dmetal', 'd3dmetal')),
            ('Uninstall AZUPRO_JP_Gamelauncher.exe', '1', 'd3dmetal', ('d3dmetal', 'd3dmetal')),
            ('StellaSora_JP_Gamelauncher.exe', '1', 'dxmt', ('dxmt', 'dxmt')),
        ]
        logs = root / 'build' / ('integration-' + runtime.parent.name.replace(' ', '_'))
        logs.mkdir(exist_ok=True)
        for index, (name, enabled, requested, expected) in enumerate(cases):
            folder = work / 'YostarGames' / name.removesuffix('.exe').removeprefix('Uninstall ')
            folder.mkdir(parents=True, exist_ok=True)
            launcher = folder / name
            shutil.copy2(probe, launcher)
            shutil.copy2(probe, folder / 'game.exe')
            env.update(YOSTAR_LAUNCHER_DXMT=enabled, CX_GRAPHICS_BACKEND=requested)
            log = logs / f'{index}.log'
            with log.open('w') as out:
                subprocess.run([loader, str(launcher)], env=env, stdout=out, stderr=out, timeout=60, check=True)
            text = log.read_text()
            for role, backend in zip(('parent', 'child'), expected):
                assert f'{role} requested={requested}' in text, (name, role, 'inherited backend changed')
                for dll in ('dxgi.dll', 'd3d11.dll'):
                    match = re.search(r'^' + role + ' ' + re.escape(dll) + r'=.*image=([0-9a-f]+)', text, re.M | re.I)
                    assert match and match[1] == image_size(backend, dll), (name, role, backend, dll, str(log))
            print(f'PASS {name} enabled={enabled} session={requested}: launcher={expected[0]}, child={expected[1]}', flush=True)
    finally:
        subprocess.run([server, '-k'], env=env, timeout=10)
        subprocess.run([server, '-w'], env=env, timeout=10)
