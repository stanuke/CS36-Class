#include "arena.h"
#include "asset_reader.h"
#include "layout.h"
#include "present_sdl.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *const prop_anim_names[PROP_ANIMS] = {"still", "flicker", "bob",    "sway",
                                                 "drift", "crowd",   "twinkle"};
static const char *const builtin_props[] = {"torch", "banner", "cloud", "crowd"};

int prop_builtin(const char *name)
{
    for (size_t i = 0; i < sizeof builtin_props / sizeof *builtin_props; i++)
        if (!strcmp(name, builtin_props[i]))
            return 1;
    return 0;
}

// ---------------------------------------------------------------- loading

static int hex_digit(char c)
{
    const char *digits = "0123456789ABCDEF", *p = c ? strchr(digits, c) : NULL;
    return p ? (int)(p - digits) : -1;
}

int tilemap_load(Tilemap *t, const char *path)
{
    Reader r;
    memset(t, 0, sizeof *t);
    if (!reader_open(&r, path))
        return 0;
    if (reader_next(&r, 0) != 1)
        return reader_close(&r, 0);
    int a, b, n;
    char word[8], extra;
    if (!strncmp(r.text, "gradient", 8))
    {
        n = sscanf(r.text, "gradient%*[ \t]%3d%*[ \t]%3d %7s %c", &a, &b, word, &extra);
        if ((n != 2 && n != 3) || (n == 3 && strcmp(word, "dither")) || a < 0 ||
            a >= COLOR_COUNT || b < 0 || b >= COLOR_COUNT)
            return reader_close(&r, 0);
        *t = (Tilemap){.kind = LAYER_GRADIENT, .top = a, .bottom = b, .dither = n == 3};
        return reader_close(&r, reader_next(&r, 0) == 0);
    }
    if (sscanf(r.text, "size%*[ \t]%5d%*[ \t]%5d %c", &a, &b, &extra) != 2 || a != ARENA_COLS ||
        b != ARENA_ROWS)
        return reader_close(&r, 0);
    t->kind = LAYER_TILES;
    for (int y = 0; y < ARENA_ROWS; y++)
    {
        if (reader_next(&r, 0) != 1)
            return reader_close(&r, 0);
        const char *p = r.text;
        for (int x = 0; x < ARENA_COLS; x++)
        {
            p += strspn(p, " \t");
            int hi = hex_digit(p[0]), lo = hi < 0 ? -1 : hex_digit(p[1]);
            if (p[0] == '.' && p[1] == '.')
                t->id[y][x] = TILE_EMPTY;
            else if (lo >= 0)
                t->id[y][x] = (int16_t)(hi * 16 + lo);
            else
                return reader_close(&r, 0);
            p += 2;
        }
        if (p[strspn(p, " \t")])
            return reader_close(&r, 0);
    }
    return reader_close(&r, reader_next(&r, 0) == 0);
}

static int number(const char *s, int lo, int hi, int *out)
{
    char *end;
    long v = s && *s ? strtol(s, &end, 10) : 0;
    if (!s || !*s || *end || v < lo || v > hi)
        return 0;
    *out = (int)v;
    return 1;
}

static int valid_name(const char *s)
{
    size_t n = strlen(s);
    if (!n || n >= sizeof((Prop){0}).name)
        return 0;
    for (size_t i = 0; i < n; i++)
        if (!islower((unsigned char)s[i]) && !isdigit((unsigned char)s[i]) && s[i] != '_')
            return 0;
    return 1;
}

