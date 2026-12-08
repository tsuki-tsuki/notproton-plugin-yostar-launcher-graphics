#!/bin/sh
set -eu
cd "$(dirname "$0")"
make build
support="${NOTPROTON_SUPPORT_DIR:-$HOME/Library/Application Support/notproton}"
mkdir -p "$support/plugins/launcher-graphics"
install -m 755 build/launcher-graphics.dylib "$support/plugins/launcher-graphics/launcher-graphics.dylib"
install -m 644 launcher-graphics.conf "$support/plugins/45-launcher-graphics.conf"
printf 'Installed Yostar JP launcher DXMT plugin. Restart Steam to refresh plugin descriptors.\n'
