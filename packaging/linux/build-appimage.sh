#!/usr/bin/env bash
# Builds an AppImage. Requires: Qt 6 (qmake6 or QMAKE env), cmake, ninja, and the linuxdeploy tools
#   https://github.com/linuxdeploy/linuxdeploy  +  linuxdeploy-plugin-qt  (both on PATH)
# Usage: packaging/linux/build-appimage.sh [path-to-qmake6]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"

export QMAKE="${1:-${QMAKE:-$(command -v qmake6 || command -v qmake)}}"
export VERSION="$(sed -n 's/^project(MediaPlayer VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)"

rm -rf build-appimage AppDir
cmake -S . -B build-appimage -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DMEDIAPLAYER_BUILD_TESTS=OFF
cmake --build build-appimage
DESTDIR="$ROOT/AppDir" cmake --install build-appimage

# The Qt plugin bundles the multimedia backend plugins together with the libraries.
export EXTRA_PLATFORM_PLUGINS="libqwayland-generic.so;libqwayland-egl.so"
linuxdeploy --appdir AppDir --plugin qt \
  --desktop-file AppDir/usr/share/applications/MediaPlayer.desktop \
  --icon-file packaging/icons/mediaplayer-256.png \
  --output appimage
