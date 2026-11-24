# NotProton Launcher Graphics

Use a separate graphics backend for Compatibility → Launch Executable. The child game keeps the session's normal backend. This is a generic injected plugin, not a game-fix catalog.

Requires NotProton's `feat/launcher-graphics-plugin` changes based on `plugin-pt3`. Those changes provide `type = graphics_backend`, `context = launch_executable`, and `NOTPROTON_LAUNCH_EXECUTABLE`. The plugin consumes `NOTPROTON_LAUNCHER_GRAPHICS` without changing `CX_GRAPHICS_BACKEND`.

## Build and install

Run `make test build`, then `./install.sh` when ready to install. The build produces an ad-hoc signed universal ARM64/x86_64 dylib. Restart Steam, configure an `.exe` under Launch Executable, and choose Launcher Graphics Backend. Automatic is the default and applies no override. The setting is per game; there is no global toggle.

The choices come from the selected runner's Graphics list. FEX excludes D3DMetal. A missing executable disables the dropdown, including when a saved override remains. Batch files are disabled: a batch script runs inside cmd.exe and does not identify a separate launcher process.

The installer writes to `~/Library/Application Support/notproton/plugins/`. Remove `45-launcher-graphics.conf` and the `launcher-graphics` subdirectory to uninstall. `NOTPROTON_SUPPORT_DIR` can redirect installation for packaging tests.

## How it works

Rosetta uses dyld interposition for CrossOver's early backend lookup. FEX uses plugin-pt3's patched ntdll → npload loader, then prepends a process-local backend DLL directory before graphics imports resolve. It updates the launcher's active-backend label without altering the requested session backend. The child resolves that session backend independently.

Matching resolves the Windows image through the prefix's drive mappings and compares file identity with the configured Unix executable. Different files with the same basename do not match. Missing paths, invalid choices, absent backend directories and unsupported architectures fail closed.

## Validation

`make test` checks backend policy, image matching, quoted paths, symlinks and UTF-16 conversion. `tests/integration.py RUNTIME PREFIX rosetta|fex` checks actual DXGI/D3D11 DLL fingerprints in a launcher and child, including a startup D3D11 import, both routing directions, Automatic, and missing context. It requires an initialized disposable prefix under `/tmp`; FEX also requires plugin-pt3's npload.so in the prefix's Steam directory.

Validated during development: CrossOver 26.3.0.39832 Rosetta and Preview 27.0.0.41303 FEX, WineD3D/DXMT routing. These are DLL-loading probes, not rendering or real-game compatibility tests. DXVK, D3DMetal, 32-bit guests, helper subprocesses and forced CodeWeavers compatibility rules need further runtime coverage. A launcher that delegates its UI to another executable needs that actual executable configured; the override intentionally does not cover an entire process tree.

GPL-3.0-only; see LICENSE. No MacGameFix code or binaries are bundled.
