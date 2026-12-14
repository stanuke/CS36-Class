// Arena tilemaps (plan 3.1): map and arena.txt parsing, draw order, parallax.
#include "arena.h"
#include "layout.h"
#include "present_sdl.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define DIR "build/arena_fixture"

static void write(const char *name, const char *text)
{
    char path[256];
    snprintf(path, sizeof path, DIR "/%s", name);
    FILE *f = fopen(path, "w");
    assert(f && fputs(text, f) >= 0 && !fclose(f));
}
// A 20x12 map: every cell `fill`, except `cell` at (cx, cy) if cx >= 0.
static void map(const char *name, const char *fill, int cx, int cy, const char *cell)
{
    char text[1200] = "size 20 12\n";
    for (int y = 0; y < ARENA_ROWS; y++)
    {
        for (int x = 0; x < ARENA_COLS; x++)
        {
            strcat(text, x == cx && y == cy ? cell : fill);
            strcat(text, x + 1 < ARENA_COLS ? " " : "\n");
        }
    }
    write(name, text);
}
static int load_map(const char *text)
{
    write("t.map", text);
    Tilemap t;
    return tilemap_load(&t, DIR "/t.map");
}
// Four solid 32x32 tiles in a 64x64 sheet: 00 red, 01 green, 02 royal, 03 butter.
static void tiles(void)
{
    char text[8000] = "size 64 64\npal 0 14 26 9 18 0 0 0 0 0 0 0 0 0 0 0\n";
    for (int y = 0; y < 64; y++)
    {
        for (int x = 0; x < 64; x++)
            strcat(text, (const char *[]){"1", "2", "3", "4"}[(y / 32) * 2 + x / 32]);
        strcat(text, "\n");
    }
    write("tiles.txt", text);
}
static int load_arena(const char *text, Arena *a)
{
    write("arena.txt", text);
    return arena_load(a, DIR);
}

static void test_maps(void)
{
    Tilemap t;
    map("good.map", "..", 3, 2, "1F");
    assert(tilemap_load(&t, DIR "/good.map"));
    assert(t.kind == LAYER_TILES && t.id[2][3] == 0x1F && t.id[0][0] == TILE_EMPTY);
    // Ids may also run together without spaces.
    char packed[600] = "# comment\nsize 20 12\n";
    for (int y = 0; y < 12; y++)
        strcat(packed, "0001020304050607080910111213141516171819\n");
    write("packed.map", packed);
    assert(tilemap_load(&t, DIR "/packed.map") && t.id[11][19] == 0x19);
    write("sky.map", "gradient 10 11 dither\n");
    assert(tilemap_load(&t, DIR "/sky.map"));
    assert(t.kind == LAYER_GRADIENT && t.top == 10 && t.bottom == 11 && t.dither);
    assert(load_map("gradient 8 9\n"));

    assert(!load_map("size 21 12\n"));                // wrong size
    assert(!load_map("gradient 10 32 dither\n"));     // no palette entry 32
    assert(!load_map("gradient 10 11 smooth\n"));     // unknown mode
    assert(!load_map("gradient 10 11\nsize 20 12\n")); // anything after the sky
    assert(!load_map("size 20 12\n.. ..\n"));         // short row
    map("bad.map", "..", 0, 0, "G1");                 // not hex
    assert(!tilemap_load(&t, DIR "/bad.map"));
    map("bad.map", "..", 4, 4, "0a");                 // lower-case hex, like sprites: rejected
    assert(!tilemap_load(&t, DIR "/bad.map"));
    map("bad.map", "..", 19, 11, "00 00");            // 21 ids in the last row
    assert(!tilemap_load(&t, DIR "/bad.map"));
    assert(!tilemap_load(&t, DIR "/missing.map"));
}