static int parse_line(Arena *a, char *line, char platform[2][32])
{
    char *tok[12];
    int n = 0;
    for (char *t = strtok(line, " \t"); t; t = strtok(NULL, " \t"))
        if (n < 12)
            tok[n++] = t;
        else
            return 0;
    if (!strcmp(tok[0], "name") && n >= 2)
    {
        a->name[0] = 0;
        for (int i = 1; i < n; i++)
        {
            if (strlen(a->name) + strlen(tok[i]) + 2 > sizeof a->name)
                return 0;
            if (i > 1)
                strcat(a->name, " ");
            strcat(a->name, tok[i]);
        }
        return 1;
    }
    if (!strcmp(tok[0], "layer"))
    {
        Layer l = {0};
        if (n != 3 || a->layer_count >= ARENA_LAYERS ||
            !number(tok[1], 0, ARENA_LAYERS - 1, &l.index) || !number(tok[2], 0, 100, &l.factor))
            return 0;
        int at = a->layer_count;
        for (int i = 0; i < a->layer_count; i++)
            if (a->layers[i].index == l.index)
                return 0;
            else if (a->layers[i].index > l.index && at == a->layer_count)
                at = i;
        memmove(&a->layers[at + 1], &a->layers[at], (a->layer_count - at) * sizeof l);
        a->layers[at] = l;
        a->layer_count++;
        return 1;
    }
    if (!strcmp(tok[0], "prop"))
    {
        Prop p = {.layer = -1};
        if (n < 4 || n > 6 || a->prop_count >= ARENA_PROPS || !valid_name(tok[1]) ||
            !number(tok[2], -CANVAS_W, 2 * CANVAS_W, &p.x) ||
            !number(tok[3], -CANVAS_H, 2 * CANVAS_H, &p.y))
            return 0;
        strcpy(p.name, tok[1]);
        int seen_layer = 0, seen_anim = 0;
        for (int i = 4; i < n; i++)
            if (!strncmp(tok[i], "layer=", 6) && !seen_layer++)
            {
                if (!number(tok[i] + 6, 0, ARENA_LAYERS - 1, &p.layer))
                    return 0;
            }
            else if (!strncmp(tok[i], "anim=", 5) && !seen_anim++)
            {
                int k = 0;
                while (k < PROP_ANIMS && strcmp(tok[i] + 5, prop_anim_names[k]))
                    k++;
                if (k == PROP_ANIMS)
                    return 0;
                p.anim = (PropAnim)k;
            }
            else
                return 0;
        a->props[a->prop_count++] = p;
        return 1;
    }
    if (!strcmp(tok[0], "platform"))
    {
        int slot = n != 3 ? -1 : !strcmp(tok[1], "player") ? 1 : !strcmp(tok[1], "foe") ? 0 : -1;
        if (slot < 0 || platform[slot][0] || !valid_name(tok[2]))
            return 0;
        strcpy(platform[slot], tok[2]);
        return 1;
    }
    if (!strcmp(tok[0], "cycle"))
    {
        Cycle c = {0};
        if (n < 4 || n > CYCLE_COLORS + 2 || a->cycle_count >= ARENA_CYCLES ||
            strncmp(tok[n - 1], "speed=", 6) || !number(tok[n - 1] + 6, 1, 600, &c.speed))
            return 0;
        for (int i = 1; i < n - 1; i++)
        {
            int index;
            if (!number(tok[i], 0, COLOR_COUNT - 1, &index))
                return 0;
            c.index[c.count++] = (uint8_t)index;
        }
        a->cycles[a->cycle_count++] = c;
        return 1;
    }
    return 0;
}

static int fail(Arena *a, const char *path, const char *why)
{
    fprintf(stderr, "%s: %s\n", path, why);
    arena_free(a);
    return 0;
}

