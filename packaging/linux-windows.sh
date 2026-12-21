#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(cat VERSION)
[[ $v =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
deps=${DEPS:-/tmp/stand}
mkdir -p dist
for suffix in Windows-x64.zip Linux-x64.tar.gz macOS-universal.zip; do
  cp "Downloads/Madera-$suffix" "dist/Madera-$v-$suffix"
done
uv run Source/vendor/pulso/common/tools/package_clap.py . --product Madera --platform linux
uv run Source/vendor/pulso/common/tools/package_clap.py . --product Madera --platform windows
makensis -V2 "-DVERSION=$v" "-DSDL_DLL=$(realpath "$deps/win/SDL2.dll")" packaging/windows.nsi

root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
chmod 755 "$root"
mkdir -p "$root"/{DEBIAN,usr/lib/madera-claves/vst3,usr/share/doc/madera}
install -m755 packaging/debian/config "$root/DEBIAN/"
sh Source/vendor/pulso/common/tools/build/debian/hooks.sh "$root" Madera madera-claves "$v"
install -m644 packaging/debian/templates "$root/DEBIAN/"
cat > "$root/DEBIAN/control" <<CONTROL
Package: madera-claves
Version: $v
Section: sound
Priority: optional
Architecture: amd64
Maintainer: Madera contributors <100535891+lambdawalker@users.noreply.github.com>
Depends: debconf, libc6, libstdc++6, libgcc-s1, libasound2t64 | libasound2, libx11-6, libx11-xcb1, libxcb1, libxext6, libxrandr2, libcairo2
Description: Madera physical modeling claves instrument
 Standalone application and stereo and multi-output VST3 and CLAP plug-ins.
CONTROL
mkdir -p "$root/usr/bin"
install -Dm755 Source/standalone/out/Madera "$root/usr/lib/madera-claves/Madera"
install -Dm644 "$deps/linux/libSDL2-2.0.so" "$root/usr/lib/madera-claves/libSDL2-2.0.so.0"
ln -s ../lib/madera-claves/Madera "$root/usr/bin/madera"
install -Dm644 packaging/madera.desktop "$root/usr/share/applications/madera.desktop"
cp -r bin/{Madera,MaderaMulti}-"$v".vst3 "$root/usr/lib/madera-claves/vst3/"
cp Source/{fit1.txt,calibrate.py,standalone/PLAY.txt} "$root/usr/share/doc/madera/"
notices="$root/usr/share/doc/madera/copyright"
cat Source/standalone/out/Madera.app/Contents/Resources/Notices.txt > "$notices"
for license in Source/DPF/LICENSE Source/DPF/dgl/src/pugl-upstream/COPYING Source/vendor/{bx,bgfx,bimg}/LICENSE; do
  printf '\n%s\n' "$license" >> "$notices"
  cat "$license" >> "$notices"
done
mkdir -p "$root/usr/lib/clap"
cp bin/{Madera,MaderaMulti}-"$v".clap "$root/usr/lib/clap/"
dpkg-deb --root-owner-group --build "$root" "dist/Madera-${v}-Linux-amd64.deb"
uv run -m zipfile -c "dist/Madera-$v-Linux-VST3.zip" bin/{Madera,MaderaMulti}-"$v".vst3 "$notices" Source/{fit1.txt,calibrate.py,standalone/PLAY.txt}
