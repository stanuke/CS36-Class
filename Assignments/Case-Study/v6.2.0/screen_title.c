// Arena Battle: title and setup screens (plan 4.1, 4.2)

#include <stdio.h>

#include "gfx.h"
#include "layout.h"
#include "screen_battle.h"

// Night-sky backdrop shared by the title and setup screens.
static void backdrop(Framebuffer *fb)
{
    gfx_fill_gradient_v(fb, 0, 0, CANVAS_W, CANVAS_H, palette[NAVY], palette[PLUM]);
    gfx_fill_rect(fb, 0, 300, CANVAS_W, 60, palette[CHARCOAL]);
    gfx_fill_rect(fb, 0, 300, CANVAS_W, 2, palette[SLATE]);
}
void title_key(Game *g, int key)
{
    if (key == KEY_ENTER || key == ' ')
        game_goto(g, SCREEN_SETUP);
    else if (key == KEY_ESC)
    {
        g->aborted = 1; // nothing was played: nothing to save
        g->done = 1;
    }
}
void title_draw(Game *g, Framebuffer *fb)
{
    backdrop(fb);
    ui_text(fb, TITLE, CANVAS_W / 2, 90, "ARENA BATTLE", GOLD, CENTER | OUTLINE | TRIPLE);
    ui_text(fb, BODY, CANVAS_W / 2, 150, "Mage vs Warrior", CREAM, CENTER | SHADOW);
    ui_icon(fb, ICON_MAGE, CANVAS_W / 2 - 60, 180);
    ui_icon(fb, ICON_WARRIOR, CANVAS_W / 2 + 44, 180);
    if (g->tick / 30 % 2 == 0)
        ui_text(fb, BODY, CANVAS_W / 2, 250, "Press ENTER", BUTTER, CENTER | SHADOW);
    ui_text(fb, SMALL, CANVAS_W / 2, 330, "ENTER start   ESC quit", SILVER, CENTER);
}

// ---------- Setup (the fighters come from the terminal until plan 4.2) ----------
void setup_key(Game *g, int key)
{
    if (key == KEY_ENTER || key == ' ')
        game_goto(g, SCREEN_BATTLE);
    else if (key == KEY_ESC)
        game_goto(g, SCREEN_TITLE);
}
void setup_text(Game *g, const char *text)
{
    (void)g;
    (void)text;
}
void setup_tick(Game *g) { g->tick++; }
void setup_draw(Game *g, Framebuffer *fb)
{
    char buf[96];
    backdrop(fb);
    ui_window(fb, 120, 60, 400, 200, NORMAL);
    ui_text(fb, TITLE, CANVAS_W / 2, 72, "FIGHTERS READY", NAVY, CENTER);
    snprintf(buf, sizeof buf, "%s (Mage)  vs  %s (Warrior)", g->m->mName, g->w->wName);
    ui_text(fb, BODY, CANVAS_W / 2, 120, buf, INK, CENTER);
    snprintf(buf, sizeof buf, "You play: %s",
             g->side == 'M' ? "the mage" : g->side == 'W' ? "the warrior" : "nobody (auto-battle)");
    ui_text(fb, BODY, CANVAS_W / 2, 150, buf, SLATE, CENTER);
    ui_text(fb, SMALL, CANVAS_W / 2, 230, "ENTER fight   ESC back", SLATE, CENTER);
}
