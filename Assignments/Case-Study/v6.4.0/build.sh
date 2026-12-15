#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

CFLAGS=(-std=c17 -Wall -Wextra -g)
SDL_CFLAGS=()
SDL_LIBS=()

ensure_sdl2() {
    if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
        return 0
    fi
    case "$(uname -s)" in
    Darwin)
        if ! command -v brew >/dev/null 2>&1; then
            if [[ -x /opt/homebrew/bin/brew ]]; then
                eval "$(/opt/homebrew/bin/brew shellenv)"
            elif [[ -x /usr/local/bin/brew ]]; then
                eval "$(/usr/local/bin/brew shellenv)"
            fi
        fi
        if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
            return 0
        fi
        if command -v brew >/dev/null 2>&1; then
            local pkgs=()
            command -v pkg-config >/dev/null 2>&1 || pkgs+=(pkg-config)
            brew list --formula sdl2 >/dev/null 2>&1 || pkgs+=(sdl2)
            if (( ${#pkgs[@]} > 0 )); then
                echo "Installing ${pkgs[*]} via Homebrew..."
                brew install "${pkgs[@]}" || echo "warning: Homebrew install failed; building without SDL2" >&2
            fi
        else
            echo "warning: Homebrew not found; install sdl2 and pkg-config for graphics mode" >&2
        fi
        ;;
    Linux)
        if command -v apt-get >/dev/null 2>&1; then
            if [[ "$(id -u)" -eq 0 ]]; then
                echo "Installing libsdl2-dev and pkg-config via apt-get..."
                (apt-get update && apt-get install -y libsdl2-dev pkg-config) || echo "warning: apt-get install failed; building without SDL2" >&2
            elif command -v sudo >/dev/null 2>&1 && ([[ -t 0 ]] || sudo -n true 2>/dev/null); then
                echo "Installing libsdl2-dev and pkg-config via apt-get..."
                (sudo apt-get update && sudo apt-get install -y libsdl2-dev pkg-config) || echo "warning: apt-get install failed; building without SDL2" >&2
            else
                echo "warning: install libsdl2-dev and pkg-config for graphics mode" >&2
            fi
        fi
        ;;
    esac
}

ensure_sdl2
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
    gcc "${CFLAGS[@]}" ${SDL_CFLAGS[@]+"${SDL_CFLAGS[@]}"} -c "$src" -o "$obj"
    OBJS+=("$obj")
done

# Build main executable
gcc "${CFLAGS[@]}" ${SDL_CFLAGS[@]+"${SDL_CFLAGS[@]}"} main.c "${OBJS[@]}" -o arena ${SDL_LIBS[@]+"${SDL_LIBS[@]}"} -lm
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
    gcc "${CFLAGS[@]}" ${SDL_CFLAGS[@]+"${SDL_CFLAGS[@]}"} -I. "$t" "${OBJS[@]}" -o "$out" ${SDL_LIBS[@]+"${SDL_LIBS[@]}"} -lm
    echo "== $out"
    "./$out"
done

# Terminal UI (golden) tests: play scripted games, compare the output
echo "== tests/ui"
tests/ui/run_ui_tests.sh

# Play: the window shows in noVNC (http://localhost:6080/vnc.html), so set the
# display first. Only when a person runs this in a terminal; CI and agents
# (no terminal, or CI=true) just get the hint.
echo "To play: export DISPLAY=:1 && ./arena --windowed"
if [[ -t 0 && -t 1 && "${CI:-}" != "true" ]]; then
    export DISPLAY="${DISPLAY:-:1}"
    ./arena --windowed
fi
