// Arena Battle: layered arena backgrounds (plan 3.1, contract 4.4)
// arena.h: loads arenas/<arena>/ (arena.txt, tiles.txt, layer_<n>.map) and
// draws its layers back to front with parallax. Every arena is 20x12 tiles
// of 32x32 pixels; layer 0 is usually a dithered gradient sky. When no art
// is on disk, arena_fallback() builds the Sunlit Colosseum in code so the
// battle never shows a blank background.

#ifndef ARENA_H
#define ARENA_H

#include "sprite4b.h"

enum
{
    ARENA_TILE = 32,   // tile side in pixels
    ARENA_COLS = 20,   // map width in tiles (640 px)
    ARENA_ROWS = 12,   // map height in tiles (384 px)
    ARENA_LAYERS = 8,  // layer_0.map .. layer_7.map
    ARENA_PROPS = 24,
    ARENA_CYCLES = 4,
    CYCLE_COLORS = 8,
    TILE_EMPTY = -1,   // ".." in a map
    CROWD_GROUPS = 16, // the built-in crowd bobs in this many groups
    DRIFT_MARGIN = 64  // drifting props leave this far past the edge before wrapping
};

// layer_<n>.map: a grid of tile ids, or (sky layers) a two-colour gradient.
typedef enum
{
    LAYER_TILES,
    LAYER_GRADIENT
} LayerKind;

typedef struct
{
    LayerKind kind;
    int top, bottom, dither;              // LAYER_GRADIENT: palette indices
    int16_t id[ARENA_ROWS][ARENA_COLS];   // LAYER_TILES: tile number or TILE_EMPTY
} Tilemap;

// One `layer <n> <parallax>` line of arena.txt and its map.
typedef struct
{
    int index;  // n in layer_<n>.map; layers draw in increasing n
    int factor; // parallax in percent: 0 far sky, 100 the ground the fighters stand on
    Tilemap map;
} Layer;

// How a prop moves (plan 3.2); `anim=` in arena.txt.
typedef enum
{
    PROP_STILL,
    PROP_FLICKER, // torches: the flame jumps
    PROP_BOB,     // up and down a pixel
    PROP_SWAY,    // left and right a pixel (canopy, banners)
    PROP_DRIFT,   // slides across the sky and wraps (clouds)
    PROP_CROWD,   // groups of heads bob out of step
    PROP_TWINKLE, // blinks on and off (stars, windows)
    PROP_ANIMS
} PropAnim;
extern const char *const prop_anim_names[PROP_ANIMS];

// `prop <name> <x> <y> [layer=<n>] [anim=<kind>]`: arenas/<arena>/<name>.txt,
// or one of the built-in props (torch, banner, cloud, crowd) drawn in code.
typedef struct
{
    char name[32];
    int x, y, layer;
    PropAnim anim;
    Sprite4 *sprite; // NULL: built-in prop
} Prop;

// `cycle <i0> <i1> ... speed=<ticks>`: those palette entries rotate colours.
typedef struct
{
    int count, speed;
    uint8_t index[CYCLE_COLORS];
} Cycle;

typedef struct
{
    char name[48];
    Sprite4 *tiles; // tiles.txt, numbered left to right, top to bottom
    int tile_count;
    int layer_count;
    Layer layers[ARENA_LAYERS]; // sorted by index
    int prop_count;
    Prop props[ARENA_PROPS];
    int cycle_count;
    Cycle cycles[ARENA_CYCLES];
    Sprite4 *platform[2]; // `platform foe|player <name>`; NULL draws the default ellipse
} Arena;

/** @brief Reads a layer map: `size 20 12` and 12 rows of 20 two-digit hex ids
 *         (`..` empty, spaces between ids optional), or one line
 *         `gradient <top> <bottom> [dither]`. 0 (and a message) if malformed. */
int tilemap_load(Tilemap *t, const char *path);

/** @brief Loads arenas/<arena>/ from dir: arena.txt, tiles.txt (if any layer
 *         has tiles), every layer map and prop sprite, checking tile ids fit
 *         the tile sheet. On failure *a is left empty and 0 is returned. */
int arena_load(Arena *a, const char *dir);

/** @brief The built-in Sunlit Colosseum: tiles drawn in code from palette colours. */
void arena_fallback(Arena *a);

/** @brief Frees the tile sheet and sprites and empties *a (safe twice). */
void arena_free(Arena *a);

// Arena choice (plan 3.3).
typedef enum
{
    ARENA_COLOSSEUM, // Sunlit Colosseum: levels 1-2, and the fallback
    ARENA_FOREST,    // Forest Ruins: levels 3-4
    ARENA_FORGE,     // Volcanic Forge: levels 5-7
    ARENA_CASTLE,    // Moonlit Castle: level 8 and up
    ARENA_KINDS
} ArenaKind;
extern const char *const arena_dirs[ARENA_KINDS]; // folder names under arenas/

/** @brief The arena for the highest fighter level: 1-2, 3-4, 5-7, 8+. */
ArenaKind arena_for_level(int level);

/** @brief A seeded pick from its own hash of seed: never calls rand(), so
 *         the game's rolls stay the same whichever arena comes up. */
ArenaKind arena_for_seed(unsigned seed);

/** @brief arena_for_seed(seed) if random, else arena_for_level(level). */
ArenaKind arena_choose(int random, unsigned seed, int level);

/**
 * @brief Loads root/<arena_dirs[kind]>/. If that is missing or broken it
 *        tries the Colosseum folder, then builds the built-in Colosseum, so
 *        it always gives an arena. Missing folders are skipped quietly.
 * @return The kind loaded from disk, or -1 for the built-in Colosseum.
 */
int arena_open(Arena *a, const char *root, ArenaKind kind);

/** @brief Whether name is a prop drawn in code (needs no sprite file). */
int prop_builtin(const char *name);

/**
 * @brief Pixel shift of a layer at factor (percent) for camera motion of
 *        `motion` pixels. The camera is locked on the fighters (factor 100),
 *        and the screen shake moves the whole arena afterwards, so a layer
 *        is drawn (factor - 100)% of the motion away: a factor-0 sky ends up
 *        still, a factor-50 wall moves half as much as the ground.
 */
int arena_offset(int factor, int motion);

/** @brief Camera sway in pixels at tick: slow and small (VNC streaming);
 *         0 with --lite or --reduce-motion. */
int arena_sway(int tick);

// Ambient animation (plan 3.2): all from the tick, nothing stored.

/** @brief The palette with the arena's colour cycles turned `tick` ticks on. */
void arena_colors(const Arena *a, int tick, uint32_t colors[COLOR_COUNT]);

/**
 * @brief Where a prop's animation puts it at tick, as (*dx, *dy) from its
 *        place. Drift slides 1 px per 8 ticks and wraps; bob and sway move a
 *        pixel; sway and the crowd stay still with --lite.
 * @return 0 if the prop is hidden this tick (a twinkle's off beat), else 1.
 */
int prop_motion(const Prop *p, int tick, int *dx, int *dy);

/** @brief How far (0 or 1 px) crowd group 0..CROWD_GROUPS-1 is up at tick. */
int crowd_lift(int group, int tick);

/** @brief Extra height (0-2 px) of the built-in torch flame at x. */
int flame_height(int x, int tick);

/**
 * @brief Draws every layer back to front, each prop right after its layer.
 *        cam is the camera sway, (dx, dy) this frame's screen shake.
 */
void arena_draw(Framebuffer *fb, const Arena *a, int tick, int cam, int dx, int dy);

#endif // ARENA_H
