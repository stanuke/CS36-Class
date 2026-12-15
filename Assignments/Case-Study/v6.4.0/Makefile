# Arena Battle
#   make        build the game  (./arena)
#   make run    build and play
#   make test   build and run every tests/test_*.c, then the UI tests in tests/ui/
#   make clean  remove build output

CC      = gcc
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS   := $(shell pkg-config --libs sdl2 2>/dev/null)
CFLAGS  = -std=c17 -Wall -Wextra -g $(SDL_CFLAGS)

# Same sources as build.sh: every .c here; tests link all of them except main.c
GAME_SRC = $(wildcard *.c)
LIB_SRC  = $(filter-out main.c,$(GAME_SRC))
HEADERS  = $(wildcard *.h)
TESTS    = $(patsubst %.c,%,$(wildcard tests/test_*.c))

.PHONY: all run test clean

all: arena

arena: $(GAME_SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(GAME_SRC) -o $@ $(SDL_LIBS) -lm

run: arena
	./arena

# Each test file has its own main() and links against shared sources (not main.c).
tests/test_%: tests/test_%.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -I. $< $(LIB_SRC) -o $@ $(SDL_LIBS) -lm

test: arena $(TESTS)
	@if [ -z "$(TESTS)" ]; then \
		echo "No tests yet (add tests/test_*.c)"; \
	else \
		for t in $(TESTS); do echo "== $$t"; ./$$t || exit 1; done; \
	fi
	@echo "== tests/ui"
	@tests/ui/run_ui_tests.sh
	@echo "All tests passed."

clean:
	rm -f arena $(TESTS)