static void test_arena_files(void)
{
    Arena a;
    tiles();
    write("layer_0.map", "gradient 10 11 dither\n");
    map("layer_1.map", "..", 2, 3, "03");
    map("layer_2.map", "00", -1, -1, "");
    write("torch.txt", "size 2 2\npal 0 15 0 0 0 0 0 0 0 0 0 0 0 0 0 0\nanchor 1 1\n11\n11\n");
    assert(load_arena("# test arena\nname Test Yard\nlayer 2 100\nlayer 0 0\nlayer 1 50\n"
                      "prop torch 40 60 layer=1 anim=flicker\nprop cloud 10 10\n"
                      "platform foe torch\ncycle 14 15 18 speed=8\n",
                      &a));
    assert(!strcmp(a.name, "Test Yard") && a.layer_count == 3 && a.tile_count == 4);
    // Sorted by layer number whatever order arena.txt lists them in.
    assert(a.layers[0].index == 0 && a.layers[1].index == 1 && a.layers[2].index == 2);
    assert(a.layers[1].factor == 50 && a.layers[1].map.id[3][2] == 3);
    assert(a.prop_count == 2 && a.props[0].sprite && a.props[0].anim == PROP_FLICKER);
    assert(a.props[1].layer == 2 && !a.props[1].sprite); // default: top layer, built-in cloud
    assert(a.platform[0] && !a.platform[1]);
    assert(a.cycle_count == 1 && a.cycles[0].count == 3 && a.cycles[0].speed == 8);
    arena_free(&a);
    arena_free(&a); // safe twice

    const char *bad[] = {
        "",                                            // no layers
        "layer 0 0\nlayer 0 50\n",                     // the same layer twice
        "layer 0 101\n",                               // parallax past 100%
        "layer 8 0\n",                                 // no layer_8
        "layer 3 0\n",                                 // layer_3.map missing
        "layer 0 0\nprop torch 1 2 anim=spin\n",        // unknown animation
        "layer 0 0\nprop dragon 1 2\n",                 // no sprite, not built in
        "layer 0 0\nprop torch 1 2 layer=1\n",          // layer not listed
        "layer 0 0\nprop Torch 1 2\n",                  // names are lower case
        "layer 0 0\ncycle 14 speed=8\n",                // one colour cannot cycle
        "layer 0 0\ncycle 14 40 speed=8\n",             // no palette entry 40
        "layer 0 0\ncycle 14 15 speed=0\n",             // speed must be positive
        "layer 0 0\ncycle 14 15\n",                     // speed missing
        "layer 0 0\nplatform side torch\n",             // foe or player only
        "layer 0 0\nplatform foe nothing\n",            // sprite missing
        "layer 0 0\nfog on\n",                          // unknown line
    };
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++)
    {
        assert(!load_arena(bad[i], &a));
        assert(!a.layer_count && !a.tiles); // left empty
    }
    // A tile id past the end of the sheet (4 tiles: 00-03).
    map("layer_1.map", "..", 0, 0, "04");
    assert(!load_arena("layer 1 0\n", &a));
    // A tiled layer with no tiles.txt.
    remove(DIR "/tiles.txt");
    map("layer_1.map", "..", 0, 0, "00");
    assert(!load_arena("layer 1 0\n", &a));
    // A gradient-only arena needs no tile sheet.
    assert(load_arena("layer 0 0\n", &a) && !a.tiles);
    arena_free(&a);
    tiles();
}

static void test_draw_order(void)
{
    Framebuffer *fb = fb_create(CANVAS_W, CANVAS_H);
    assert(fb);
    Arena a;
    write("layer_0.map", "gradient 8 8\n");          // navy everywhere
    map("layer_1.map", "00", -1, -1, "");             // all red
    map("layer_2.map", "..", 1, 0, "01");             // one green tile at (32, 0)
    // Listed top layer first: drawing must still go 0, 1, 2.
    assert(load_arena("layer 2 100\nlayer 1 100\nlayer 0 0\n"
                      "prop torch 100 100 layer=1\nprop torch 40 10 layer=1\n",
                      &a));
    fb_clear(fb, 0);
    arena_draw(fb, &a, 0, 0, 0, 0);
    assert(fb->pixels[5 * CANVAS_W + 40] == palette[GREEN]); // layer 2 on top
    assert(fb->pixels[5 * CANVAS_W + 5] == palette[RED]);   // layer 1 over the sky
    // The torch (torch.txt, 2x2 orange) belongs to layer 1: drawn on the red.
    assert(fb->pixels[100 * CANVAS_W + 100] == palette[ORANGE]);
    assert(fb->pixels[10 * CANVAS_W + 40] == palette[GREEN]); // and under layer 2
    // Nothing is drawn under the message panel.
    assert(fb->pixels[MESSAGE_Y * CANVAS_W + 5] == 0);
    arena_free(&a);

    // The sky alone: a dithered navy to ice gradient uses only those two.
    write("layer_0.map", "gradient 8 11 dither\n");
    assert(load_arena("layer 0 0\n", &a));
    arena_draw(fb, &a, 0, 0, 0, 0);
    int ice = 0;
    for (int y = 0; y < MESSAGE_Y; y++)
        for (int x = 0; x < CANVAS_W; x++)
        {
            uint32_t c = fb->pixels[y * CANVAS_W + x];
            assert(c == palette[NAVY] || c == palette[ICE]);
            ice += c == palette[ICE];
        }
    assert(fb->pixels[0] == palette[NAVY] && fb->pixels[(MESSAGE_Y - 1) * CANVAS_W] == palette[ICE]);
    assert(ice > CANVAS_W * MESSAGE_Y / 3 && ice < CANVAS_W * MESSAGE_Y * 2 / 3);
    arena_free(&a);
    fb_destroy(fb);
}

