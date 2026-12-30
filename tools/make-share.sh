#!/usr/bin/env bash
# Makes the release files: firmware, and a zip with firmware, docs and the source
# of the last commit. Run after `idf.py build`; GitHub Actions does it for a tag.
set -euo pipefail
cd "$(dirname "$0")/.."
[ -z "$(git status --porcelain)" ] || { echo "Commit first: the zip holds the last commit." >&2; exit 1; }
[ -f build/twatch.bin ] || { echo "Build first: idf.py build" >&2; exit 1; }
if [ -n "$(find main components sdkconfig.defaults CMakeLists.txt -newer build/twatch.bin -type f -print -quit)" ]; then
    echo "Source is newer than the build: idf.py build" >&2; exit 1
fi
command -v esptool >/dev/null || { echo "esptool not found: pip install esptool" >&2; exit 1; }
ver=$(sed -n 's/^set(PROJECT_VER "\(.*\)")/\1/p' CMakeLists.txt)
short=${ver##*-v}                          # 0.33.1-v3.8 -> 3.8
name="twatch2020v3-$short"                 # the watch model, then the version
out="$PWD/build/share"
rm -rf "$out"; mkdir -p "$out/$name/source"
git archive HEAD | tar -x -C "$out/$name/source"
cp -r "$out/$name/source/"{README.md,AGENTS.md,GEMINI.md,CLAUDE.md,LICENSE,THIRD_PARTY_NOTICES.md,docs} "$out/$name/"
# one image for an empty watch: no settings or pairing in it
(cd build && esptool --chip esp32 merge-bin --flash-mode dio --flash-freq 80m --flash-size 16MB \
    -o "$out/$name/$name-first-install.bin" \
    0x1000 bootloader/bootloader.bin 0x8000 partition_table/partition-table.bin \
    0x10000 ota_data_initial.bin 0x20000 twatch.bin >/dev/null)
cp build/twatch.bin "$out/$name/$name-update.bin"
(cd "$out/$name" && sha256sum ./*.bin > SHA256SUMS)
(cd "$out" && python3 -m zipfile -c "$name.zip" "$name")
ls -lh "$out/$name.zip"
