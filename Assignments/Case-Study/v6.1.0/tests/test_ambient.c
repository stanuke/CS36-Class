// Ambient arena animation (plan 3.2): tick-based state, --lite, frame budget.
#include "arena.h"
#include "layout.h"
#include "present_sdl.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static void test_cycles(void)
{
    Arena a = {.cycle_count = 1, .cycles = {{.count = 3, .speed = 8, .index = {RED, ORANGE, BUTTER}}}};
    uint32_t c[COLOR_COUNT];
    arena_colors(&a, 0, c);
    assert(!memcmp(c, palette, sizeof c)); // tick 0: the palette as it is
    arena_colors(&a, 7, c);
    assert(c[RED] == palette[RED]);
    arena_colors(&a, 8, c); // one step on: each entry shows the next colour
    assert(c[RED] == palette[ORANGE] && c[ORANGE] == palette[BUTTER] && c[BUTTER] == palette[RED]);
    assert(c[SKY] == palette[SKY]); // others untouched
    arena_colors(&a, 24, c);        // round again after count * speed ticks
    assert(c[RED] == palette[RED] && c[BUTTER] == palette[BUTTER]);
}

static void test_props(void)
{
    int dx, dy;
    Prop cloud = {"cloud", 100, 20, 0, PROP_DRIFT, NULL};
    assert(prop_motion(&cloud, 0, &dx, &dy) && dx == 0 && dy == 0);
    assert(prop_motion(&cloud, 7, &dx, &dy) && dx == 0);
    assert(prop_motion(&cloud, 80, &dx, &dy) && dx == 10 && dy == 0); // 1 px per 8 ticks
    // It leaves on the right and comes back in from the left, never far off screen.
    int wrapped = 0;
    for (int t = 0; t < 8 * (CANVAS_W + 2 * DRIFT_MARGIN); t += 8)
    {
        prop_motion(&cloud, t, &dx, &dy);
        assert(cloud.x + dx >= -DRIFT_MARGIN && cloud.x + dx < CANVAS_W + DRIFT_MARGIN);
        wrapped |= cloud.x + dx < cloud.x;
    }
    assert(wrapped);
    // Same tick, same answer: the state lives in the tick alone.
    int dx2, dy2;
    prop_motion(&cloud, 4321, &dx, &dy);
    prop_motion(&cloud, 4321, &dx2, &dy2);
    assert(dx == dx2 && dy == dy2);

    Prop bob = {"lantern", 40, 50, 0, PROP_BOB, NULL}, sway = {"banner", 48, 98, 0, PROP_SWAY, NULL};
    int bobbed = 0, swayed = 0;
    for (int t = 0; t < 240; t++)
    {
        prop_motion(&bob, t, &dx, &dy);
        assert(dx == 0 && (dy == 0 || dy == -1));
        bobbed |= dy;
        prop_motion(&sway, t, &dx, &dy);
        assert(dy == 0 && dx >= -1 && dx <= 1);
        swayed |= dx;
    }
    assert(bobbed && swayed);

    Prop star = {"star", 300, 10, 0, PROP_TWINKLE, NULL};
    int on = 0;
    for (int t = 0; t < 20 * 100; t += 20)
        on += prop_motion(&star, t, &dx, &dy);
    assert(on > 50 && on < 100); // mostly lit, sometimes off

    Prop still = {"torch", 10, 10, 0, PROP_STILL, NULL};
    for (int t = 0; t < 600; t += 13)
        assert(prop_motion(&still, t, &dx, &dy) && !dx && !dy);

    int heights[3] = {0};
    for (int t = 0; t < 600; t++)
    {
        int h = flame_height(176, t);
        assert(h >= 0 && h <= 2);
        heights[h]++;
        if (t % 6)
            assert(h == flame_height(176, t - 1)); // holds for 6 ticks
    }
    assert(heights[0] && heights[1] && heights[2]);

    // The crowd wave: at most three groups up at once, every group gets a turn.
    int turns[CROWD_GROUPS] = {0};
    for (int t = 0; t < 8 * CROWD_GROUPS * 3; t++)
    {
        int up = 0;
        for (int g = 0; g < CROWD_GROUPS; g++)
        {
            up += crowd_lift(g, t);
            turns[g] += crowd_lift(g, t);
        }
        assert(up <= 3);
    }
    for (int g = 0; g < CROWD_GROUPS; g++)
        assert(turns[g]);
}

static void test_lite(void)
{
    int dx, dy, moved = 0;
    Prop sway = {"banner", 48, 98, 0, PROP_SWAY, NULL};
    Prop cloud = {"cloud", 100, 20, 0, PROP_DRIFT, NULL};
    options.lite = 1;
    for (int t = 0; t < 12 * LOGIC_HZ; t++)
    {
        assert(arena_sway(t) == 0);
        for (int g = 0; g < CROWD_GROUPS; g++)
            assert(!crowd_lift(g, t));
        prop_motion(&sway, t, &dx, &dy);
        assert(!dx && !dy);
        prop_motion(&cloud, t, &dx, &dy);
        moved |= dx; // clouds still drift: a small patch, cheap to stream
    }
    assert(moved);
    options.lite = 0;
}

// Pixels that differ between two frames.
static int changed(const Framebuffer *a, const Framebuffer *b)
{
    int n = 0;
    for (int i = 0; i < CANVAS_W * MESSAGE_Y; i++)
        n += a->pixels[i] != b->pixels[i];
    return n;
}

static void test_streaming(void)
{
    // VNC resends only changed regions: over 12 s at 30 fps the built-in
    // arena mostly changes a few small patches. Only the camera sway's
    // 1 px steps move a whole layer, about once a second; --lite has none.
    Arena a;
    arena_fallback(&a);
    Framebuffer *f[2] = {fb_create(CANVAS_W, CANVAS_H), fb_create(CANVAS_W, CANVAS_H)};
    for (int lite = 0; lite < 2; lite++)
    {
        options.lite = lite;
        int big = 0;
        long total = 0;
        arena_draw(f[0], &a, 0, arena_sway(0), 0, 0);
        for (int t = 2, k = 1; t <= 12 * LOGIC_HZ; t += 2, k ^= 1)
        {
            arena_draw(f[k], &a, t, arena_sway(t), 0, 0);
            int n = changed(f[0], f[1]);
            total += n;
            big += n > CANVAS_W * MESSAGE_Y / 10;
        }
        assert(big <= (lite ? 0 : 20));
        assert(total / (6 * LOGIC_HZ) < CANVAS_W * MESSAGE_Y / (lite ? 100 : 25)); // average frame
    }
    options.lite = 0;

    // Frame budget: 60 arena frames take well under a second of CPU.
    clock_t start = clock();
    for (int t = 0; t < 60; t++)
        arena_draw(f[0], &a, t, arena_sway(t), 0, 0);
    double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    printf("test_ambient: 60 arena frames in %.3f s of CPU\n", seconds);
    assert(seconds < 1.0);
    fb_destroy(f[0]);
    fb_destroy(f[1]);
    arena_free(&a);
}

int main(void)
{
    test_cycles();
    test_props();
    test_lite();
    test_streaming();
    puts("test_ambient: all passed");
}
