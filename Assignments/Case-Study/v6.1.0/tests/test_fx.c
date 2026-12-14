#include "fx.h"
#include "moves.h"
#include "palette.h"
#include "present_sdl.h"
#include "ui.h"
#include "layout.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#if defined(__GLIBC__)
#include <malloc.h>
#endif

static int same(const Particles *a, const Particles *b)
{
    if (a->seed != b->seed || a->live != b->live)
        return 0;
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        const Particle *p = &a->p[i], *q = &b->p[i];
        if (p->x != q->x || p->y != q->y || p->vx != q->vx || p->vy != q->vy ||
            p->color != q->color || p->life != q->life || p->age != q->age ||
            p->size != q->size || p->gravity != q->gravity)
            return 0;
    }
    return 1;
}
static void burst(Particles *fx)
{
    fx_emit(fx, EMIT_IMPACT, VFX_FIRE, 300, 150, 14);
    fx_emit(fx, EMIT_CRIT, VFX_SPARK, 300, 150, 28);
    fx_emit(fx, EMIT_DUST, VFX_EARTH, 136, 267, 20);
    for (int t = 0; t < 10; t++)
        fx_step(fx);
}
int main(void)
{
    static Particles a, b;
    // Same seed, same particles; and the game's rand() sequence is untouched.
    srand(9);
    int next = rand();
    srand(9);
    fx_seed(&a, 77);
    fx_seed(&b, 77);
    burst(&a);
    burst(&b);
    assert(same(&a, &b) && a.live > 0 && rand() == next);
    fx_seed(&b, 78);
    burst(&b);
    assert(!same(&a, &b));
    fx_seed(&b, 0); // a zero seed still makes particles move randomly
    assert(fx_rand(&b) != 0);

    // A fixed pool: the overflow is dropped, and everything dies out.
    fx_seed(&a, 1);
    assert(fx_emit(&a, EMIT_NUKE, VFX_FIRE, 320, 180, 1000) == MAX_PARTICLES);
    assert(a.live == MAX_PARTICLES && fx_emit(&a, EMIT_PUFF, VFX_ARCANE, 0, 0, 5) == 0);
    for (int t = 0; t < 256; t++)
        fx_step(&a);
    assert(a.live == 0);

    // --lite halves every burst.
    assert(fx_count(10) == 10 && fx_count(1) == 1);
    options.lite = 1;
    assert(fx_count(10) == 5 && fx_count(7) == 4);
    options.lite = 0;

    // Every move has a look; spells and blades differ.
    for (int m = 0; m < MOVE_COUNT; m++)
        assert(fx_style(m) < VFX_STYLES && fx_colors(fx_style(m))[0] < COLOR_COUNT);
    assert(fx_style(MOVE_FIREBALL) == VFX_FIRE && fx_style(MOVE_FROST_SHARD) == VFX_FROST);
    assert(fx_style(MOVE_SWING) == VFX_SLASH && fx_style(MOVE_TITAN_FALL) == VFX_EARTH);
    assert(fx_style(NO_MOVE) == VFX_ARCANE && fx_style(MOVE_COUNT) == VFX_ARCANE);

    // Projectiles start and end on the anchors and arc above the straight line.
    int x, y;
    fx_path(100, 200, 400, 100, 0, 20, &x, &y);
    assert(x == 100 && y == 200);
    fx_path(100, 200, 400, 100, 20, 20, &x, &y);
    assert(x == 400 && y == 100);
    fx_path(100, 200, 400, 100, 10, 20, &x, &y);
    assert(x == 250 && y < 150);

    // Drawing and stepping a busy frame allocates nothing.
    ui_init();
    Framebuffer *fb = fb_create(CANVAS_W, CANVAS_H);
    for (int t = 0; t < 16; t++) // loads (or misses) its sprites once
        fx_projectile(fb, VFX_VOID, 320, 100, t);
    fx_seed(&a, 5);
#if defined(__GLIBC__)
    size_t before = mallinfo2().uordblks;
#endif
    for (int t = 0; t < 60; t++)
    {
        fx_emit(&a, EMIT_TRAIL, VFX_VOID, 200 + t, 120, fx_count(2));
        fx_step(&a);
        fx_draw(fb, &a);
        fx_projectile(fb, VFX_VOID, 200 + t, 120, t);
    }
#if defined(__GLIBC__)
    assert(mallinfo2().uordblks == before);
#endif
    assert(a.live > 0);
    fb_destroy(fb);
    ui_close();
    puts("test_fx: all passed");
    return 0;
}
