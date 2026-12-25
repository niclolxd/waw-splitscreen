#!/bin/sh
# package.sh VERSION: builds the mod and makes build/release/waw-splitscreen-VERSION.zip (to copy by hand) and
# waw-splitscreen-setup-VERSION.exe (the same as one setup program). Stops when test commands or private paths are inside.
set -e
VER=${1:?usage: package.sh VERSION}
cd "$(dirname "$0")/.."
sh build.sh
R=build/release/waw-splitscreen-$VER
mkdir -p "$R"
rm -f "$R.zip"
cp build/wawss.exe build/wawss.dll "$R/"
cp packaging/README.txt "$R/README.txt"
(cd "$R" && /c/Windows/System32/tar.exe -a -c -f "../waw-splitscreen-$VER.zip" wawss.exe wawss.dll README.txt)
BIN=${LLVM_MINGW:-$(ls -d /c/Tools/llvm-mingw-* | head -1)}/bin
S=build/setup
mkdir -p "$S"
cp "$R/wawss.exe" "$R/wawss.dll" "$R/README.txt" packaging/setup/setup.manifest packaging/setup/setup.rc "$S/"
(cd "$S" && "$BIN/x86_64-w64-mingw32-windres.exe" setup.rc -o setup.o)
"$BIN/x86_64-w64-mingw32-clang++" -std=c++20 -O2 -Wall -static -s -mwindows -municode "-DSETUP_VERSION=L\"$VER\"" \
  -o "build/release/waw-splitscreen-setup-$VER.exe" src/setup.cpp "$S/setup.o" -lcomctl32 -lshell32 -lole32 -luuid -ladvapi32
# the same for Linux: one script with the files at its end
L=build/release/waw-splitscreen-linux-installer-$VER.sh
tar -C "$R" --sort=name --mtime='2026-01-01 00:00' --owner=0 --group=0 --numeric-owner -cf - wawss.exe wawss.dll README.txt | gzip -n9 > build/release/linux.tar.gz
sed -e "s/^VERSION=.*/VERSION=$VER/" -e "s/^SUM=\@SUM\@/SUM=$(sha256sum build/release/linux.tar.gz | cut -d' ' -f1)/" packaging/linux-installer.sh > "$L"
base64 -w 120 build/release/linux.tar.gz >> "$L"
rm build/release/linux.tar.gz
for f in "$R/wawss.dll" "$R/wawss.exe" "build/release/waw-splitscreen-setup-$VER.exe" "$L"; do
  if tr -d '\000' < "$f" | sed 's,users/steamuser,,g' | grep -aqE 'wawss_cmd|!pad |!start |[Uu]sers[/\\]'; then echo "NOT FOR RELEASE: $f"; exit 1; fi
done
echo "checked: no test commands, no private paths"
ls -la build/release/