int arena_load(Arena *a, const char *dir)
{
    char path[512], platform[2][32] = {{0}};
    memset(a, 0, sizeof *a);
    snprintf(path, sizeof path, "%s/arena.txt", dir);
    Reader r;
    if (!reader_open(&r, path))
        return 0;
    int rc;
    while ((rc = reader_next(&r, 0)) == 1)
        if (!parse_line(a, r.text, platform))
            break;
    if (!reader_close(&r, rc == 0))
        return fail(a, path, "arena not loaded");
    if (!a->layer_count)
        return fail(a, path, "no layers");
    if (!a->name[0])
    {
        const char *slash = strrchr(dir, '/');
        snprintf(a->name, sizeof a->name, "%s", slash ? slash + 1 : dir);
    }
    int tiled = 0;
    for (int i = 0; i < a->layer_count; i++)
    {
        snprintf(path, sizeof path, "%s/layer_%d.map", dir, a->layers[i].index);
        if (!tilemap_load(&a->layers[i].map, path))
            return fail(a, path, "layer map not loaded");
        tiled |= a->layers[i].map.kind == LAYER_TILES;
    }
    if (tiled)
    {
        snprintf(path, sizeof path, "%s/tiles.txt", dir);
        a->tiles = sprite4_load(path);
        if (!a->tiles || a->tiles->w % ARENA_TILE || a->tiles->h % ARENA_TILE)
            return fail(a, path, "tile sheet missing or not made of 32x32 tiles");
        a->tile_count = (a->tiles->w / ARENA_TILE) * (a->tiles->h / ARENA_TILE);
        for (int i = 0; i < a->layer_count; i++)
            for (int y = 0; y < ARENA_ROWS; y++)
                for (int x = 0; x < ARENA_COLS; x++)
                    if (a->layers[i].map.id[y][x] >= a->tile_count)
                    {
                        snprintf(path, sizeof path, "%s/layer_%d.map", dir, a->layers[i].index);
                        return fail(a, path, "tile id past the end of tiles.txt");
                    }
    }
    for (int i = 0; i < a->prop_count; i++)
    {
        Prop *p = &a->props[i];
        int found = p->layer < 0;
        for (int j = 0; j < a->layer_count; j++)
            found |= a->layers[j].index == p->layer;
        if (p->layer < 0)
            p->layer = a->layers[a->layer_count - 1].index;
        snprintf(path, sizeof path, "%s/%s.txt", dir, p->name);
        if (!found)
            return fail(a, path, "prop on a layer the arena does not list");
        FILE *f = fopen(path, "r");
        if (f)
        {
            fclose(f);
            if (!(p->sprite = sprite4_load(path)))
                return fail(a, path, "prop sprite not loaded");
        }
        else if (!prop_builtin(p->name))
            return fail(a, path, "prop has no sprite and is not built in");
    }
    for (int i = 0; i < 2; i++)
        if (platform[i][0])
        {
            snprintf(path, sizeof path, "%s/%s.txt", dir, platform[i]);
            if (!(a->platform[i] = sprite4_load(path)))
                return fail(a, path, "platform sprite not loaded");
        }
    return 1;
}

void arena_free(Arena *a)
{
    free(a->tiles);
    for (int i = 0; i < a->prop_count; i++)
        free(a->props[i].sprite);
    free(a->platform[0]);
    free(a->platform[1]);
    memset(a, 0, sizeof *a);
}

// ---------------------------------------------------------------- built-in Colosseum

// Local colours of the built-in tile sheet (local 0 stays transparent).
enum
{
    T_CLEAR,
    T_STONE,
    T_MORTAR,
    T_LEATHER,
    T_SHADOW,
    T_SAND,
    T_GRAIN,
    T_STEP_DARK,
    T_STEP,
    T_LIGHT,
    T_STEP_LIGHT,
    T_SAND_DARK
};
enum
{
    TILE_WALL,
    TILE_ARCH,
    TILE_LEDGE,
    TILE_STANDS,
    TILE_SAND,
    TILE_EDGE,
    FALLBACK_TILES
};

static int wall_pixel(int x, int y)
{
    int row = y / 16, joint = row % 2 ? 31 : 15;
    if (y % 16 == 15 || x == joint)
        return T_MORTAR;
    return y % 16 == 0 || x == (joint + 1) % 32 ? T_LIGHT : T_STONE;
}

static int fallback_pixel(int tile, int x, int y)
{
    switch (tile)
    {
    case TILE_ARCH:
    {
        // An open archway: a dark doorway under a round top, with a wood rim.
        int dx = x - 16, dy = y < 14 ? y - 14 : 0;
        int inside = dx * dx * 196 + dy * dy * 121 <= 121 * 196 && y >= 4;
        int rim = dx * dx * 256 + dy * dy * 169 <= 169 * 256 && y >= 1;
        if (inside)
            return y > 27 ? T_LEATHER : T_SHADOW;
        return rim ? T_MORTAR : wall_pixel(x, y);
    }
    case TILE_LEDGE:
        if (y < 2)
            return T_LIGHT;
        if (y < 6)
            return T_MORTAR;
        if (y == 6)
            return T_SHADOW;
        return wall_pixel(x, y);
    case TILE_STANDS:
        return y % 8 < 2 ? T_STEP_LIGHT : y % 8 == 7 ? T_STEP_DARK : T_STEP;
    case TILE_EDGE:
        if (y < 3 || (y < 6 && (x + y) % 2))
            return T_SAND_DARK;
        // fall through
    case TILE_SAND:
        if ((x * 7 + y * 13) % 23 == 0)
            return T_GRAIN;
        return (x * 11 + y * 5) % 37 == 0 ? T_STONE : T_SAND;
    default:
        return wall_pixel(x, y);
    }
}

