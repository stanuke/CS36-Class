// Arena Battle: the reward screen (plan 4.1, 4.3)
//
// After a round the player may have levelled up, been offered a skill and
// then gear; the battle hands the screen over until all are seen and taken
// or skipped. A level-up comes first as a banner with the stat increases,
// then skills and gear as large cards over the dimmed arena. Picking runs
// through the battle's own offer keys, so the rules are the same as before.

#include <stdio.h>

#include "gfx.h"
#include "layout.h"
#include "screen_battle.h"
#include "xp.h"

enum
{
    BIG_W = 146,
    BIG_H = 196,
    BIG_Y = 66,
    BIG_GAP = 8
};

void rewards_key(Game *g, int key)
{
    if (g->levelup && !g->paused && !g->log_open)
    {
        if (key == KEY_ENTER || key == ' ')
        {
            g->levelup = 0;
            g->cursor = 0;
        }
        else if (key == KEY_ESC || key == 'p')
            battle_key(g, key); // the pause menu opens here too
        return;
    }
    // The cards sit in one row: up/down move along it like left/right.
    if (key == KEY_UP || key == 'w')
        key = KEY_LEFT;
    else if (key == KEY_DOWN || key == 's')
        key = KEY_RIGHT;
    battle_key(g, key);
}
void rewards_tick(Game *g) { battle_tick(g); }

