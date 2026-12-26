#!/bin/sh
set -eu

repo_root=$(CDPATH= cd "$(dirname "$0")/.." && pwd)

run_case() {
    label=$1
    platform=$2
    image=$3
    mode=$4

    printf '\n%s\n' "$label"
    docker run --rm --platform "$platform" \
        --mount "type=bind,src=$repo_root/benchmarks,dst=/benchmarks,readonly" \
        --entrypoint /bin/sh "$image" -c '
            set -eu
            mode=$1
            printf "\000" > /tmp/expected

            measure() {
                start=$(date +%s%N)
                "$@" > /dev/null
                end=$(date +%s%N)
                elapsed=$((end - start))
                printf "Elapsed: %d.%03d s\n" \
                    "$((elapsed / 1000000000))" \
                    "$((elapsed % 1000000000 / 1000000))"
            }

            if [ "$mode" = interpreter ]; then
                bfci /benchmarks/nested-loops.bf > /tmp/result
                cmp /tmp/expected /tmp/result
                measure bfci /benchmarks/nested-loops.bf
            else
                bfci -o /tmp/nested-loops /benchmarks/nested-loops.bf
                /tmp/nested-loops > /tmp/result
                cmp /tmp/expected /tmp/result
                measure /tmp/nested-loops
            fi
        ' benchmark "$mode"
}

run_case "Native AArch64 generated code" \
    linux/arm64 bfci:runtime-arm64 compiled
run_case "Linux AMD64 generated code" \
    linux/amd64 bfci:runtime-amd64 compiled
run_case "Native AArch64 interpreter" \
    linux/arm64 bfci:runtime-arm64 interpreter
