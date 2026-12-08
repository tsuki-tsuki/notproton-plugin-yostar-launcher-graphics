# Yostar JP launcher DXMT plan

Approved scope: stock NotProton >=1.3.0, per-game opt-in, Rosetta D3DMetal session, case-insensitive .../YostarGames/*_JP_Gamelauncher/*_JP_Gamelauncher.exe paths (matching folder and executable stems to exclude uninstallers). Matching launcher processes use DXMT; games and other processes retain D3DMetal. No general backend selector or NotProton changes.

Approach: reuse early Rosetta getenv interposition with Windows image matching; keep CX_GRAPHICS_BACKEND unchanged in environment. Ship x86_64 dylib so stock architecture checks exclude FEX. Standard inject/requires/env/graphics_backends descriptor, same install destination replaces obsolete custom descriptor. No hardcoded user shortcut IDs or installation paths.

- [x] Write and run failing allowlist/gating tests.
- [x] Implement narrow routing and standard descriptor; update build, installer text and README.
- [x] Verify real Wine startup imports and child backend using named test executables, disabled/non-target cases, both installed Rosetta runners, and descriptor parser; package and independent review.

Review focus: initial getenv timing, Electron same-name subprocesses, exact name boundary, preserving child environment, missing backend paths, supported runner ABI.

User steering: replace the three-name allowlist with the YostarGames path pattern.
Investigation: raw CrossOver Preview wine lacks allow-dyld-environment-variables; injection tests must use NotProton-prepared runners, as stock game launches do.

Verification: policy regression tests failed before np_yostar_dxmt existed and after the glob steering against the old allowlist; passed after implementation. Final Wine probe suites passed on NotProton-prepared crossover-26.3.0.39832 and crossover-27.0.0.41303-fex (Rosetta loader): all three installed launcher paths and Future_JP_Gamelauncher route to DXMT, children retain D3DMetal; disabled, game/uninstaller images and other session backends remain unchanged. Both DXGI and D3D11 fingerprints were checked with a startup D3D11 import. No real game executables were launched.

NotProton 1.3.0 descriptor parser accepted the packaged descriptor. Signed x86_64 artifact and release archive verified. Independent reviewer found no confirmed issues. Remaining limit: actual launcher/game rendering, updater behavior and future runner startup changes are not validated by these DLL-selection probes. No NotProton source modifications or live plugin installation were performed.
