#!/bin/sh
set -eu

cc=${CC:-cc}
tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM

"$cc" -Wall -Wextra -O1 -g -fsanitize=address -fno-omit-frame-pointer \
    -o "$tmpdir/bfci-asan" bfci.c src/*.c

printf '\001' > "$tmpdir/expected"
if ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 \
    "$tmpdir/bfci-asan" -c '<+.' > "$tmpdir/actual" 2> "$tmpdir/asan.log"; then
    if cmp "$tmpdir/expected" "$tmpdir/actual"; then
        printf 'PASS tape bounds at pointer wraparound\n'
    else
        printf 'FAIL tape bounds produced unexpected output\n' >&2
        exit 1
    fi
else
    cat "$tmpdir/asan.log" >&2
    printf 'FAIL AddressSanitizer detected an invalid tape access\n' >&2
    exit 1
fi
