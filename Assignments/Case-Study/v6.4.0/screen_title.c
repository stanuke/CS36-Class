// Arena Battle: title and setup screens (plan 4.1, 4.2)
//
// The setup screen asks what main() asks in the terminal, in the same order:
// the mage's name and stats, the warrior's, then which side to play. Stats
// step with the arrows (or are typed) and never go below battle.c's STAT_MIN.

#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "layout.h"
#include "profile.h"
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

// ---------- Setup (plan 4.2): names, stat steppers, side picker ----------
enum
{
    KEY_BACKSPACE = 8 // SDLK_BACKSPACE
};
static const char *const class_names[2] = {"Mage", "Warrior"};

// The class sprite, scale x its 16 px, feet-centred at (x, y); an icon if it is missing.
static void portrait(Game *g, Framebuffer *fb, int fighter, int x, int y, int scale)
{
    const Sprite2B *s = g->portrait[fighter];
    if (!s)
    {
        ui_icon(fb, fighter ? ICON_WARRIOR : ICON_MAGE, x - 8, y - 16);
        return;
    }
    uint32_t colors[] = {0, palette[INK], palette[fighter ? CRIMSON : ROYAL],
                         palette[fighter ? BUTTER : ICE]};
    gfx_blit_sprite2b(fb, s, colors, x - s->width * scale / 2, y - s->height * scale, scale,
                      fighter);
}
static void next_step(Game *g)
{
    Setup *s = &g->setup;
    s->step++;
    s->row = s->typed = 0;
    if (s->step != SETUP_SIDE)
        return;
    // Show who is coming back from profiles.csv (read only; it is applied on ENTER).
    for (int i = 0; i < 2; i++)
    {
        Profile p;
        s->saved_level[i] = loadProfile(g->profiles, s->name[i], i ? 'W' : 'M', &p) ? p.level : 0;
    }
}
// The fighters are made exactly as the terminal makes them, then the fight starts.
static void start_fight(Game *g)
{
    setup_apply(&g->setup, g->m, g->w, g->profiles);
    game_set_side(g, setup_side(&g->setup));
    game_goto(g, SCREEN_BATTLE);
}
static void stat_key(Setup *s, int key)
{
    int fighter = s->step == SETUP_WARRIOR_STATS, rows = setup_stat_count(fighter);
    int *value = &s->stats[fighter][s->row];
    if (key == KEY_UP || key == 'w' || key == KEY_DOWN || key == 's')
    {
        int down = key == KEY_DOWN || key == 's';
        s->row = (s->row + (down ? 1 : rows - 1)) % rows;
        s->typed = 0;
        return;
    }
    int step = key == KEY_LEFT || key == 'a'    ? -1
               : key == KEY_RIGHT || key == 'd' ? 1
               : key == KEY_PGDN                ? -10
               : key == KEY_PGUP                ? 10
                                                : 0;
    if (step)
    {
        *value = setup_clamp(*value + step);
        s->typed = 0;
    }
    else if (key >= '0' && key <= '9')
    {
        // The first digit replaces the value, the next ones append, like typing it in.
        *value = setup_clamp((s->typed++ ? *value * 10 : 0) + key - '0');
    }
    else if (key == KEY_BACKSPACE)
    {
        *value /= 10;
        s->typed = 1;
    }
}
void setup_key(Game *g, int key)
{
    Setup *s = &g->setup;
    if (key == KEY_ESC)
    {
        if (s->step == SETUP_MAGE_NAME)
            game_goto(g, SCREEN_TITLE);
        else
        {
            s->step--;
            s->row = s->typed = 0;
        }
        return;
    }
    switch (s->step)
    {
    case SETUP_MAGE_NAME:
    case SETUP_WARRIOR_NAME:
    {
        char *name = s->name[s->step == SETUP_WARRIOR_NAME];
        size_t len = strlen(name);
        if (key == KEY_BACKSPACE && len)
            name[len - 1] = '\0';
        else if (key == KEY_ENTER && len) // setName() asks again for an empty name
            next_step(g);
        break; // letters arrive as text (setup_text)
    }
    case SETUP_MAGE_STATS:
    case SETUP_WARRIOR_STATS:
        if (key == KEY_ENTER)
            next_step(g);
        else
            stat_key(s, key);
        break;
    default:
    {
        // m / w / a / t answer like askPlayerSide(); 1-4 pick the card; arrows move.
        const char *keys = "mwat1234";
        const char *hit = key > 0 && key < 128 ? strchr(keys, key) : NULL;
        if (key == KEY_LEFT || key == KEY_RIGHT)
            s->pick = (s->pick + (key == KEY_RIGHT ? 1 : SIDE_PICKS - 1)) % SIDE_PICKS;
        if (hit && *hit)
            s->pick = (int)(hit - keys) % SIDE_PICKS;
        if ((hit && *hit) || key == KEY_ENTER)
            start_fight(g);
        break;
    }
    }
}
void setup_text(Game *g, const char *text)
{
    Setup *s = &g->setup;
    if (s->step == SETUP_MAGE_NAME || s->step == SETUP_WARRIOR_NAME)
        setup_type(s->name[s->step == SETUP_WARRIOR_NAME], text);
}
void setup_tick(Game *g) { g->tick++; }