void arena_fallback(Arena *a)
{
    memset(a, 0, sizeof *a);
    strcpy(a->name, "Sunlit Colosseum");
    int w = FALLBACK_TILES * ARENA_TILE, h = ARENA_TILE;
    Sprite4 *s = calloc(1, sizeof *s + (size_t)(w * h + 1) / 2);
    if (s)
    {
        *s = (Sprite4){.w = w,
                       .h = h,
                       .pal = {INK, PARCHMENT, WOOD, LEATHER, DARK_LEATHER, BUTTER, GOLD, CHARCOAL,
                               SLATE, CREAM, STEEL, DARK_GOLD}};
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                int i = y * w + x;
                s->pixels[i / 2] |= fallback_pixel(x / ARENA_TILE, x % ARENA_TILE, y) << (4 * (i % 2));
            }
        a->tiles = s;
        a->tile_count = FALLBACK_TILES;
    }
    // Layer 0: dithered sky. Layer 1 (40%): stands and the arched wall.
    // Layer 2 (100%): the sand floor the fighters stand on.
    a->layer_count = 3;
    a->layers[0] = (Layer){.index = 0, .factor = 0,
                           .map = {.kind = LAYER_GRADIENT, .top = SKY, .bottom = ICE, .dither = 1}};
    for (int l = 1; l < 3; l++)
    {
        a->layers[l] = (Layer){.index = l, .factor = l == 1 ? 40 : 100};
        for (int y = 0; y < ARENA_ROWS; y++)
            for (int x = 0; x < ARENA_COLS; x++)
            {
                int id = l == 1 ? (y == 2   ? TILE_STANDS
                                   : y == 3 ? TILE_LEDGE
                                   : y == 4 ? (x % 2 ? TILE_WALL : TILE_ARCH)
                                            : TILE_EMPTY)
                                : (y == 5 ? TILE_EDGE : y > 5 ? TILE_SAND : TILE_EMPTY);
                a->layers[l].map.id[y][x] = (int16_t)(s ? id : TILE_EMPTY);
            }
    }
    static const Prop props[] = {
        {"cloud", 70, 30, 0, PROP_DRIFT, NULL},   {"cloud", 330, 18, 0, PROP_DRIFT, NULL},
        {"cloud", 520, 42, 0, PROP_DRIFT, NULL},  {"crowd", 0, 70, 1, PROP_CROWD, NULL},
        {"banner", 48, 98, 1, PROP_SWAY, NULL},   {"banner", 304, 98, 1, PROP_SWAY, NULL},
        {"banner", 560, 98, 1, PROP_SWAY, NULL},  {"torch", 176, 126, 1, PROP_FLICKER, NULL},
        {"torch", 432, 126, 1, PROP_FLICKER, NULL}};
    a->prop_count = sizeof props / sizeof *props;
    memcpy(a->props, props, sizeof props);
    a->cycle_count = 1;
    a->cycles[0] = (Cycle){.count = 2, .speed = 8, .index = {RED, ORANGE}};
}

// ---------------------------------------------------------------- drawing

int arena_offset(int factor, int motion) { return motion * (factor - 100) / 100; }

int arena_sway(int tick)
{
    if (options.reduce_motion || options.lite)
        return 0;
    // Four pixels each way over 12 seconds: the offset changes about once a
    // second, so a VNC stream only resends the moving layers that often.
    return (int)lround(4.0 * sin(tick * 6.283185307179586 / (12 * LOGIC_HZ)));
}

