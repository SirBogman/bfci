#!/bin/sh
set -eu

bfci=$1
tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM
failures=0

run_case() {
    name=$1
    code=$2
    input=$3
    expected=$4
    case_failed=0

    printf '%s' "$input" > "$tmpdir/input"
    printf '%s' "$expected" > "$tmpdir/expected"

    if "$bfci" -c "$code" < "$tmpdir/input" > "$tmpdir/interpreted"; then
        if ! cmp "$tmpdir/expected" "$tmpdir/interpreted"; then
            printf 'FAIL %s (interpreter)\n' "$name"
            case_failed=1
        fi
    else
        printf 'FAIL %s (interpreter exited unsuccessfully)\n' "$name"
        case_failed=1
    fi

    if "$bfci" -o "$tmpdir/program" -c "$code" &&
        "$tmpdir/program" < "$tmpdir/input" > "$tmpdir/compiled"; then
        if ! cmp "$tmpdir/expected" "$tmpdir/compiled"; then
            printf 'FAIL %s (generated executable)\n' "$name"
            case_failed=1
        fi
    else
        printf 'FAIL %s (generated executable failed)\n' "$name"
        case_failed=1
    fi

    if "$bfci" -x -c "$code" < "$tmpdir/input" > "$tmpdir/in-memory"; then
        if ! cmp "$tmpdir/expected" "$tmpdir/in-memory"; then
            printf 'FAIL %s (in-memory JIT)\n' "$name"
            case_failed=1
        fi
    else
        printf 'FAIL %s (in-memory JIT exited unsuccessfully)\n' "$name"
        case_failed=1
    fi

    if [ "$case_failed" -eq 0 ]; then
        printf 'PASS %s\n' "$name"
    else
        failures=$((failures + 1))
    fi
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
run_case "nested loop branch after redundant test" \
    '+++++++[>+++++++>+++++++>+++++++<<<-]>[[>]<.[-]<[<]>]' \
    '' \
    '111'
run_case "nested loop branches with pointer movement" \
    '+++++++>+++++++>+++++++<<[[>]<.[-]<[<]>]' \
    '' \
    "$(printf '\007\007\007')"
run_case "nested loop branch with input control" \
    '+++++++[>+++++++>+++++++>+++++++<<<-]>[,[>]<.[-]<[<]>]' \
    '' \
    '111'
run_case "loop copy optimization" \
    '+++[->+<]>.' \
    '' \
    "$(printf '\003')"
run_case "nested loop copy uses the current cell on each iteration" \
    '>>+<<++[[->+<]>>[<<+++>>-]<<]>.' \
    '' \
    "$(printf '\005')"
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

cc=${CC:-cc}
if "$cc" -Wall -Wextra -O3 -o "$tmpdir/test_program" \
    tests/test_program.c src/program.c; then
    if ! "$tmpdir/test_program"; then
        failures=$((failures + 1))
    fi
else
    printf 'FAIL could not build program unit tests\n' >&2
    failures=$((failures + 1))
fi

if [ "$failures" -ne 0 ]; then
    printf 'FAIL %s test case(s)\n' "$failures"
    exit 1
fi
