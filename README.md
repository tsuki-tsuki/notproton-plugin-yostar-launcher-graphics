# Yostar JP Launcher Graphics Plugin

> [!IMPORTANT]
> This replaces the earlier general **Launcher Graphics Backend** plugin with the
> **Yostar JP Launcher Graphics Plugin**. It is now targeted at the Yostar JP
> Windows releases of Stella Sora, Blue Archive and Azur Promilia added to Steam
> as **non-Steam games**. The launcher backend is pinned to **DXMT**, while the
> game uses the session's **D3DMetal** backend. The general backend dropdown and
> separate Launch Executable integration have been removed; old dropdown settings
> do not carry over. Enable the new per-game toggle after upgrading.

An opt-in plugin for **NotProton 1.3.0 or newer**. With a Rosetta CrossOver runner
and **D3DMetal** selected for the game, it routes Yostar JP launcher processes
through **DXMT**. The game keeps D3DMetal. No custom NotProton build is required.

The match is case insensitive, accepts Windows or Unix path separators, and
recognizes this path shape anywhere on a drive:

```text
.../YostarGames/*_JP_Gamelauncher/*_JP_Gamelauncher.exe
```

The folder and executable must have the same stem. This covers the installed
Stella Sora, Blue Archive JP and Azur Promilia JP launchers and their same-image
Electron GPU/renderer subprocesses. It excludes uninstallers, nested resource
helpers and the game executables. Installations outside `YostarGames` do not
match. No user-specific Steam shortcut IDs or absolute game paths are bundled.

## Build and install

```sh
make test build
./install.sh
```

Add the Yostar JP **launcher executable** as a non-Steam game in Steam. Use it
as the shortcut's main executable; no separate **Launch Executable** override
is needed. The launcher starts the installed game normally.

Restart Steam after installation. In that shortcut's **Properties → Compatibility**,
select a Rosetta NotProton runner and **D3DMetal**, then enable
**Use DXMT for Yostar JP launchers**.
The toggle appears with D3DMetal selected and defaults to off. The runner must
include DXMT's x86_64 `dxgi.dll` and `d3d11.dll`; if either is missing the plugin
leaves the backend unchanged. FEX is outside this plugin's scope; the library
contains only x86_64 code and NotProton's architecture check rejects it there.

`make release` produces `dist/notproton-plugin-yostar-launcher-dxmt.zip`; extract
it into `~/Library/Application Support/notproton` to install the same files.

The installer replaces the previous generic launcher's descriptor at
`plugins/45-launcher-graphics.conf` and its dylib under `plugins/launcher-graphics/`.
The old `NOTPROTON_LAUNCHER_GRAPHICS` dropdown setting is no longer consumed;
enable the new toggle per game. `NOTPROTON_SUPPORT_DIR` redirects installation
for staging. Remove that descriptor and dylib directory to uninstall.

## How it works

A standard `inject = 1` / `requires` descriptor loads the dylib through NotProton's
released plugin system. Early dyld interposition answers CrossOver's
`getenv("CX_GRAPHICS_BACKEND")` lookup with `dxmt` only in matching launcher
processes. It reads the Windows image path from Wine's process parameters.
It never changes the session's Unix or Windows backend environment, so child
game processes independently resolve D3DMetal. Other session backends are untouched.

This is process-specific graphics routing, not mixed graphics backends inside
one process. It does not patch game files or Wine files on disk.

## Verification

`make test` checks the path policy, case and separator handling, opt-in and
D3DMetal gates, exclusions, and UTF-16 decoding. `make build` builds and ad-hoc
signs the Rosetta dylib.

```sh
python3 tests/integration.py /path/to/notproton/runners/build/CrossOver
```

Use a **NotProton-prepared** runner; raw CrossOver executables may discard dyld
injection variables. The integration test creates and cleans a disposable prefix,
launches probes using each Yostar launcher path, and checks DXGI/D3D11 fingerprints
for both startup imports and a child game. It checks disabled and nonmatching
cases and preservation of the inherited backend environment. Logs remain in
`build/integration-*`. DLL selection tests do not establish real-game rendering
or launcher update compatibility.

GPL-3.0-only; see LICENSE. No graphics translation binaries are bundled.

## Releases

The current version is **0.1.0**, recorded in `VERSION`. Push a matching stable
`vMAJOR.MINOR.PATCH` tag (for example, `v0.1.0`) to run the release workflow.
It checks the tag against `VERSION`, runs `make test release`, and publishes the
ZIP with direct commit changes plus GitHub's generated pull request notes.
For a local notes preview, run:

```sh
python3 scripts/release-notes.py v0.1.0 --repo tsuki-tsuki/notproton-plugin-yostar-launcher-graphics --ref HEAD --output build/release-notes.md
```