// "1 Mage  2 Warrior  3 Side" across the top, the current step in gold.
static void step_bar(Framebuffer *fb, SetupStep step)
{
    static const char *const labels[3] = {"1  Mage", "2  Warrior", "3  Side"};
    int current = step <= SETUP_MAGE_STATS ? 0 : step <= SETUP_WARRIOR_STATS ? 1 : 2;
    for (int i = 0; i < 3; i++)
        ui_text(fb, BODY, 160 + i * 160, 16, labels[i], i == current ? GOLD : STEEL,
                CENTER | SHADOW);
}
static void name_page(Game *g, Framebuffer *fb, int fighter)
{
    char title[48], shown[MAX_LENGTH + 2];
    snprintf(title, sizeof title, "NAME YOUR %s", fighter ? "WARRIOR" : "MAGE");
    ui_window(fb, 200, 60, 400, 200, NORMAL);
    portrait(g, fb, fighter, 120, 230, 5);
    ui_text(fb, TITLE, 400, 74, title, NAVY, CENTER);
    ui_window(fb, 240, 120, 320, 36, HIGHLIGHT);
    snprintf(shown, sizeof shown, "%s%s", g->setup.name[fighter], g->tick / 20 % 2 ? "_" : "");
    ui_text(fb, BODY, 256, 133, shown, INK, 0);
    ui_text(fb, SMALL, 400, 176, "One word: no spaces or commas.", SLATE, CENTER);
    ui_text(fb, SMALL, 400, 190, "A saved name loads its level and skills.", SLATE, CENTER);
    ui_text(fb, SMALL, 400, 236, "Type a name   BACKSPACE delete   ENTER next   ESC back", SLATE,
            CENTER);
}
static void stats_page(Game *g, Framebuffer *fb, int fighter)
{
    const Setup *s = &g->setup;
    char title[48], buf[32];
    snprintf(title, sizeof title, "%s  THE %s", s->name[fighter], fighter ? "WARRIOR" : "MAGE");
    ui_window(fb, 200, 44, 400, 240, NORMAL);
    portrait(g, fb, fighter, 120, 230, 5);
    ui_text(fb, TITLE, 400, 58, title, NAVY, CENTER);
    for (int i = 0; i < setup_stat_count(fighter); i++)
    {
        int y = 92 + i * 36, on = i == s->row;
        ui_window(fb, 224, y, 352, 30, on ? HIGHLIGHT : NORMAL);
        if (on)
            ui_cursor(fb, 236, y + 15, g->tick);
        ui_text(fb, BODY, 248, y + 10, setup_stat_name(fighter, i), INK, 0);
        ui_icon(fb, LEFT, 448, y + 7);
        snprintf(buf, sizeof buf, "%d", s->stats[fighter][i]);
        ui_text(fb, BODY, 500, y + 10, buf, on ? NAVY : INK, CENTER);
        ui_icon(fb, RIGHT, 536, y + 7);
    }
    ui_text(fb, SMALL, 400, 244, "Up/Down stat   Left/Right -1 +1   PgDn/PgUp -10 +10", SLATE,
            CENTER);
    ui_text(fb, SMALL, 400, 258, "Type digits   ENTER next   ESC back", SLATE, CENTER);
}
static void side_page(Game *g, Framebuffer *fb)
{
    const Setup *s = &g->setup;
    char buf[48];
    ui_text(fb, TITLE, CANVAS_W / 2, 44, "WHO DO YOU PLAY?", CREAM, CENTER | OUTLINE);
    // Four cards: mage, warrior, auto-battle, two players (hotseat)
    for (int i = 0; i < SIDE_PICKS; i++)
    {
        int x = 20 + i * 152, y = 76, on = i == s->pick, mid = x + 70;
        ui_window(fb, x, y, 140, 200, on ? HIGHLIGHT : NORMAL);
        if (on)
            ui_cursor(fb, x + 10, y + 16, g->tick);
        if (i < 2)
        {
            portrait(g, fb, i, mid, y + 140, 5);
            ui_text(fb, TITLE, mid, y + 10, class_names[i], NAVY, CENTER);
            ui_text(fb, BODY, mid, y + 150, s->name[i], INK, CENTER);
            if (s->saved_level[i])
                snprintf(buf, sizeof buf, "Back at level %d", s->saved_level[i]);
            else
                snprintf(buf, sizeof buf, "New fighter");
            ui_text(fb, SMALL, mid, y + 170, buf, SLATE, CENTER);
        }
        else
        {
            int two = i == 3;
            portrait(g, fb, 0, mid - 26, y + 130, 3);
            portrait(g, fb, 1, mid + 26, y + 130, 3);
            ui_text(fb, TITLE, mid, y + 10, two ? "Versus" : "Auto", NAVY, CENTER);
            ui_text(fb, BODY, mid, y + 150, two ? "Two players" : "Watch the AI", INK, CENTER);
            ui_text(fb, SMALL, mid, y + 170, two ? "take turns" : "fight both sides", SLATE,
                    CENTER);
        }
    }
    ui_text(fb, SMALL, CANVAS_W / 2, 296,
            "Left/Right choose   M W A T or 1-4 pick   ENTER fight   ESC back", SILVER, CENTER);
}
void setup_draw(Game *g, Framebuffer *fb)
{
    const Setup *s = &g->setup;
    backdrop(fb);
    step_bar(fb, s->step);
    if (s->step == SETUP_MAGE_NAME || s->step == SETUP_WARRIOR_NAME)
        name_page(g, fb, s->step == SETUP_WARRIOR_NAME);
    else if (s->step == SETUP_MAGE_STATS || s->step == SETUP_WARRIOR_STATS)
        stats_page(g, fb, s->step == SETUP_WARRIOR_STATS);
    else
        side_page(g, fb);
}
