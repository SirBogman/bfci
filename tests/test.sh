#!/bin/sh
set -eu

bfci=$1
tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM

case "$(uname -m)" in
    x86_64|amd64)
        native_arch=x86_64
        native_machine="Advanced Micro Devices X86-64"
        foreign_arch=aarch64
        foreign_machine=AArch64
        ;;
    aarch64|arm64)
        native_arch=aarch64
        native_machine=AArch64
        foreign_arch=x86_64
        foreign_machine="Advanced Micro Devices X86-64"
        ;;
    *)
        printf 'Unsupported test architecture: %s\n' "$(uname -m)" >&2
        exit 1
        ;;
esac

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
run_case "loop branch execution" \
    '+++[.-]' \
    '' \
    "$(printf '\003\002\001')"
run_case "nested loop branches" \
    '++[>++[.-]<-]' \
    '' \
    "$(printf '\002\001\002\001')"
run_case "loop copy optimization" \
    '+++[->+<]>.' \
    '' \
    "$(printf '\003')"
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
run_case "README hello world program" \
    '+[++[<+++>->+++<]>+++++++]<<<--.<.<--..<<---.<+++.<+.>>.>+.>.>-.<<<<+.[<]>+.' \
    '' \
    'Hello World!
'

"$bfci" -o "$tmpdir/native" -c ''
readelf -h "$tmpdir/native" | grep -q "Machine:.*$native_machine"
"$bfci" -o "$tmpdir/foreign" --target-arch "$foreign_arch" -c ''
readelf -h "$tmpdir/foreign" | grep -q "Machine:.*$foreign_machine"

if "$bfci" -x --target-arch "$foreign_arch" -c '' > /dev/null 2>&1; then
    printf 'FAIL -x accepted a target architecture different from the host\n' >&2
    exit 1
fi

printf 'PASS target architecture selection\n'
