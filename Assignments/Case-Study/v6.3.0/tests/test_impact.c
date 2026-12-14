#include "screen_battle.h"
#include "present_sdl.h"
#include "turn.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static Mage m;
static Warrior w;
static int count, cap = 4;
static BattleRound *logs;

// Plays a hand-made round: warrior uses move on the mage and lands type.
// Returns the most the arena moved, and the ticks the mage was flashing.
static int play(Game *g, EventType type, int move, int *flashed)
{
    m = (Mage){.mName = "Merlin", .mHealth = 100, .maxHealth = 100, .mMana = 60, .maxMana = 60};
    w = (Warrior){.wName = "Conan", .wHealth = 100, .maxHealth = 100, .stamina = 50,
                  .maxStamina = 50};
    game_init(g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    BattleEvent ev[] = {{EV_MOVE_USED, 'W', 'M', 10, move}, {type, 'W', 'M', 30, move}};
    Meters from[2] = {meters('M', &m, &w), meters('W', &m, &w)};
    timeline_build(&g->seq, ev, 2, from);
    int most = 0;
    *flashed = 0;
    while (game_busy(g))
    {
        game_tick(g);
        int dx, dy;
        game_shake(g, &dx, &dy);
        most = abs(dx) > most ? abs(dx) : most;
        most = abs(dy) > most ? abs(dy) : most;
        *flashed += g->tick < g->stage.flash[0];
    }
    game_close(g);
    return most;
}
int main(void)
{
    logs = calloc(cap, sizeof *logs);
    Game g;
    int flashed;
    // Two presented frames of white: 4 ticks at the default 30 fps.
    assert(flash_ticks() == 2 * LOGIC_HZ / app_fps());
    assert(play(&g, EV_HIT, MOVE_SWING, &flashed) == 0 && flashed == flash_ticks());
    int crit = play(&g, EV_CRIT, MOVE_SWING, &flashed);
    int quake = play(&g, EV_HIT, MOVE_EARTHSHAKER, &flashed);
    int titan = play(&g, EV_HIT, MOVE_TITAN_FALL, &flashed);
    assert(crit > 0 && quake > crit && titan > quake);
    assert(play(&g, EV_MISS, MOVE_TITAN_FALL, &flashed) == 0 && flashed == 0);

    // --reduce-motion: still flashes, never shakes.
    options.reduce_motion = 1;
    assert(play(&g, EV_CRIT, MOVE_TITAN_FALL, &flashed) == 0 && flashed == flash_ticks());
    options.reduce_motion = 0;

    // The shake moves the arena and fills the uncovered edge with ink,
    // but leaves the message panel alone.
    Framebuffer *fb = fb_create(CANVAS_W, CANVAS_H);
    for (int y = 0; y < CANVAS_H; y++)
        for (int x = 0; x < CANVAS_W; x++)
            fb->pixels[y * CANVAS_W + x] = (uint32_t)(y * 1000 + x);
    stage_shake(fb, 3, -2);
    assert(gfx_get_pixel(fb, 10, 10) == 12 * 1000 + 7);
    assert(gfx_get_pixel(fb, 1, 10) == palette[INK]);
    assert(gfx_get_pixel(fb, 10, MESSAGE_Y - 1) == palette[INK]);
    assert(gfx_get_pixel(fb, 10, MESSAGE_Y) == (uint32_t)(MESSAGE_Y * 1000 + 10));
    stage_shake(fb, -4, 5);
    assert(gfx_get_pixel(fb, 10, 10) == 7 * 1000 + 11); // both shifts added up
    assert(gfx_get_pixel(fb, CANVAS_W - 1, 10) == palette[INK] && gfx_get_pixel(fb, 10, 2) == palette[INK]);
    fb_destroy(fb);
    free(logs);
    puts("test_impact: all passed");
    return 0;
}