static void put(Framebuffer *fb, int x, int y, int bottom, uint32_t color)
{
    if (x >= 0 && x < fb->width && y >= 0 && y < bottom)
        fb->pixels[y * fb->width + x] = color;
}

static void rect(Framebuffer *fb, int x, int y, int w, int h, int bottom, uint32_t color)
{
    for (int j = y < 0 ? 0 : y; j < y + h && j < bottom; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < fb->width; i++)
            fb->pixels[j * fb->width + i] = color;
}

static void draw_sprite(Framebuffer *fb, const Sprite4 *s, int x, int y, int bottom,
                        const uint32_t *colors)
{
    for (int j = 0; j < s->h; j++)
        for (int k = 0; k < s->w; k++)
        {
            int i = j * s->w + k, local = (s->pixels[i / 2] >> (4 * (i % 2))) & 15;
            if (local)
                put(fb, x + k - s->ax, y + j - s->ay, bottom, colors[s->pal[local]]);
        }
}

static void draw_tile(Framebuffer *fb, const Sprite4 *sheet, int tile, int x, int y, int bottom,
                      const uint32_t *colors)
{
    if (x <= -ARENA_TILE || x >= fb->width || y <= -ARENA_TILE || y >= bottom)
        return;
    int cols = sheet->w / ARENA_TILE, tx = tile % cols * ARENA_TILE, ty = tile / cols * ARENA_TILE;
    for (int j = 0; j < ARENA_TILE; j++)
    {
        if (y + j < 0 || y + j >= bottom)
            continue;
        uint32_t *row = fb->pixels + (y + j) * fb->width;
        for (int k = 0; k < ARENA_TILE; k++)
        {
            int px = x + k, i = (ty + j) * sheet->w + tx + k;
            int local = (sheet->pixels[i / 2] >> (4 * (i % 2))) & 15;
            if (local && px >= 0 && px < fb->width)
                row[px] = colors[sheet->pal[local]];
        }
    }
}

// 4x4 ordered dither: a two-colour sky reads as a smooth gradient.
static const uint8_t bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

static void draw_gradient(Framebuffer *fb, const Tilemap *t, int oy, int bottom,
                          const uint32_t *colors)
{
    int span = MESSAGE_Y - 1;
    for (int y = 0; y < bottom; y++)
    {
        int at = y - oy < 0 ? 0 : y - oy > span ? span : y - oy;
        uint32_t *row = fb->pixels + y * fb->width;
        if (!t->dither)
        {
            uint32_t c = gfx_lerp_color(colors[t->top], colors[t->bottom], (double)at / span);
            for (int x = 0; x < fb->width; x++)
                row[x] = c;
            continue;
        }
        int level = at * 17 / (span + 1); // 0 all top colour .. 16 all bottom colour
        for (int x = 0; x < fb->width; x++)
            row[x] = colors[bayer[y & 3][x & 3] < level ? t->bottom : t->top];
    }
}

static void draw_layer(Framebuffer *fb, const Arena *a, const Layer *l, int ox, int oy, int bottom,
                       const uint32_t *colors)
{
    if (l->map.kind == LAYER_GRADIENT)
    {
        draw_gradient(fb, &l->map, oy, bottom, colors);
        return;
    }
    if (!a->tiles)
        return;
    int width = ARENA_COLS * ARENA_TILE, sx = (ox % width + width) % width;
    for (int y = 0; y < ARENA_ROWS; y++)
        for (int x = 0; x < ARENA_COLS; x++)
        {
            int id = l->map.id[y][x];
            if (id == TILE_EMPTY)
                continue;
            // The map wraps sideways, so a swaying layer never shows a gap.
            draw_tile(fb, a->tiles, id, x * ARENA_TILE + sx, y * ARENA_TILE + oy, bottom, colors);
            draw_tile(fb, a->tiles, id, x * ARENA_TILE + sx - width, y * ARENA_TILE + oy, bottom,
                      colors);
        }
}

// ---------------------------------------------------------------- ambient (plan 3.2)
// Everything here is worked out from the tick alone, so the same tick always
// draws the same scene, and only small patches change from frame to frame
// (VNC sends just the changed regions).

static unsigned mix(unsigned v);

