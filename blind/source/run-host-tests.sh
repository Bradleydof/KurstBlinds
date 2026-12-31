#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
# Mock hardware tests; no access to devices. LSAN is disabled because it is
# unavailable in some sandboxed test environments; ASAN/UBSAN remain on.
export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}"
cc -Wall -Wextra -Werror -O2 -DHOST_TEST r14a/test_admin.c r14a/admin.c r14a/packet_phase1.c -o "$tmp/r14"
"$tmp/r14"
mkdir -p "$tmp/r15/build"
here=$PWD
cc -Wall -Wextra -Werror -O2 -fsanitize=undefined,address -no-pie r15/test.c r15/r15.c r15/native_verify.c -o "$tmp/r15-test"
(cd "$tmp/r15" && "$tmp/r15-test")
cc -Wall -Wextra -Werror -O2 -fsanitize=undefined,address -no-pie -DHOST_TEST r15/adapter_test.c r15/adapter.c r15/r15.c r15/native_verify.c -o "$tmp/adapter"
"$tmp/adapter"
cc -Wall -Wextra -Werror -O2 -fsanitize=undefined,address -no-pie r16/test_r16.c -o "$tmp/r16"
"$tmp/r16"
cc -Wall -Wextra -Werror -O2 -fsanitize=undefined,address -no-pie r17/tests/test_r17.c -o "$tmp/r17"
"$tmp/r17"
