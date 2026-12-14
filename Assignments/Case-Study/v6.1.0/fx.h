// Arena Battle: particles and projectiles (plan 2.6)
// fx.h: a fixed pool of particles (no allocation per frame) driven by its
// own seeded generator, so effects are repeatable in snapshots and never
// touch the game's rand() rolls. Drawn with gfx primitives in palette
// colours; VFX sprites under sprites/vfx/ are used when they exist.

#ifndef FX_H
#define FX_H

#include <stdint.h>
#include "gfx.h"

enum
{
    MAX_PARTICLES = 256,
    FX_ONE = 16 // particle positions are in 1/16 pixels
};

// The look of a move: projectile, trail and impact colours (plan 6 VFX list).
typedef enum
{
    VFX_ARCANE,
    VFX_FIRE,
    VFX_FROST,
    VFX_SPARK,
    VFX_VOID,
    VFX_SLASH,
    VFX_EARTH,
    VFX_BLOOD,
    VFX_STYLES
} VfxStyle;

// Particle bursts a cue can ask for.
typedef enum
{
    EMIT_TRAIL,   // behind a projectile, in the move's colours
    EMIT_IMPACT,  // impact star on a hit
    EMIT_CRIT,    // bigger, golden crit burst
    EMIT_PUFF,    // grey puff on a miss or dodge
    EMIT_HEAL,    // rising green sparkle
    EMIT_DUST,    // ground dust for quakes
    EMIT_NUKE,    // the whole arena
    EMIT_FLAME,   // a burning fighter's flames
    EMIT_MOTE     // lifesteal motes drifting home
} Emitter;

typedef struct
{
    int16_t x, y, vx, vy; // 1/16 px and 1/16 px per tick
    uint8_t color, life, age, size; // life 0 = free slot
    int8_t gravity;                 // added to vy every tick
} Particle;

typedef struct
{
    Particle p[MAX_PARTICLES];
    uint32_t seed;
    int live; // particles alive right now
} Particles;

/** @brief Empties the pool and seeds its generator (separate from rand()). */
void fx_seed(Particles *fx, uint32_t seed);

/** @brief Next number from the pool's own xorshift generator. */
uint32_t fx_rand(Particles *fx);

/** @brief The style of a move id (NO_MOVE and unknown ids get VFX_ARCANE). */
VfxStyle fx_style(int move);

/** @brief Dark, base and light palette indices of a style. */
const uint8_t *fx_colors(VfxStyle style);

/** @brief How many particles a burst of count makes: half with --lite. */
int fx_count(int count);

/**
 * @brief Spawns a burst at (x, y) pixels into free slots. When the pool is
 *        full the rest are dropped, never allocated.
 * @return How many were spawned.
 */
int fx_emit(Particles *fx, Emitter kind, VfxStyle style, int x, int y, int count);

/** @brief One 60 Hz tick: move, apply gravity or lift, age and free particles. */
void fx_step(Particles *fx);

/** @brief Draws every live particle. */
void fx_draw(Framebuffer *fb, const Particles *fx);

/**
 * @brief Where a projectile is `elapsed` of `length` ticks into its flight
 *        from (x0, y0) to (x1, y1): a straight line lifted by a low arc.
 */
void fx_path(int x0, int y0, int x1, int y1, int elapsed, int length, int *x, int *y);

/** @brief Draws the style's projectile at (x, y): its VFX sprite if there is one. */
void fx_projectile(Framebuffer *fb, VfxStyle style, int x, int y, int tick);

// Status overlays (plan 2.7), drawn from the tick alone so they never stop
// while the effect lasts. (x, feet) is where the fighter stands, size its height.

/** @brief Flames licking up a burning fighter. */
void fx_burning(Framebuffer *fb, int x, int feet, int size, int tick);

/** @brief Three stars circling a stunned fighter's head. */
void fx_stunned(Framebuffer *fb, int x, int feet, int size, int tick);

/** @brief Green motes streaming from (x0, y0) to the healer at (x1, y1). */
void fx_motes(Framebuffer *fb, int x0, int y0, int x1, int y1, int elapsed);

#endif // FX_H
