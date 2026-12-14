#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

CFLAGS=(-std=c17 -Wall -Wextra -g)
SDL_CFLAGS=()
SDL_LIBS=()
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
    read -ra SDL_CFLAGS <<<"$(pkg-config --cflags sdl2)"
    read -ra SDL_LIBS <<<"$(pkg-config --libs sdl2)"
fi

# Shared sources: every .c here except main.c (tests link against these)
LIB=()
for src in *.c; do
    [[ "$src" == main.c ]] || LIB+=("$src")
done
BUILD_DIR="build"

mkdir -p "$BUILD_DIR"

# Compile shared sources once into object files (.o)
OBJS=()
for src in "${LIB[@]}"; do
    obj="$BUILD_DIR/${src%.c}.o"
    gcc "${CFLAGS[@]}" "${SDL_CFLAGS[@]}" -c "$src" -o "$obj"
    OBJS+=("$obj")
done

# Build main executable
gcc "${CFLAGS[@]}" "${SDL_CFLAGS[@]}" main.c "${OBJS[@]}" -o arena "${SDL_LIBS[@]}" -lm
echo "built ./arena"

# Discover, compile, and run tests
shopt -s nullglob
tests=(tests/test_*.c)

if (( ${#tests[@]} == 0 )); then
    echo "no tests found in tests/"
    exit 0
fi

for t in "${tests[@]}"; do
    out="$BUILD_DIR/$(basename -- "${t%.c}")"
    gcc "${CFLAGS[@]}" "${SDL_CFLAGS[@]}" -I. "$t" "${OBJS[@]}" -o "$out" "${SDL_LIBS[@]}" -lm
    echo "== $out"
    "./$out"
done

# Terminal UI (golden) tests: play scripted games, compare the output
echo "== tests/ui"
tests/ui/run_ui_tests.sh
