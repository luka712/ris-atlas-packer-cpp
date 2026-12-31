#!/bin/bash
# Copies the license texts of the vcpkg dependencies that end up inside the binaries into a folder
# that is shipped with each release.
#
# Usage: scripts/collect_licenses.sh <vcpkg_installed/<triplet> dir> <destination dir>
set -euo pipefail
INSTALLED="${1:?usage: $0 <vcpkg_installed/triplet> <dest>}"
DEST="${2:?usage: $0 <vcpkg_installed/triplet> <dest>}"
mkdir -p "$DEST"
if [ ! -d "$INSTALLED/share" ]; then
  echo "No vcpkg share directory at $INSTALLED/share"
  exit 0
fi
for port in "$INSTALLED"/share/*/; do
  [ -d "$port" ] || continue
  name="$(basename "$port")"
  case "$name" in
    vcpkg-cmake|vcpkg-cmake-config|catch2|Catch2|cmake|pkgconfig|ris-atlas-packer|ris_atlas_packer) continue ;;
  esac
  if [ -f "$port/copyright" ]; then
    cp "$port/copyright" "$DEST/${name}.copyright.txt"
  fi
done
ls "$DEST" || true
