#!/usr/bin/env bash
set -euo pipefail

PROJECT_ROOT=$(cd "$(dirname "$0")/../.." && pwd)
SOURCE_DIR="${GBDK_295_NATIVE_SOURCE:-$PROJECT_ROOT/toolchain/gbdk-2.95-source}"
PATCH_FILE="$PROJECT_ROOT/tools/toolchain/native-295.patch"
SOURCE_URL='https://juju.nz/src/juju/gbdk-releases.git'
SOURCE_COMMIT='42b070e5e9df52359edf46ce40c3095e8ea163ef'

if [[ ! -d "$SOURCE_DIR/.git" ]]; then
    git clone "$SOURCE_URL" "$SOURCE_DIR"
    git -C "$SOURCE_DIR" checkout --detach "$SOURCE_COMMIT"
fi

actual_commit=$(git -C "$SOURCE_DIR" rev-parse HEAD)
if [[ "$actual_commit" != "$SOURCE_COMMIT" ]]; then
    echo "refusing source commit $actual_commit; expected $SOURCE_COMMIT" >&2
    exit 1
fi

if git -C "$SOURCE_DIR" diff HEAD --quiet -- .; then
    git -C "$SOURCE_DIR" apply --check "$PATCH_FILE"
    git -C "$SOURCE_DIR" apply "$PATCH_FILE"
elif git -C "$SOURCE_DIR" diff HEAD --binary -- . | cmp -s - "$PATCH_FILE"; then
    git -C "$SOURCE_DIR" apply --reverse --check "$PATCH_FILE"
else
    echo 'refusing tracked source modifications other than native-295.patch' >&2
    exit 1
fi

cd "$SOURCE_DIR/sdcc"
CC='clang -std=gnu89' ./configure --disable-mcs51-port --disable-avr-port
make -B -C src PORTS=z80 LIBGC= LIBS=-lm CFLAGS='-O2 -g -std=gnu89 -D_NO_GC -I. -I.. -I../.. -Wno-implicit-function-declaration -Wno-int-conversion'
make -B -C as/z80 _as-gbz80 E= BUILDDIR=../../bin/ CC='clang -std=gnu89' CPP='clang -std=gnu89 -E' CPPFLAGS='-I. -I../.. -I../../support' CFLAGS='-O2 -g -std=gnu89 -DGAMEBOY -DSDK -DINDEXLIB -DMLH_MAP -DUNIX -funsigned-char -I. -I../.. -I../../support -Wno-implicit-function-declaration -Wno-int-conversion'
make -B -C support/cpp CC='clang -std=gnu89' CPP='clang -std=gnu89 -E' CPPFLAGS='-I. -I../.. -D_FORASXXXX_ -DHAVE_STRERROR' CFLAGS='-O2 -g -std=gnu89 -I. -I../.. -DHAVE_STRERROR -Wno-implicit-function-declaration -Wno-int-conversion'
