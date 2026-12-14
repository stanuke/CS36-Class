#include "fx.h"
#include "moves.h"
#include "palette.h"
#include "present_sdl.h"
#include "ui.h"
#include <stdio.h>

void fx_seed(Particles *fx, uint32_t seed)
{
    *fx = (Particles){.seed = seed ? seed : 1};
}

uint32_t fx_rand(Particles *fx)
{
    uint32_t x = fx->seed; // xorshift32: tiny, and the same on every compiler
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return fx->seed = x;
}

static int roll(Particles *fx, int lo, int hi) { return lo + (int)(fx_rand(fx) % (uint32_t)(hi - lo + 1)); }

VfxStyle fx_style(int move)
{
    static const uint8_t styles[MOVE_COUNT] = {
        [MOVE_ARCANE_BOLT] = VFX_ARCANE,     [MOVE_FIREBALL] = VFX_FIRE,
        [MOVE_FROST_SHARD] = VFX_FROST,      [MOVE_EMBER_LASH] = VFX_FIRE,
        [MOVE_STATIC_SPARK] = VFX_SPARK,     [MOVE_LEECH_RAY] = VFX_VOID,
        [MOVE_FROST_LANCE] = VFX_FROST,      [MOVE_LIGHTNING_ARC] = VFX_SPARK,
        [MOVE_SOUL_DRAIN] = VFX_VOID,        [MOVE_METEOR] = VFX_FIRE,
        [MOVE_VOID_BOLT] = VFX_VOID,         [MOVE_TIME_STOP] = VFX_ARCANE,
        [MOVE_STARFALL] = VFX_SPARK,         [MOVE_OBLIVION] = VFX_VOID,
        [MOVE_PHOENIX_FLAME] = VFX_FIRE,     [MOVE_SWING] = VFX_SLASH,
        [MOVE_HEAVY_STRIKE] = VFX_SLASH,     [MOVE_JAB] = VFX_SLASH,
        [MOVE_RENDING_CUT] = VFX_FIRE,       [MOVE_CLEAVE] = VFX_SLASH,
        [MOVE_BLOODTHIRST] = VFX_BLOOD,      [MOVE_SHIELD_BASH] = VFX_EARTH,
        [MOVE_WHIRLWIND] = VFX_SLASH,        [MOVE_VAMPIRIC_STRIKE] = VFX_BLOOD,
        [MOVE_EARTHSHAKER] = VFX_EARTH,      [MOVE_EXECUTIONER] = VFX_SLASH,
        [MOVE_SEARING_BLADE] = VFX_FIRE,     [MOVE_TITAN_FALL] = VFX_EARTH,
        [MOVE_RAGNAROK] = VFX_FIRE,          [MOVE_GODSLAYER] = VFX_BLOOD};
    return move >= 0 && move < MOVE_COUNT ? (VfxStyle)styles[move] : VFX_ARCANE;
}

const uint8_t *fx_colors(VfxStyle style)
{
    static const uint8_t colors[VFX_STYLES][3] = {
        [VFX_ARCANE] = {ROYAL, SKY, ICE},      [VFX_FIRE] = {RED, ORANGE, BUTTER},
        [VFX_FROST] = {SKY, ICE, WHITE},       [VFX_SPARK] = {DARK_GOLD, GOLD, BUTTER},
        [VFX_VOID] = {PLUM, VIOLET, ORCHID},   [VFX_SLASH] = {STEEL, SILVER, WHITE},
        [VFX_EARTH] = {LEATHER, WOOD, PARCHMENT}, [VFX_BLOOD] = {BLOOD, CRIMSON, RED}};
    return colors[style < VFX_STYLES ? style : VFX_ARCANE];
}

int fx_count(int count) { return options.lite ? (count + 1) / 2 : count; }

// 16 directions around a circle, length 16 (1 px per tick at FX_ONE).
static const int8_t dir[16][2] = {{16, 0},  {15, 6},  {11, 11},  {6, 15},  {0, 16},  {-6, 15},
                                  {-11, 11}, {-15, 6}, {-16, 0}, {-15, -6}, {-11, -11}, {-6, -15},
                                  {0, -16}, {6, -15}, {11, -11}, {15, -6}};