const char *const arena_dirs[ARENA_KINDS] = {"colosseum", "forest", "forge", "castle"};

ArenaKind arena_for_level(int level)
{
    return level >= 8 ? ARENA_CASTLE : level >= 5 ? ARENA_FORGE : level >= 3 ? ARENA_FOREST
                                                                             : ARENA_COLOSSEUM;
}

ArenaKind arena_for_seed(unsigned seed) { return (ArenaKind)(mix(seed ^ 0xA2E4A5u) % ARENA_KINDS); }

ArenaKind arena_choose(int random, unsigned seed, int level)
{
    return random ? arena_for_seed(seed) : arena_for_level(level);
}

int arena_open(Arena *a, const char *root, ArenaKind kind)
{
    ArenaKind tries[2] = {kind, ARENA_COLOSSEUM};
    for (int i = 0; i < 2 - (kind == ARENA_COLOSSEUM); i++)
    {
        char dir[256], path[300];
        snprintf(dir, sizeof dir, "%s/%s", root, arena_dirs[tries[i]]);
        snprintf(path, sizeof path, "%s/arena.txt", dir);
        // No art yet is normal (stay quiet); broken art says why, then falls back.
        FILE *f = fopen(path, "r");
        if (f)
            fclose(f);
        if (f && arena_load(a, dir))
            return (int)tries[i];
    }
    arena_fallback(a);
    return -1;
}

static unsigned mix(unsigned v)
{
    v ^= v >> 16;
    v *= 0x7feb352du;
    v ^= v >> 15;
    v *= 0x846ca68bu;
    return v ^ (v >> 16);
}

void arena_colors(const Arena *a, int tick, uint32_t colors[COLOR_COUNT])
{
    memcpy(colors, palette, sizeof palette);
    for (int i = 0; i < a->cycle_count; i++)
    {
        const Cycle *c = &a->cycles[i];
        int step = (tick < 0 ? 0 : tick) / c->speed;
        for (int k = 0; k < c->count; k++)
            colors[c->index[k]] = palette[c->index[(k + step) % c->count]];
    }
}

int flame_height(int x, int tick)
{
    return mix((unsigned)(tick / 6) * 31u + (unsigned)x) % 3; // a new flame every 6 ticks
}

int crowd_lift(int group, int tick)
{
    if (options.lite)
        return 0;
    // A wave runs along the stands: three groups up at a time, one group
    // further every 8 ticks; it crosses in about 2 s and comes round every 6.4 s.
    int at = (tick / 8) % (CROWD_GROUPS * 3), g = group % CROWD_GROUPS;
    return g >= at - 2 && g <= at;
}

int prop_motion(const Prop *p, int tick, int *dx, int *dy)
{
    *dx = *dy = 0;
    int phase = p->x / 8 + p->y; // props of one kind move out of step
    switch (p->anim)
    {
    case PROP_BOB:
        *dy = -((tick / 30 + phase) % 2);
        break;
    case PROP_SWAY:
        if (!options.lite)
            *dx = (int[]){0, 1, 0, -1}[(tick / 40 + phase) % 4];
        break;
    case PROP_DRIFT:
    {
        // 1 px every 8 ticks, wrapping past the right edge back to the left.
        int span = CANVAS_W + 2 * DRIFT_MARGIN, at = (p->x + DRIFT_MARGIN + tick / 8) % span;
        *dx = at - DRIFT_MARGIN - p->x;
        break;
    }
    case PROP_CROWD:
        if (p->sprite)
            *dy = -crowd_lift(p->x / 32, tick);
        break;
    case PROP_TWINKLE:
        return mix((unsigned)(tick / 20) * 131u + (unsigned)(p->x * 7 + p->y)) % 4 != 0;
    default:
        break;
    }
    return 1;
}

