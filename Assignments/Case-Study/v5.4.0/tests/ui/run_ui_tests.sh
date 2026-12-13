#!/usr/bin/env bash
# Terminal UI ("golden") tests for Arena Battle (issue #7).
#
# For every inputN.txt here: play one game with those answers on stdin and
# compare everything printed to expectedN.txt. Any difference fails the run.
# If profileN.csv exists, the game starts with it as profiles.csv (saved
# levels and skills); the saved profiles.csv is printed at the end.
#
#   tests/ui/run_ui_tests.sh            run the tests (needs ./arena built)
#   tests/ui/run_ui_tests.sh --update   rewrite expectedN.txt from the current
#                                       game; read the diff before committing!
#
# Repeatable output needs two things:
#   - ARENA_SEED fixes every random roll (hits, crits, dodges, poison cup).
#   - Each game runs in a fresh temp directory, so no old results.csv
#     changes the bonus-point tally or the history `arena history` prints.
# Note: the seed gives the same rolls only with the same C library (glibc on
# Linux and in CI). On macOS rand() differs, so run these in Linux/Docker.

set -euo pipefail

SEED=7   # chosen so the fights include both dodges and crits
HERE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
ARENA="$(cd -- "$HERE/../.." && pwd)/arena"
UPDATE=0
[[ "${1:-}" == "--update" ]] && UPDATE=1

if [[ ! -x "$ARENA" ]]; then
    echo "run_ui_tests: $ARENA not found; build the game first" >&2
    exit 1
fi

shopt -s nullglob
inputs=("$HERE"/input*.txt)
if (( ${#inputs[@]} == 0 )); then
    echo "run_ui_tests: no tests/ui/input*.txt found"
    exit 0
fi

failed=0
for input in "${inputs[@]}"; do
    name="$(basename -- "$input" .txt)"   # input1
    num="${name#input}"                   # 1
    expected="$HERE/expected$num.txt"

    tmp="$(mktemp -d)"
    # profileN.csv (optional) is the saved profiles the game starts with
    if [[ -f "$HERE/profile$num.csv" ]]; then
        cp "$HERE/profile$num.csv" "$tmp/profiles.csv"
    fi
    status=0
    # play the game in text-only mode, then ask for the history tables (built from the CSVs it saved)
    (cd "$tmp" && ARENA_SEED=$SEED "$ARENA" --no-gfx <"$input" >output.txt 2>&1 &&
        echo '$ arena history' >>output.txt &&
        "$ARENA" history >>output.txt 2>&1 &&
        echo '$ cat profiles.csv' >>output.txt &&
        cat profiles.csv >>output.txt) || status=$?
    actual="$tmp/output.txt"

    if (( status != 0 )); then
        # usually means the input ran out before the game finished
        echo "FAIL ui/$name: arena exited with status $status"
        tail -n 5 "$actual"
        failed=1
    elif (( UPDATE )); then
        cp "$actual" "$expected"
        echo "updated ui/expected$num.txt"
    elif [[ ! -f "$expected" ]]; then
        echo "FAIL ui/$name: no expected$num.txt (run with --update to create it)"
        failed=1
    elif diff -u "$expected" "$actual" >"$tmp/diff.txt"; then
        echo "ok   ui/$name"
    else
        echo "FAIL ui/$name: output differs from expected$num.txt"
        head -n 40 "$tmp/diff.txt"
        failed=1
    fi
    rm -rf "$tmp"
done

if (( failed )); then
    exit 1
fi
echo "ui tests: all passed"
