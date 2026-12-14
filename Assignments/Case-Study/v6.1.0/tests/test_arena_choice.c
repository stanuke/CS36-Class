// Arena choice (plan 3.3): the level rule, the seeded pick, the fallbacks.
#include "arena.h"
#include "stage.h"
#include "present_sdl.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define ROOT "build/choice_fixture"

static void write(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    assert(f && fputs(text, f) >= 0 && !fclose(f));
}
// A gradient-only arena called name in ROOT/dir.
static void make_arena(const char *dir, const char *name)
{
    char path[256];
    snprintf(path, sizeof path, ROOT "/%s", dir);
    mkdir(path, 0755);
    snprintf(path, sizeof path, ROOT "/%s/arena.txt", dir);
    char text[128];
    snprintf(text, sizeof text, "name %s\nlayer 0 0\n", name);
    write(path, text);
    snprintf(path, sizeof path, ROOT "/%s/layer_0.map", dir);
    write(path, "gradient 8 29 dither\n");
}

static void test_level_rule(void)
{
    const ArenaKind want[] = {ARENA_COLOSSEUM, ARENA_COLOSSEUM, ARENA_COLOSSEUM, // 0-2
                              ARENA_FOREST,    ARENA_FOREST,                     // 3-4
                              ARENA_FORGE,     ARENA_FORGE,     ARENA_FORGE,     // 5-7
                              ARENA_CASTLE,    ARENA_CASTLE,    ARENA_CASTLE};   // 8-10
    for (int level = 0; level <= 10; level++)
        assert(arena_for_level(level) == want[level]);
    assert(arena_for_level(99) == ARENA_CASTLE && arena_for_level(-1) == ARENA_COLOSSEUM);
    assert(arena_choose(0, 12345, 6) == ARENA_FORGE); // not random: the level decides
    assert(!strcmp(arena_dirs[ARENA_FOREST], "forest") && !strcmp(arena_dirs[ARENA_CASTLE], "castle"));
}

static void test_seeded(void)
{
    int seen[ARENA_KINDS] = {0};
    for (unsigned seed = 0; seed < 200; seed++)
    {
        ArenaKind k = arena_for_seed(seed);
        assert(k >= 0 && k < ARENA_KINDS);
        assert(k == arena_for_seed(seed));            // same seed, same arena
        assert(arena_choose(1, seed, 1) == k);        // random ignores the level
        seen[k]++;
    }
    for (int k = 0; k < ARENA_KINDS; k++)
        assert(seen[k] > 20); // every arena comes up

    // The game's rand() sequence is untouched by choosing an arena, even
    // with stage_init doing it for a window battle.
    srand(77);
    int expected[5];
    for (int i = 0; i < 5; i++)
        expected[i] = rand();
    srand(77);
    options.random_arena = 1;
    options.seed = 77;
    for (unsigned seed = 0; seed < 50; seed++)
        arena_choose(1, seed, 3);
    Mage m = {.mName = "Merlin", .level = 3};
    Warrior w = {.wName = "Conan", .level = 9};
    Stage s;
    stage_init(&s, "sprites", &m, &w);
    stage_close(&s);
    for (int i = 0; i < 5; i++)
        assert(rand() == expected[i]);
    options.random_arena = 0;
}

static void test_fallback(void)
{
    mkdir("build", 0755);
    mkdir(ROOT, 0755);
    Arena a;
    // Nothing on disk: the built-in Colosseum.
    assert(arena_open(&a, ROOT, ARENA_CASTLE) == -1 && a.layer_count && a.tiles);
    assert(!strcmp(a.name, "Sunlit Colosseum"));
    arena_free(&a);
    // The arena asked for is there: it loads.
    make_arena("forest", "Forest Ruins");
    assert(arena_open(&a, ROOT, ARENA_FOREST) == ARENA_FOREST && !strcmp(a.name, "Forest Ruins"));
    arena_free(&a);
    // Missing arena, Colosseum art present: the Colosseum from disk.
    make_arena("colosseum", "Colosseum Art");
    assert(arena_open(&a, ROOT, ARENA_CASTLE) == ARENA_COLOSSEUM);
    assert(!strcmp(a.name, "Colosseum Art"));
    arena_free(&a);
    // A broken arena falls back too.
    mkdir(ROOT "/forge", 0755);
    write(ROOT "/forge/arena.txt", "layer 0 0\nlava everywhere\n");
    assert(arena_open(&a, ROOT, ARENA_FORGE) == ARENA_COLOSSEUM);
    arena_free(&a);
    // Broken Colosseum as well: built in.
    write(ROOT "/colosseum/arena.txt", "layer 9 0\n");
    assert(arena_open(&a, ROOT, ARENA_FORGE) == -1 && !strcmp(a.name, "Sunlit Colosseum"));
    arena_free(&a);
    assert(arena_open(&a, ROOT, ARENA_COLOSSEUM) == -1);
    arena_free(&a);
    remove(ROOT "/colosseum/arena.txt");
}

int main(void)
{
    test_level_rule();
    test_seeded();
    test_fallback();
    puts("test_arena_choice: all passed");
}
