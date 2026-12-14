#include "popups.h"
#include "palette.h"
#include "ui.h"
#include "layout.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void text_for(BattleEvent e, const char *want, int color, const char *label, int fighter)
{
    char text[16];
    const char *l;
    int c, f;
    assert(popup_text(&e, text, sizeof text, &c, &l, &f));
    assert(!strcmp(text, want) && c == color && !strcmp(l, label) && f == fighter);
}
int main(void)
{
    text_for((BattleEvent){EV_HIT, 'M', 'W', 24, 0}, "-24", WHITE, "", 1);
    text_for((BattleEvent){EV_CRIT, 'W', 'M', 48, 0}, "-48", RED, "CRIT!", 0);
    text_for((BattleEvent){EV_MISS, 'M', 'W', 0, 0}, "MISS", SILVER, "", 1);
    text_for((BattleEvent){EV_DODGE, 'W', 'M', 0, 0}, "DODGE", SILVER, "", 0);
    text_for((BattleEvent){EV_LIFESTEAL, 'M', 'M', 12, 0}, "+12", LEAF, "", 0);
    text_for((BattleEvent){EV_BURN_TICK, 'M', 'W', 6, 0}, "-6", ORANGE, "", 1);
    char text[16];
    const char *l;
    int c, f;
    assert(!popup_text(&(BattleEvent){EV_ROUND, 0, 0, 1, 0}, text, sizeof text, &c, &l, &f));

    // Rises the whole time, solid for two thirds, then dithers out.
    int rise, level, last = -1;
    for (int t = 0; t < 48; t++)
    {
        popup_motion(t, 48, &rise, &level);
        assert(rise >= last && level >= 1 && level <= 8 && (t >= 32 || level == 8));
        last = rise;
    }
    assert(last > 16);
    popup_motion(40, 48, &rise, &level);
    assert(level == 4);
    popup_motion(48, 48, &rise, &level);
    assert(level == 0);

    // Faded text keeps fewer pixels than solid text, and level 0 none.
    ui_init();
    Framebuffer *fb = fb_create(CANVAS_W, CANVAS_H);
    int lit[3];
    for (int i = 0; i < 3; i++)
    {
        fb_clear(fb, 0);
        ui_text_fade(fb, TITLE, 100, 100, "-24", WHITE, OUTLINE, (int[]){8, 4, 0}[i]);
        lit[i] = 0;
        for (int p = 0; p < CANVAS_W * CANVAS_H; p++)
            lit[i] += fb->pixels[p] != 0;
    }
    assert(lit[0] > lit[1] && lit[1] > 0 && lit[2] == 0);
    fb_destroy(fb);
    ui_close();
    puts("test_popups: all passed");
    return 0;
}