int fx_emit(Particles *fx, Emitter kind, VfxStyle style, int x, int y, int count)
{
    const uint8_t *c = fx_colors(style);
    static const uint8_t impact[3] = {WHITE, BUTTER, GOLD}, crit[3] = {RED, GOLD, BUTTER},
                         puff[3] = {STEEL, SILVER, WHITE}, heal[3] = {LEAF, LIME, WHITE},
                         dust[3] = {LEATHER, WOOD, PARCHMENT}, nuke[3] = {RED, ORANGE, BUTTER},
                         mote[3] = {GREEN, LEAF, LIME};
    const uint8_t *colors = kind == EMIT_IMPACT ? impact
                            : kind == EMIT_CRIT ? crit
                            : kind == EMIT_PUFF ? puff
                            : kind == EMIT_HEAL ? heal
                            : kind == EMIT_DUST ? dust
                            : kind == EMIT_NUKE || kind == EMIT_FLAME ? nuke
                            : kind == EMIT_MOTE                       ? mote
                                                                      : c;
    int spawned = 0, slot = 0;
    for (int n = 0; n < count; n++)
    {
        while (slot < MAX_PARTICLES && fx->p[slot].life)
            slot++;
        if (slot == MAX_PARTICLES)
            break; // full: drop the rest
        Particle q = {.x = (int16_t)(x * FX_ONE), .y = (int16_t)(y * FX_ONE), .size = 1};
        int d = roll(fx, 0, 15), speed = 0, gravity = 0;
        q.color = colors[roll(fx, 0, 2)];
        switch (kind)
        {
        case EMIT_TRAIL:
            speed = roll(fx, 2, 6);
            q.life = (uint8_t)roll(fx, 8, 14);
            q.size = (uint8_t)roll(fx, 1, 2);
            break;
        case EMIT_IMPACT:
            speed = roll(fx, 16, 40);
            gravity = 1;
            q.life = (uint8_t)roll(fx, 10, 18);
            q.size = (uint8_t)roll(fx, 1, 2);
            break;
        case EMIT_CRIT:
            speed = roll(fx, 28, 64);
            gravity = 1;
            q.life = (uint8_t)roll(fx, 16, 26);
            q.size = 2;
            break;
        case EMIT_PUFF:
            speed = roll(fx, 6, 14);
            q.life = (uint8_t)roll(fx, 10, 16);
            q.size = 2;
            break;
        case EMIT_NUKE:
            speed = roll(fx, 16, 96);
            gravity = 1;
            q.life = (uint8_t)roll(fx, 24, 44);
            q.size = (uint8_t)roll(fx, 2, 3);
            break;
        case EMIT_DUST:
            q.x += (int16_t)(roll(fx, -24, 24) * FX_ONE);
            q.vx = (int16_t)roll(fx, -20, 20);
            q.vy = (int16_t)roll(fx, -32, -12);
            gravity = 2;
            q.life = (uint8_t)roll(fx, 14, 22);
            q.size = 2;
            break;
        default: // heal sparkle, flames and motes rise
            q.x += (int16_t)(roll(fx, -12, 12) * FX_ONE);
            q.vx = (int16_t)roll(fx, -3, 3);
            q.vy = (int16_t)roll(fx, -24, -10);
            q.life = (uint8_t)roll(fx, 14, kind == EMIT_FLAME ? 22 : 30);
            q.size = kind == EMIT_FLAME ? 2 : 1;
            break;
        }
        if (speed)
        {
            q.vx = (int16_t)(dir[d][0] * speed / 16);
            q.vy = (int16_t)(dir[d][1] * speed / 16 - (gravity ? 12 : 0));
        }
        q.gravity = (int8_t)gravity;
        fx->p[slot] = q;
        fx->live++;
        spawned++;
    }
    return spawned;
}

void fx_step(Particles *fx)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        Particle *q = &fx->p[i];
        if (!q->life)
            continue;
        q->x += q->vx;
        q->y += q->vy;
        q->vy += q->gravity;
        if (++q->age >= q->life)
        {
            q->life = 0;
            fx->live--;
        }
    }
}

void fx_draw(Framebuffer *fb, const Particles *fx)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        const Particle *q = &fx->p[i];
        if (!q->life)
            continue;
        int size = q->size;
        if (q->age * 4 > q->life * 3)
            size = 1; // shrink before vanishing
        int x = q->x / FX_ONE, y = q->y / FX_ONE;
        gfx_fill_rect(fb, x - size / 2, y - size / 2, size, size, palette[q->color]);
    }
}

void fx_path(int x0, int y0, int x1, int y1, int elapsed, int length, int *x, int *y)
{
    if (length < 1)
        length = 1;
    if (elapsed < 0)
        elapsed = 0;
    if (elapsed > length)
        elapsed = length;
    *x = x0 + (x1 - x0) * elapsed / length;
    *y = y0 + (y1 - y0) * elapsed / length - 4 * 24 * elapsed * (length - elapsed) / (length * length);
}

