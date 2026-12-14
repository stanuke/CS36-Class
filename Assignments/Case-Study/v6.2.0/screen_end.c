// Arena Battle: the end screen (plan 4.1, 4.5)
//
// After the banner and the battle log: who won, then ENTER closes the window
// (the terminal report and saving follow, as before).

#include <stdio.h>

#include "gfx.h"
#include "layout.h"
#include "screen_battle.h"

void end_key(Game *g, int key)
{
    if (key == KEY_ENTER || key == KEY_ESC || key == ' ')
        g->done = 1;
}
void end_tick(Game *g) { g->tick++; }
void end_draw(Game *g, Framebuffer *fb)
{
    char text[64];
    int color;
    game_outcome(g, text, sizeof text, &color);
    fb_clear(fb, palette[NAVY]);
    ui_banner(fb, BANNER_Y, BANNER_H, color, text, 8);
    ui_text(fb, SMALL, CANVAS_W / 2, 330, "ENTER close", SILVER, CENTER);
}
