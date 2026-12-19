#!/usr/bin/env bash
# Fetch the period GBDK 2.95 / SDCC 2.2.1 toolchain into an ignored directory.
set -euo pipefail

repo=https://github.com/rbong/gbdk.git
subdir=gbdk-2.95
dest=${1:-toolchain}

if [[ -f "$dest/$subdir/bin/sdcc.exe" ]]; then
    echo "==> $dest/$subdir already present"
    exit 0
fi

mkdir -p "$dest"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
git clone --no-checkout --depth 1 --filter=blob:none "$repo" "$tmp/gbdk"
git -C "$tmp/gbdk" sparse-checkout set --no-cone "$subdir"
git -C "$tmp/gbdk" checkout
cp -R "$tmp/gbdk/$subdir" "$dest/$subdir"
echo "==> installed $dest/$subdir"