static void test_parallax(void)
{
    // The ground (100%) never moves; a factor-0 layer takes the whole motion.
    assert(arena_offset(100, 7) == 0);
    assert(arena_offset(0, 7) == -7 && arena_offset(0, -7) == 7);
    assert(arena_offset(50, 8) == -4 && arena_offset(25, -8) == 6);
    assert(arena_offset(40, 0) == 0);

    Framebuffer *fb = fb_create(CANVAS_W, CANVAS_H);
    Arena a;
    write("layer_0.map", "gradient 8 8\n");
    map("layer_1.map", "..", 0, 1, "01"); // green at x 0-31, y 32-63
    map("layer_2.map", "..", 0, 4, "03"); // butter at x 0-31, y 128-159
    assert(load_arena("layer 0 0\nlayer 1 50\nlayer 2 100\n", &a));
    // A 10 px camera move: layer 1 shifts 5 px left and wraps to the right edge.
    arena_draw(fb, &a, 0, 10, 0, 0);
    assert(fb->pixels[40 * CANVAS_W + 0] == palette[GREEN]);
    assert(fb->pixels[40 * CANVAS_W + 26] == palette[GREEN]);
    assert(fb->pixels[40 * CANVAS_W + 27] == palette[NAVY]);
    assert(fb->pixels[40 * CANVAS_W + CANVAS_W - 5] == palette[GREEN]);
    assert(fb->pixels[40 * CANVAS_W + CANVAS_W - 6] == palette[NAVY]);
    assert(fb->pixels[130 * CANVAS_W + 0] == palette[BUTTER]); // the ground stays put
    assert(fb->pixels[130 * CANVAS_W + 31] == palette[BUTTER]);
    // A shake of (4, -6): stage_shake adds it to everything afterwards, so
    // layer 1 is drawn half of it the other way: (-2, +3) here.
    arena_draw(fb, &a, 0, 0, 4, -6);
    assert(fb->pixels[(32 + 3) * CANVAS_W + 0] == palette[GREEN]);
    assert(fb->pixels[(32 + 2) * CANVAS_W + 5] == palette[NAVY]);
    assert(fb->pixels[(32 + 3) * CANVAS_W + 29] == palette[GREEN]);
    assert(fb->pixels[(32 + 3) * CANVAS_W + 30] == palette[NAVY]);
    assert(fb->pixels[128 * CANVAS_W + 0] == palette[BUTTER]);
    arena_free(&a);

    // Camera sway: small, slow and off with --reduce-motion.
    int moves = 0, last = arena_sway(0);
    assert(last == 0);
    for (int t = 1; t <= 12 * LOGIC_HZ; t++)
    {
        int s = arena_sway(t);
        assert(s >= -4 && s <= 4);
        moves += s != last;
        last = s;
    }
    assert(moves > 0 && moves <= 20); // changes about once a second, not every frame
    options.reduce_motion = 1;
    for (int t = 0; t < 12 * LOGIC_HZ; t += 7)
        assert(arena_sway(t) == 0);
    options.reduce_motion = 0;
    fb_destroy(fb);
}

static void test_fallback(void)
{
    Arena a;
    arena_fallback(&a);
    assert(a.tiles && a.layer_count >= 2 && a.layers[0].map.kind == LAYER_GRADIENT);
    for (int i = 1; i < a.layer_count; i++)
        assert(a.layers[i - 1].index < a.layers[i].index);
    for (int i = 0; i < a.prop_count; i++)
        assert(prop_builtin(a.props[i].name));
    Framebuffer *fb = fb_create(CANVAS_W, CANVAS_H);
    for (int cam = -4; cam <= 4; cam += 4)
    {
        // No blank background anywhere in the arena, swayed or shaken.
        fb_clear(fb, 0);
        arena_draw(fb, &a, 0, cam, cam, -cam);
        for (int i = 0; i < CANVAS_W * MESSAGE_Y; i++)
            assert(fb->pixels[i] != 0);
    }
    // The ground the fighters stand on is sand.
    assert(fb->pixels[FOE_Y * CANVAS_W + 20] == palette[BUTTER] ||
           fb->pixels[FOE_Y * CANVAS_W + 21] == palette[BUTTER]);
    fb_destroy(fb);
    arena_free(&a);
}

int main(void)
{
    mkdir("build", 0755);
    mkdir(DIR, 0755);
    test_maps();
    test_arena_files();
    test_draw_order();
    test_parallax();
    test_fallback();
    puts("test_arena: all passed");
}
