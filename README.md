# Yostar JP Launcher Graphics Plugin

An opt-in plugin for the Yostar JP Windows releases of **Stella Sora**, **Blue
Archive** and **Azur Promilia**, added to Steam as **non-Steam games**. It pins
the launcher graphics backend to **DXMT** while the game keeps **D3DMetal**.

Requires **NotProton 1.3.0 or newer**, a CrossOver runner with **D3DMetal**
selected for the game. Both Rosetta and ARM64 FEX are supported. FEX requires
a recent CrossOver Preview runner that supplies ARM64 D3DMetal and DXMT, plus
NotProton’s FEX plugin loader.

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
select a Rosetta or supported FEX NotProton runner and **D3DMetal**, then enable
**Use DXMT for Yostar JP launchers**.
The toggle appears with D3DMetal selected and defaults to off. The runner must
include DXMT's `dxgi.dll` and `d3d11.dll` for its native architecture
(`x86_64-windows` on Rosetta, `aarch64-windows` on FEX); if either is missing the
plugin leaves the backend unchanged. The plugin dylib contains both x86_64 and
arm64 code.

`make release` produces `dist/notproton-plugin-yostar-launcher-dxmt.zip`; extract
it into `~/Library/Application Support/notproton` to install the same files.

The installer writes the descriptor to `plugins/45-launcher-graphics.conf` and
the dylib to `plugins/launcher-graphics/` under NotProton's support directory.
`NOTPROTON_SUPPORT_DIR` redirects installation for staging. Remove that descriptor
and dylib directory to uninstall.

## Restrict the plugin to your non-Steam shortcuts

The public descriptor has no hardcoded AppID filter because non-Steam shortcut
IDs are specific to your Steam setup. Add an `apps` entry for each of your Yostar
JP shortcuts to show this plugin only for those targets. The launcher path match
and D3DMetal requirement still apply; an AppID entry does not override them.

### Find each shortcut's AppID

1. Launch the shortcut once through NotProton so its launcher metadata exists,
   then close it.
2. In Finder, choose **Go → Go to Folder…** and enter:

   ```text
   ~/Library/Application Support/notproton/launchers/
   ```

3. Open the numbered folders and find the generated `.app` with your shortcut's
   name. The number of its **containing folder** is the compatibility AppID to use.
   For example, this illustrative path means the AppID is `2784519306`:

   ```text
   ~/Library/Application Support/notproton/launchers/2784519306/Blue Archive JP.app
   ```

4. Repeat for your Stella Sora and Azur Promilia JP shortcuts. If you already know
   the prefix location, the numeric folder in `steamapps/compatdata/<AppID>/pfx`
   is the same ID. You can also confirm it from the `app_id=...` line in
   `notproton-run.log`, next to that prefix's `pfx` folder.

Use the compatibility AppID, rather than the longer number in a non-Steam
shortcut's `steam://rungameid/...` URL. Keep your existing shortcuts: recreating
one may assign a different ID, in which case update its filter entry.

### Add the AppIDs to the installed descriptor

Quit Steam and open this file in a text editor:

```text
~/Library/Application Support/notproton/plugins/45-launcher-graphics.conf
```

For example, open it in TextEdit from Terminal:

```sh
open -e "$HOME/Library/Application Support/notproton/plugins/45-launcher-graphics.conf"
```

The descriptor field is named **`apps`**. Append one line per shortcut inside the
existing `[NOTPROTON_YOSTAR_LAUNCHER_DXMT]` section, keeping all its other settings.
The installed file currently contains one section, so these lines can go at its
end. Do not create another copy of the section header.

```ini
# Made-up example IDs: replace every number with an AppID from your own setup.
apps = 2784519306
apps = 3198726405
apps = 3679041285
```

These entries allow any of the three listed AppIDs; they do not require all three
to be running. Save the file, restart Steam, and enable **Use DXMT for Yostar JP
launchers** on each matching shortcut with a supported runner and D3DMetal selected.
To remove a target from the filter, delete its `apps` line. Removing every `apps`
line restores the default behavior with no AppID filter.

This edits your installed descriptor, not the repository's template. Running the
installer again or extracting a newer plugin ZIP over it replaces the file, so
keep a copy of your `apps` lines and reapply them after an update.

## How it works

A standard `inject = 1` / `requires` descriptor loads the dylib through NotProton's
released plugin system. On Rosetta, early dyld interposition answers CrossOver's
`getenv("CX_GRAPHICS_BACKEND")` lookup with `dxmt` only in matching launcher
processes. On FEX, NotProton’s native plugin loader attaches the dylib before
the guest imports graphics DLLs; the plugin uses Wine’s `prepend_dll_path` export
to put DXMT first for matching launchers. If that export is unavailable, it
leaves routing unchanged. It reads the Windows image path from Wine's process
parameters.
It never changes the session's Unix or Windows backend environment, so child
game processes independently resolve D3DMetal. Other session backends are untouched.

This is process-specific graphics routing, not mixed graphics backends inside
one process. It does not patch game files or Wine files on disk.

## Verification

`make test` checks the path policy, case and separator handling, opt-in and
D3DMetal gates, exclusions, and UTF-16 decoding. `make build` builds and ad-hoc
signs the universal x86_64/arm64 dylib.

```sh
python3 tests/integration.py /path/to/notproton/runners/build/CrossOver
```

Use a **NotProton-prepared** runner; raw CrossOver executables may discard dyld
injection variables. For FEX, the test uses the installed NotProton
`bridge/npload.so` (override its location with `NP_NPLOAD_PATH`) and the runner’s
patched ntdll to exercise late plugin loading. It explicitly selects FEX rather
than CrossArch. The integration test creates and cleans a disposable prefix,
launches probes using each Yostar launcher path, and checks DXGI/D3D11 fingerprints
for both startup imports and a child game. It checks disabled and nonmatching
cases and preservation of the inherited backend environment. Logs remain in
`build/integration-*`. DLL selection tests do not establish real-game rendering
or launcher update compatibility.

GPL-3.0-only; see LICENSE. No graphics translation binaries are bundled.

## Releases

The current version is **0.1.1**, recorded in `VERSION`. Push a matching stable
`vMAJOR.MINOR.PATCH` tag (for example, `v0.1.1`) to run the release workflow.
It checks the tag against `VERSION`, runs `make test release`, and publishes the
ZIP with direct commit changes plus GitHub's generated pull request notes.
For a local notes preview, run:

```sh
python3 scripts/release-notes.py v0.1.1 --repo tsuki-tsuki/notproton-plugin-yostar-launcher-graphics --ref HEAD --output build/release-notes.md
```