// Built-in props, drawn from palette colours so cycles recolour them too.
static void draw_builtin(Framebuffer *fb, const Prop *p, int x, int y, int bottom, int tick,
                         const uint32_t *colors)
{
    if (!strcmp(p->name, "torch"))
    {
        int lift = p->anim == PROP_FLICKER ? flame_height(p->x, tick) : 1;
        rect(fb, x - 1, y - 14, 3, 14, bottom, colors[DARK_LEATHER]);
        rect(fb, x - 3, y - 16, 7, 2, bottom, colors[DARK_GOLD]);
        rect(fb, x - 2, y - 21 - lift, 5, 5 + lift, bottom, colors[RED]);
        rect(fb, x - 1, y - 23 - lift, 3, 6 + lift, bottom, colors[ORANGE]);
        rect(fb, x, y - 20, 1, 3, bottom, colors[BUTTER]);
    }
    else if (!strcmp(p->name, "banner"))
    {
        rect(fb, x - 8, y, 17, 2, bottom, colors[DARK_GOLD]);
        rect(fb, x - 6, y + 2, 13, 24, bottom, colors[CRIMSON]);
        for (int i = 0; i < 6; i++) // a pointed hem
            rect(fb, x - 6 + i, y + 26 + i, 13 - 2 * i, 1, bottom, colors[CRIMSON]);
        rect(fb, x - 6, y + 22, 13, 1, bottom, colors[GOLD]);
        rect(fb, x - 2, y + 8, 5, 7, bottom, colors[BUTTER]);
    }
    else if (!strcmp(p->name, "cloud"))
    {
        int r[3][3] = {{-12, 0, 9}, {0, -4, 12}, {14, 1, 8}};
        for (int i = 0; i < 3; i++)
            for (int j = -r[i][2]; j <= r[i][2]; j++)
                for (int k = -2 * r[i][2]; k <= 2 * r[i][2]; k++)
                    if (k * k + 4 * j * j <= 4 * r[i][2] * r[i][2])
                        put(fb, x + r[i][0] + k, y + r[i][1] + j, bottom,
                            colors[j > r[i][2] / 2 ? CREAM : WHITE]);
    }
    else if (!strcmp(p->name, "crowd"))
    {
        static const uint8_t skin[] = {SKIN, DARK_SKIN, LIGHT_SKIN},
                             cloth[] = {CRIMSON, ROYAL, LEAF, GOLD, VIOLET, SKY, CREAM};
        for (int row = 0; row < 2; row++)
            for (int i = 0; i < CANVAS_W / 8 + 2; i++)
            {
                unsigned h = (unsigned)(i * 2654435761u + row * 40503u) >> 7;
                int hx = x + i * 8 + row * 4 - 8, hy = y + row * 12;
                if (p->anim == PROP_CROWD)
                    hy -= crowd_lift(i * CROWD_GROUPS / (CANVAS_W / 8 + 2), tick);
                hx = ((hx % CANVAS_W) + CANVAS_W) % CANVAS_W - 4;
                rect(fb, hx, hy + 4, 6, 5, bottom, colors[cloth[h % 7]]);
                rect(fb, hx + 1, hy, 4, 4, bottom, colors[skin[h / 7 % 3]]);
            }
    }
}

static void draw_prop(Framebuffer *fb, const Prop *p, int ox, int oy, int bottom, int tick,
                      const uint32_t *colors)
{
    int mx, my;
    if (!prop_motion(p, tick, &mx, &my))
        return;
    if (p->sprite)
        draw_sprite(fb, p->sprite, p->x + ox + mx, p->y + oy + my, bottom, colors);
    else
        draw_builtin(fb, p, p->x + ox + mx, p->y + oy + my, bottom, tick, colors);
}

void arena_draw(Framebuffer *fb, const Arena *a, int tick, int cam, int dx, int dy)
{
    int bottom = fb->height < MESSAGE_Y ? fb->height : MESSAGE_Y;
    uint32_t colors[COLOR_COUNT];
    arena_colors(a, tick, colors);
    for (int i = 0; i < a->layer_count; i++)
    {
        const Layer *l = &a->layers[i];
        int ox = arena_offset(l->factor, cam + dx), oy = arena_offset(l->factor, dy);
        draw_layer(fb, a, l, ox, oy, bottom, colors);
        for (int j = 0; j < a->prop_count; j++)
            if (a->props[j].layer == l->index)
                draw_prop(fb, &a->props[j], ox, oy, bottom, tick, colors);
    }
}
