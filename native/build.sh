#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p output
HOST_TEST="$(mktemp -d)"
trap 'rm -rf "$HOST_TEST"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror native/compat.c native/test_compat.c -o "$HOST_TEST/test"
"$HOST_TEST/test"
SDK="$(xcrun --sdk iphoneos --show-sdk-path)"
xcrun --sdk iphoneos clang -target arm64-apple-ios12.0 -isysroot "$SDK" \
  -std=c11 -O2 -Wall -Wextra -Werror -c native/compat.c -o "$HOST_TEST/compat.o"
xcrun ar rcs output/libipa12compat.a "$HOST_TEST/compat.o"
xcrun vtool -show-build "$HOST_TEST/compat.o" | tee output/compat-build-info.txt
xcrun nm -g "$HOST_TEST/compat.o" | tee output/compat-symbols.txt
grep -Eq 'minos[[:space:]]+12\.0([[:space:]]|$)' output/compat-build-info.txt
grep -q '_ipa12_aligned_alloc' output/compat-symbols.txt
