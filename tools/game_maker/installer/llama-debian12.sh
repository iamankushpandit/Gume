#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# llama.cpp for a Linux on ARM that is older than the publisher's own build:
# Debian 12, which FydeOS and ChromeOS run Linux programs in. The publisher
# builds on Ubuntu 24.04, whose C library (2.39) such a computer does not have.
#
# The same version and the same commit, built on Debian 12 with its own
# compiler and with no network, so what is in the archive is what is in that
# commit. Two things differ from the publisher's build:
#   - the two variants for processors with SME are left out, because Debian
#     12's compiler (gcc 12) does not know them; such a processor takes the
#     next variant;
#   - no page and no HTTPS inside: the maker uses neither.
# The times and names in the archive are fixed, so building it again gives the
# same bytes, and versions.lock.json holds their SHA-256.
#
#   sh llama-debian12.sh <folder>      writes the archive there (Docker, ARM)
set -eu

TAG=b13171
COMMIT=88405c1afe4557e6e90e078650d94d61a3a568aa
OUT=$(mkdir -p "$1" && cd "$1" && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

git -C "$WORK" init -q source
git -C "$WORK/source" fetch -q --depth 1 https://github.com/ggml-org/llama.cpp "$COMMIT"
git -C "$WORK/source" checkout -q FETCH_HEAD
[ "$(git -C "$WORK/source" rev-parse HEAD)" = "$COMMIT" ]

printf 'FROM debian:12-slim\nRUN apt-get update && apt-get install -y --no-install-recommends cmake g++ make\n' \
  | docker build -q -t llama-debian12 -

cat > "$WORK/build.sh" <<'IN'
set -eu
gcc --version | head -1
ldd --version | head -1
grep -q '(armv9.2_' ggml/src/CMakeLists.txt
sed -i '/ggml_add_cpu_backend_variant(armv9.2_/d' ggml/src/CMakeLists.txt
cmake -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_RPATH='$ORIGIN' -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON \
  -DGGML_BACKEND_DL=ON -DGGML_NATIVE=OFF -DGGML_CPU_ALL_VARIANTS=ON \
  -DLLAMA_BUILD_NUMBER="${TAG#b}" -DLLAMA_BUILD_COMMIT="$COMMIT" \
  -DLLAMA_BUILD_TESTS=OFF -DLLAMA_BUILD_EXAMPLES=OFF -DLLAMA_BUILD_APP=OFF \
  -DLLAMA_BUILD_UI=OFF -DLLAMA_USE_PREBUILT_UI=OFF -DLLAMA_OPENSSL=OFF > configured.txt \
  || { cat configured.txt; exit 1; }
cmake --build build --target llama-server -j "$(nproc)" > built.txt 2>&1 \
  || { grep -n -B2 -A12 -i 'error' built.txt | head -200; exit 1; }
mkdir "llama-$TAG"
cp LICENSE "llama-$TAG/"
cp -P build/bin/llama-server build/bin/*.so* "llama-$TAG/"
strip --strip-unneeded "llama-$TAG"/llama-server "llama-$TAG"/*.so*
ls -l "llama-$TAG"
"llama-$TAG/llama-server" --version
tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner --mode=u=rwX,go=rX \
  -cf - "llama-$TAG" | gzip -n -9 > "/out/llama-$TAG-bin-debian12-arm64.tar.gz"
IN
docker run --rm --network none -e TAG="$TAG" -e COMMIT="$COMMIT" \
  -v "$WORK/source:/source" -v "$WORK/build.sh:/build.sh:ro" -v "$OUT:/out" -w /source \
  llama-debian12 sh /build.sh
docker run --rm -v "$WORK:/work" debian:12-slim rm -rf /work/source      # root wrote in it
cd "$OUT"
wc -c "llama-$TAG-bin-debian12-arm64.tar.gz"
sha256sum "llama-$TAG-bin-debian12-arm64.tar.gz"
