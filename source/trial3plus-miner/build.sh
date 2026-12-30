#!/bin/bash
# Builds "Trial 3+" (qubitcoin-deqode-trial3plus) from the official qubitcoin-miner source
# plus the community patches in this folder. Changes (c) 2026 Mr. Bone, GPL-2 like the original.
# Usage on a prepared Linux x64 machine: bash build.sh [output folder]
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
out=$(realpath -m "${1:-$here/out}")
mkdir -p "$out"
cd "$here"
sha256sum --quiet --check SOURCE-SHA256.txt
tmp=$(mktemp -d /tmp/deqode-t3p.XXXXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
python3 -I -B -m zipfile -e "$here/miner-source.zip" .
for p in linux-core-first deqode-cpu-performance deqode-paired trial2-on-paired trial3-on-trial2 trial3-plus; do
  git apply "$here/$p.patch"
done
echo "1cd90e92daceb1f715b341e8d2c08055c22306c998f752c1b97b549298ca1f7a  algo/deqode/deqode-stern.c" | sha256sum --check
git apply "$here/measure52.patch"
cp "$here/witness52.h" algo/deqode/
echo "b98e04561efaf7f03af6093717ad682511f40f1fbd1ccf675f0865194b539078  algo/deqode/deqode-mine.c" | sha256sum --check
# GPL-2 section 2a: mark every changed C file.
for f in $(cat "$here"/*.patch | sed -n 's#^+++ b/##p' | sort -u); do
  case "$f" in *.c|*.h) [ -f "$f" ] && { printf '/* Modified in 2026 by Mr. Bone for Qubitcoin Studio (Trial 3+). See CHANGES.md. GPL-2. */\n' | cat - "$f" > f.new && cat f.new > "$f" && rm f.new; } ;; esac
done
gcc -std=gnu11 -Wall -Wextra -Werror tests/affinity-test.c -o affinity-test
./affinity-test
python3 -I -B - <<'PY'
from pathlib import Path
src=Path('algo/deqode/deqode-mine.c').read_text()
i=src.index('#if defined(__AVX2__) && !defined(__SHA__)')
j=src.index('#endif',i)+len('#endif')
Path('lab_x8.h').write_text(src[i:j]+'\n')
PY
cp "$here/driver.c" "$here/bounds3.c" .
flags="-O2 -march=x86-64-v3 -maes -mno-sha -ffile-prefix-map=$tmp=."
testflags="-std=gnu11 $flags -fdata-sections -ffunction-sections -Wl,--gc-sections -I. -Ialgo/deqode"
libs="algo/deqode/deqode.c algo/sha/sph_sha2.c algo/sha/sha256-hash.c algo/sha/sha256-hash-4way.c malloc-huge.c -lm"
gcc $testflags -DLAB_X8 driver.c algo/deqode/deqode-stern.c $libs -o "$out/deqode-check"
gcc $testflags bounds3.c $libs -o "$out/deqode-bounds"
"$out/deqode-bounds"
sh ./autogen.sh >init.log 2>&1 || { tail -20 init.log; exit 1; }
CFLAGS="$flags" CXXFLAGS="$flags" LIBS='-lcurl -lz -lssl -lcrypto' ./configure --enable-tasks=qhash-cpu,deqode >configure-build.log 2>&1 || { tail -20 configure-build.log; exit 1; }
make -j"$(nproc)" >build.log 2>&1 || { tail -25 build.log; exit 1; }
strip -o "$out/qubitcoin-deqode-trial3plus" qubitcoin-miner
sha256sum "$out"/*