void fx_projectile(Framebuffer *fb, VfxStyle style, int x, int y, int tick)
{
    static const char *const names[VFX_STYLES] = {"arcane_orb", "fire_bolt", "frost_shard",
                                                  "spark",      "void_orb",  "slash_arc",
                                                  "impact_star", "drain_motes"};
    char path[96];
    snprintf(path, sizeof path, "sprites/vfx/%s_%d.txt", names[style], tick / 4 % 4);
    Sprite4 *s = art(path);
    if (!s)
    {
        snprintf(path, sizeof path, "sprites/vfx/%s_0.txt", names[style]);
        s = art(path);
    }
    if (s)
    {
        sprite4_draw(fb, s, x, y, 0, -1, NULL);
        return;
    }
    const uint8_t *c = fx_colors(style);
    int pulse = tick / 3 % 2;
    gfx_fill_ellipse(fb, x, y, 6 + pulse, 6 + pulse, palette[INK]);
    gfx_fill_ellipse(fb, x, y, 5 + pulse, 5 + pulse, palette[c[0]]);
    gfx_fill_ellipse(fb, x, y, 3 + pulse, 3 + pulse, palette[c[1]]);
    gfx_fill_rect(fb, x - 1, y - 2, 2, 2, palette[c[2]]);
}

// The overlay's VFX sprite frame if the art exists, else NULL.
static Sprite4 *overlay_art(const char *name, int frame)
{
    char path[96];
    snprintf(path, sizeof path, "sprites/vfx/%s_%d.txt", name, frame);
    return art(path);
}

void fx_burning(Framebuffer *fb, int x, int feet, int size, int tick)
{
    Sprite4 *s = overlay_art("burn_flames", tick / 6 % 4);
    if (s)
    {
        sprite4_draw(fb, s, x, feet, 0, -1, NULL);
        return;
    }
    // Five tongues across the body, each flickering on its own beat.
    static const uint8_t ramp[3] = {RED, ORANGE, BUTTER};
    for (int k = 0; k < 5; k++)
    {
        int cx = x + (k - 2) * size / 7, base = feet - size / 6 - (k % 2) * size / 8;
        int h = size / 6 + (tick / 4 + k * 2) % 3 * size / 24;
        for (int layer = 0; layer < 3; layer++)
        {
            int w = 6 - layer * 2, top = base - h + layer * h / 3;
            gfx_fill_triangle(fb, cx - w, base, cx + w, base, cx + (tick / 5 + k) % 3 - 1, top,
                              palette[ramp[layer]]);
        }
    }
}

void fx_stunned(Framebuffer *fb, int x, int feet, int size, int tick)
{
    int cy = feet - size - 6;
    Sprite4 *s = overlay_art("stun_stars", tick / 6 % 4);
    if (s)
    {
        sprite4_draw(fb, s, x, cy, 0, -1, NULL);
        return;
    }
    for (int k = 0; k < 3; k++)
    {
        int d = (tick / 3 + k * 16 / 3) % 16; // a third of a turn apart
        int sx = x + dir[d][0] * size / 64, sy = cy + dir[d][1] * 6 / 16;
        int color = d < 8 ? BUTTER : GOLD; // dimmer behind the head
        gfx_fill_rect(fb, sx - 4, sy - 1, 9, 3, palette[INK]);
        gfx_fill_rect(fb, sx - 1, sy - 4, 3, 9, palette[INK]);
        gfx_fill_rect(fb, sx - 3, sy, 7, 1, palette[color]);
        gfx_fill_rect(fb, sx, sy - 3, 1, 7, palette[color]);
        gfx_put_pixel(fb, sx, sy, palette[WHITE]);
    }
}

void fx_motes(Framebuffer *fb, int x0, int y0, int x1, int y1, int elapsed)
{
    enum
    {
        TRIP = 24,
        MOTES = 6
    };
    for (int k = 0; k < MOTES; k++)
    {
        int e = elapsed - k * TRIP / MOTES;
        if (e < 0)
            continue; // not set off yet
        int x, y;
        fx_path(x0, y0, x1, y1, e % TRIP, TRIP, &x, &y);
        Sprite4 *s = overlay_art("drain_motes", k % 4);
        if (s)
            sprite4_draw(fb, s, x, y, 0, -1, NULL);
        else
        {
            gfx_fill_rect(fb, x - 3, y - 3, 6, 6, palette[GREEN]);
            gfx_fill_rect(fb, x - 2, y - 2, 4, 4, palette[k % 2 ? LIME : LEAF]);
        }
    }
}