// The stat lines a level-up adds, from the same xp.h constants levelUpMage/Warrior use.
static int level_lines(const Game *g, int levels, char lines[4][48])
{
    if (g->side == 'M')
    {
        snprintf(lines[0], 48, "Health   +%d   (max %d)", MAGE_LEVEL_HP * levels, g->m->maxHealth);
        snprintf(lines[1], 48, "Mana   +%d   (max %d)", MAGE_LEVEL_MANA * levels, g->m->maxMana);
        snprintf(lines[2], 48, "Spell power   +%d   (now %d)", MAGE_LEVEL_POWER * levels,
                 g->m->spellPower);
        snprintf(lines[3], 48, "Defence   +%d   (now %d)", LEVEL_DEFENCE * levels, g->m->defence);
        return 4;
    }
    snprintf(lines[0], 48, "Health   +%d   (max %d)", WARRIOR_LEVEL_HP * levels, g->w->maxHealth);
    snprintf(lines[1], 48, "Attack   +%d   (now %d)", WARRIOR_LEVEL_ATTACK * levels, g->w->attack);
    snprintf(lines[2], 48, "Defence   +%d   (now %d)", LEVEL_DEFENCE * levels, g->w->defence);
    return 3;
}
static void level_page(Game *g, Framebuffer *fb)
{
    static const IconId icons[2][4] = {{HP, MP, STAR, ARMOR}, {HP, STAR, ARMOR, NONE}};
    char banner[32], who[64], lines[4][48];
    snprintf(banner, sizeof banner, "LEVEL %d!", g->level_to);
    ui_banner(fb, 40, 64, GOLD, banner, 8);
    snprintf(who, sizeof who, "%s grew stronger%s", g->side == 'M' ? g->m->mName : g->w->wName,
             g->levelup > 1 ? " by several levels" : "");
    ui_window(fb, 160, 120, 320, 150, NORMAL);
    ui_text(fb, BODY, CANVAS_W / 2, 132, who, NAVY, CENTER);
    int n = level_lines(g, g->levelup, lines);
    for (int i = 0; i < n; i++)
    {
        ui_icon(fb, icons[g->side == 'W'][i], 190, 156 + i * 22);
        ui_text(fb, BODY, 214, 160 + i * 22, lines[i], i ? INK : GREEN, 0);
    }
    ui_text(fb, SMALL, CANVAS_W / 2, 252, "ENTER continue", SLATE, CENTER);
}
// x of card i when count cards are centred in a row.
static int card_x(int i, int count)
{
    int total = count * BIG_W + (count - 1) * BIG_GAP;
    return (CANVAS_W - total) / 2 + i * (BIG_W + BIG_GAP);
}
// The frame, the key label and the cursor shared by every large card.
static void big_card(Game *g, int i, int count, int rarity, const char *label,
                     const char *name, Framebuffer *fb)
{
    int x = card_x(i, count), on = i == g->cursor;
    ui_card(fb, x, BIG_Y, BIG_W, BIG_H, rarity, on ? HIGHLIGHT : NORMAL);
    if (on)
        ui_cursor(fb, x + 12, BIG_Y - 8, g->tick);
    ui_text(fb, SMALL, x + 12, BIG_Y + 12, label, SLATE, 0);
    ui_text(fb, BODY, x + BIG_W / 2, BIG_Y + 28, name, INK, CENTER);
}
static void skip_big(Game *g, int i, int count, Framebuffer *fb)
{
    int x = card_x(i, count);
    big_card(g, i, count, RARITY_COMMON, "0", "Skip", fb);
    ui_paragraph(fb, BODY, x + 12, BIG_Y + 70, "Keep what you have. You can choose again later.",
                 SLATE, 0, BIG_W - 24);
}
static void heading(Framebuffer *fb, const char *title, const char *keys)
{
    ui_text(fb, TITLE, CANVAS_W / 2, 24, title, CREAM, CENTER | OUTLINE);
    ui_text(fb, SMALL, CANVAS_W / 2, 336, keys, SILVER, CENTER);
}
static void skill_page(Game *g, Framebuffer *fb)
{
    char buf[48];
    int count = g->skills + 1;
    heading(fb, "LEARN A NEW SKILL", "Left/Right choose   1-3 learn   0 skip   ENTER take");
    for (int i = 0; i < g->skills; i++)
    {
        const Move *mv = getMove(g->offers[i]);
        int x = card_x(i, count), cx = x + BIG_W / 2;
        snprintf(buf, sizeof buf, "%d  %s", i + 1, rarityName(mv->rarity));
        big_card(g, i, count, mv->rarity, buf, mv->name, fb);
        ui_icon(fb, move_effect_icon(mv->effect), cx - 8, BIG_Y + 48);
        snprintf(buf, sizeof buf, "%d %s   PWR %d%%", mv->cost, g->side == 'M' ? "MP" : "ST",
                 mv->powerPct);
        ui_text(fb, SMALL, cx, BIG_Y + 74, buf, INK, CENTER);
        for (int p = 0; p < move_power_pips(mv) && p < 10; p++)
            gfx_fill_rect(fb, cx - 34 + p * 7, BIG_Y + 90, 5, 4, palette[DARK_GOLD]);
        ui_paragraph(fb, BODY, x + 12, BIG_Y + 104, move_effect_line(mv->effect), SLATE, 0,
                     BIG_W - 24);
    }
    skip_big(g, g->skills, count, fb);
}
// "+3" in green, "-2" in red, nothing for no change; returns the height used.
static int delta(Framebuffer *fb, int x, int y, const char *label, int change, const char *unit)
{
    char buf[32];
    if (!change)
        return 0;
    snprintf(buf, sizeof buf, "%s %+d%s", label, change, unit);
    ui_text(fb, SMALL, x, y, buf, change > 0 ? GREEN : CRIMSON, 0);
    return 11;
}
static void gear_page(Game *g, Framebuffer *fb)
{
    const int *equipped = g->side == 'M' ? g->m->gear : g->w->gear;
    char buf[64];
    int count = g->items + 1;
    heading(fb, "NEW GEAR", "Left/Right choose   1-3 equip   0 skip   ENTER take");
    for (int i = 0; i < g->items; i++)
    {
        const Gear *it = getGear(g->gear[i]);
        const Gear *old = getGear(equipped[it->slot]);
        int x = card_x(i, count), cx = x + BIG_W / 2;
        snprintf(buf, sizeof buf, "%d  %s", i + 1, rarityName(it->rarity));
        big_card(g, i, count, it->rarity, buf, it->name, fb);
        ui_icon(fb, slot_icon(it->slot), cx - 8, BIG_Y + 46);
        ui_text(fb, SMALL, cx, BIG_Y + 66, slotName(it->slot), SLATE, CENTER);
        describeGear(it, buf, sizeof buf);
        ui_paragraph(fb, SMALL, x + 12, BIG_Y + 80, buf, INK, 0, BIG_W - 24);
        // Old vs new: what the slot holds now, and what changes on equip.
        gfx_fill_rect(fb, x + 10, BIG_Y + 106, BIG_W - 20, 1, palette[PARCHMENT]);
        ui_text(fb, SMALL, x + 12, BIG_Y + 112, "NOW WEARING", STEEL, 0);
        ui_text(fb, SMALL, x + 12, BIG_Y + 124, old ? old->name : "Nothing", INK, 0);
        if (old)
        {
            describeGear(old, buf, sizeof buf);
            ui_paragraph(fb, SMALL, x + 12, BIG_Y + 136, buf, SLATE, 0, BIG_W - 24);
        }
        int dp = it->power - (old ? old->power : 0), dd = it->defence - (old ? old->defence : 0);
        int dc = it->critPct - (old ? old->critPct : 0);
        int y = BIG_Y + 158;
        if (!dp && !dd && !dc)
            ui_text(fb, SMALL, x + 12, y, "No change", SLATE, 0);
        y += delta(fb, x + 12, y, g->side == 'M' ? "Spell power" : "Attack", dp, "");
        y += delta(fb, x + 12, y, "Defence", dd, "");
        delta(fb, x + 12, y, "Crit", dc, "%");
    }
    skip_big(g, g->items, count, fb);
}
void rewards_draw(Game *g, Framebuffer *fb)
{
    if (g->log_open)
    {
        battle_log_draw(g, fb);
        return;
    }
    stage_draw(fb, &g->stage, g->m, g->w, g->side, g->tick, 0, 0);
    gfx_fill_rect(fb, 0, MESSAGE_Y, CANVAS_W, CANVAS_H - MESSAGE_Y, palette[NAVY]);
    ui_dim(fb, 5);
    if (g->levelup)
        level_page(g, fb);
    else if (g->skills)
        skill_page(g, fb);
    else if (g->items)
        gear_page(g, fb);
    if (g->paused)
        battle_pause_draw(g, fb);
}
