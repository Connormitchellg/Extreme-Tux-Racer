#!/usr/bin/env bash
set -euo pipefail

# Local Linux / Ubuntu / SteamOS AppImage build script
autoreconf -fi -I m4
./configure --prefix=/usr
make -j"$(nproc)"
rm -rf AppDir
make DESTDIR="$PWD/AppDir" install

if [ ! -f linuxdeploy-x86_64.AppImage ]; then
  curl -fSL -o linuxdeploy-x86_64.AppImage \
    https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
  chmod +x linuxdeploy-x86_64.AppImage
fi

APPIMAGE_EXTRACT_AND_RUN=1 \
OUTPUT="ExtremeTuxRacer-SplitScreen-x86_64.AppImage" \
./linuxdeploy-x86_64.AppImage \
  --appdir AppDir \
  --desktop-file AppDir/usr/share/applications/net.sourceforge.extremetuxracer.desktop \
  --icon-file AppDir/usr/share/pixmaps/etr.png \
  --output appimage

chmod +x ExtremeTuxRacer-SplitScreen-x86_64.AppImage
echo "Built: $PWD/ExtremeTuxRacer-SplitScreen-x86_64.AppImage"
