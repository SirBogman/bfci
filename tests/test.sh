#!/bin/sh
set -eu

bfci=$1
tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM

run_case() {
    name=$1
    code=$2
    input=$3
    expected=$4

    printf '%s' "$input" > "$tmpdir/input"
    printf '%s' "$expected" > "$tmpdir/expected"

    "$bfci" -c "$code" < "$tmpdir/input" > "$tmpdir/interpreted"
    cmp "$tmpdir/expected" "$tmpdir/interpreted"

    "$bfci" -o "$tmpdir/program" -c "$code"
    "$tmpdir/program" < "$tmpdir/input" > "$tmpdir/compiled"
    cmp "$tmpdir/expected" "$tmpdir/compiled"

    "$bfci" -x -c "$code" < "$tmpdir/input" > "$tmpdir/in-memory"
    cmp "$tmpdir/expected" "$tmpdir/in-memory"

    printf 'PASS %s\n' "$name"
}

run_case "arithmetic and output" \
    '+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++.' \
    '' \
    'A'
run_case "loop and pointer movement" \
    '+++[>++<-]>.' \
    '' \
    "$(printf '\006')"
run_case "input and output" \
    ',.' \
    'Z' \
    'Z'
run_case "input EOF leaves cell unchanged" \
    '+,.' \
    '' \
    "$(printf '\001')"
run_case "cell arithmetic wraps" \
    '-.' \
    '' \
    "$(printf '\377')"
run_case "tape wraps at both ends" \
    '<+>+<.>.' \
    '' \
    "$(printf '\001\001')"
