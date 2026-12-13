# Arena Battle
#   make        build the game  (./arena)
#   make run    build and play
#   make test   build and run every tests/test_*.c, then the UI tests in tests/ui/
#   make clean  remove build output

CC      = gcc
CFLAGS  = -Wall -Wextra -g

GAME_SRC = main.c battle.c logs.c combat.c gfx.c present_ppm.c sprite2b.c scene.c
LIB_SRC  = battle.c logs.c combat.c gfx.c present_ppm.c sprite2b.c scene.c
HEADERS  = battle.h logs.h combat.h gfx.h present_ppm.h sprite2b.h scene.h
TESTS    = $(patsubst %.c,%,$(wildcard tests/test_*.c))

.PHONY: all run test clean

all: arena

arena: $(GAME_SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(GAME_SRC) -o $@

run: arena
	./arena

# Each test file has its own main() and links against battle.c, logs.c and combat.c (not main.c).
tests/test_%: tests/test_%.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -I. $< $(LIB_SRC) -o $@ -lm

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
