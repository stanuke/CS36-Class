// Arena Battle: the end screens (plan 4.1, 4.5)
//
// After the banner and the battle log. A stalemate sits the fighters down
// for the tea party first: poison the tea or not, who you are (auto-battle),
// then a cup; the cup is rolled by teaPartyPour(), the same code and the
// same rand() call as the terminal's teaParty(). Then finishBattle() saves
// the fight exactly like main() does and the results page fills the XP bars,
// marks level-ups and shows the bonus tally. Nothing asks in the terminal.

#include <stdio.h>

#include "combat.h"
#include "gfx.h"
#include "layout.h"
#include "screen_battle.h"
#include "xp.h"

static void results(Game *g)
{
    g->end_phase = END_RESULTS;
    g->end_start = g->tick;
    if (!g->finished)
    {
        finishBattle(*g->rounds, g->m, g->w, *g->count, &g->result);
        g->finished = 1;
    }
}
void end_begin(Game *g)
{
    g->end_cursor = 0;
    g->end_start = g->tick;
    if (!dead(g->m->mHealth) && !dead(g->w->wHealth) && isStalemate(g->m, g->w))
        g->end_phase = END_TEA_ASK;
    else
        results(g);
}
// Arrow keys move a cursor over count choices; returns the choice picked
// (by number key, its letter in letters, or ENTER on the cursor) or -1.
static int choose(Game *g, int key, int count, const char *letters)
{
    if (key == KEY_LEFT || key == KEY_UP || key == 'a')
        g->end_cursor = (g->end_cursor + count - 1) % count;
    if (key == KEY_RIGHT || key == KEY_DOWN || key == 'd')
        g->end_cursor = (g->end_cursor + 1) % count;
    if (key == KEY_ENTER)
        return g->end_cursor;
    if (key >= '1' && key < '1' + count)
        return key - '1';
    for (int i = 0; letters && letters[i]; i++)
        if (key == letters[i])
            return i;
    return -1;
}
static void pour(Game *g, int cup)
{
    g->tea_cup = cup;
    g->tea_poison = teaPartyPour(g->m, g->w, g->tea_side, cup);
    g->end_phase = END_TEA_REVEAL;
    g->end_start = g->tick;
}
void end_key(Game *g, int key)
{
    int pick;
    switch (g->end_phase)
    {
    case END_TEA_ASK:
        pick = key == KEY_ESC ? 1 : choose(g, key, 2, "yn");
        if (pick == 1)
            results(g); // just tea: they part as friends (a draw)
        else if (pick == 0)
        {
            g->tea_side = g->side;
            g->end_cursor = 0;
            g->end_phase = g->side ? END_TEA_CUP : END_TEA_SIDE;
        }
        break;
    case END_TEA_SIDE:
        pick = choose(g, key, 2, "mw");
        if (pick >= 0)
        {
            g->tea_side = pick ? CLASS_WARRIOR : CLASS_MAGE;
            g->end_cursor = 0;
            g->end_phase = END_TEA_CUP;
        }
        else if (key == KEY_ESC)
            g->end_phase = END_TEA_ASK;
        break;
    case END_TEA_CUP:
        pick = choose(g, key, TEA_CUPS, NULL);
        if (pick >= 0)
            pour(g, pick + 1);
        else if (key == KEY_ESC)
            g->end_phase = g->side ? END_TEA_ASK : END_TEA_SIDE;
        break;
    case END_TEA_REVEAL:
        if (key == KEY_ENTER || key == ' ')
            results(g);
        break;
    default:
        if (key == KEY_ESC)
            g->done = 1;
        else if ((key == KEY_ENTER || key == ' ') && g->tick - g->end_start < XP_FILL_TICKS)
            g->end_start = g->tick - XP_FILL_TICKS; // fill the bars at once
        else if (key == KEY_ENTER || key == ' ')
            g->done = 1;
        break;
    }
}
void end_tick(Game *g)
{
    g->tick++;
    fx_step(&g->fx);
}

// All the XP a fighter has, counted from level 1, so gains can span levels.
static int total_xp(int level, int xp)
{
    int sum = xp;
    for (int l = 1; l < level; l++)
        sum += xpForNextLevel(l);
    return sum;
}
void end_xp_shown(const Game *g, int fighter, int *level, int *xp)
{
    int now_level = fighter ? g->w->level : g->m->level;
    int now_xp = fighter ? g->w->exp_point : g->m->exp_point;
    int from_level = g->start_level[fighter] < 1 ? 1 : g->start_level[fighter];
    int gained = total_xp(now_level, now_xp) - total_xp(from_level, g->start_xp[fighter]);
    int t = g->tick - g->end_start;
    if (t > XP_FILL_TICKS)
        t = XP_FILL_TICKS;
    *level = from_level;
    *xp = g->start_xp[fighter];
    addXp(level, xp, gained * t / XP_FILL_TICKS);
}

// The two fighters at a table with three cups; the poisoned one turns green.
static void tea_table(Game *g, Framebuffer *fb)
{
    gfx_fill_gradient_v(fb, 0, 0, CANVAS_W, 200, palette[NAVY], palette[PLUM]);
    gfx_fill_rect(fb, 0, 200, CANVAS_W, MESSAGE_Y - 200, palette[DARK_LEATHER]);
    for (int i = 0; i < 2; i++)
    {
        const Sprite2B *s = g->staged ? g->stage.legacy[i] : NULL;
        int x = i ? 520 : 120;
        if (s)
        {
            uint32_t colors[] = {0, palette[INK], palette[i ? CRIMSON : ROYAL],
                                 palette[i ? BUTTER : ICE]};
            gfx_blit_sprite2b(fb, s, colors, x - 48, 220 - 96, 6, i);
        }
        else
            ui_icon(fb, i ? ICON_WARRIOR : ICON_MAGE, x - 8, 180);
    }
    gfx_fill_rect(fb, 200, 196, 240, 14, palette[WOOD]); // the table
    gfx_fill_rect(fb, 212, 210, 10, 50, palette[LEATHER]);
    gfx_fill_rect(fb, 418, 210, 10, 50, palette[LEATHER]);
    for (int c = 0; c < TEA_CUPS; c++)
    {
        int x = 248 + c * 72, picking = g->end_phase == END_TEA_CUP;
        int poisoned = g->end_phase == END_TEA_REVEAL && c + 1 == g->tea_poison;
        gfx_fill_rect(fb, x - 14, 170, 28, 26, palette[poisoned ? LIME : CREAM]);
        gfx_fill_rect(fb, x - 14, 170, 28, 4, palette[poisoned ? GREEN : WOOD]); // tea
        gfx_fill_rect(fb, x + 14, 176, 6, 12, palette[CREAM]);                // handle
        char n[2] = {(char)('1' + c), 0};
        ui_text(fb, BODY, x, 150, n, picking && g->end_cursor == c ? GOLD : CREAM,
                CENTER | SHADOW);
        if (picking && g->end_cursor == c)
            ui_cursor(fb, x - 20, 156, g->tick);
        if (g->end_phase == END_TEA_REVEAL && c + 1 == g->tea_cup)
            ui_text(fb, SMALL, x, 214, "yours", BUTTER, CENTER);
    }
}
static void tea_text(Game *g, Framebuffer *fb)
{
    char buf[128];
    const char *a = g->m->mName, *b = g->w->wName;
    ui_window(fb, 6, CARD_Y, 628, 88, NORMAL);
    switch (g->end_phase)
    {
    case END_TEA_ASK:
        snprintf(buf, sizeof buf, "Neither %s nor %s can hurt the other.", a, b);
        ui_text(fb, BODY, 20, 278, buf, INK, 0);
        ui_text(fb, BODY, 20, 296, "They sit down, drink tea, and make peace...", INK, 0);
        ui_text(fb, BODY, 20, 316, "Psst! Poison the tea?", CRIMSON, 0);
        ui_text(fb, BODY, 260, 316, g->end_cursor ? "  Yes   > No" : "> Yes     No", NAVY, 0);
        ui_text(fb, SMALL, 20, 338, "Y yes   N no   Left/Right + ENTER", SLATE, 0);
        break;
    case END_TEA_SIDE:
        ui_text(fb, BODY, 20, 284, "Who are you?", INK, 0);
        snprintf(buf, sizeof buf, g->end_cursor ? "  %s (mage)   > %s (warrior)"
                                                : "> %s (mage)     %s (warrior)",
                 a, b);
        ui_text(fb, BODY, 20, 306, buf, NAVY, 0);
        ui_text(fb, SMALL, 20, 338, "M mage   W warrior   ESC back", SLATE, 0);
        break;
    case END_TEA_CUP:
        snprintf(buf, sizeof buf, "One cup is poisoned. Pick your cup, %s.",
                 g->tea_side == CLASS_MAGE ? a : b);
        ui_text(fb, BODY, 20, 284, buf, INK, 0);
        ui_text(fb, SMALL, 20, 338, "1-3 or Left/Right + ENTER   ESC back", SLATE, 0);
        break;
    default:
    {
        int mage_out = dead(g->m->mHealth);
        snprintf(buf, sizeof buf, "The poison was in cup %d.", g->tea_poison);
        ui_text(fb, BODY, 20, 284, buf, INK, 0);
        snprintf(buf, sizeof buf, "%s drinks the poison and collapses.", mage_out ? a : b);
        ui_text(fb, BODY, 20, 304, buf, CRIMSON, 0);
        ui_text(fb, SMALL, 20, 338, "ENTER continue", SLATE, 0);
        break;
    }
    }
}
// One fighter's XP row: portrait icon, level, the filling bar and the gain.
static void xp_row(Game *g, Framebuffer *fb, int i, int y)
{
    char buf[64];
    int level, xp, now_level = i ? g->w->level : g->m->level;
    end_xp_shown(g, i, &level, &xp);
    int from = g->start_level[i] < 1 ? 1 : g->start_level[i];
    int gained = total_xp(now_level, i ? g->w->exp_point : g->m->exp_point) -
                 total_xp(from, g->start_xp[i]);
    int mine = g->side == 0 || g->side == (i ? CLASS_WARRIOR : CLASS_MAGE);
    ui_window(fb, 60, y, 520, 58, mine ? HIGHLIGHT : NORMAL);
    ui_icon(fb, i ? ICON_WARRIOR : ICON_MAGE, 76, y + 12);
    snprintf(buf, sizeof buf, "%s  Lv %d", i ? g->w->wName : g->m->mName, level);
    ui_text(fb, BODY, 100, y + 12, buf, INK, 0);
    snprintf(buf, sizeof buf, "+%d XP", gained);
    ui_text(fb, BODY, 560 - ui_width(BODY, buf), y + 12, buf, DARK_GOLD, 0);
    ui_icon(fb, XP, 76, y + 32);
    ui_bar(fb, 100, y + 36, 360, 8, xp, xpForNextLevel(level), xp, GOLD);
    snprintf(buf, sizeof buf, "%d/%d", xp, xpForNextLevel(level));
    ui_text(fb, SMALL, 470, y + 36, buf, SLATE, 0);
    if (level > from && (g->tick / 12) % 4)
    {
        snprintf(buf, sizeof buf, "LEVEL UP! %d", level);
        ui_text(fb, SMALL, 300, y + 12, buf, GOLD, OUTLINE);
    }
}
static void results_page(Game *g, Framebuffer *fb)
{
    char text[64], buf[96];
    int color;
    fb_clear(fb, palette[NAVY]);
    game_outcome(g, text, sizeof text, &color);
    ui_banner(fb, 16, 56, color, text, 8);
    for (int i = 0; i < 2; i++)
        xp_row(g, fb, i, 88 + i * 66);
    ui_window(fb, 60, 226, 520, 72, NORMAL);
    ui_text(fb, TITLE, 80, 238, "BONUS POINTS", NAVY, 0);
    if (g->result.winner)
    {
        const char *name = g->result.winner == CLASS_MAGE ? g->m->mName : g->w->wName;
        snprintf(buf, sizeof buf, "+%d this battle", g->result.bonus);
        ui_text(fb, BODY, 80, 260, buf, GREEN, 0);
        snprintf(buf, sizeof buf, "%s's tally: %d", name, g->result.tally);
        ui_text(fb, BODY, 80, 278, buf, INK, 0);
    }
    else
        ui_text(fb, BODY, 80, 264, "A draw: nobody earns bonus points.", SLATE, 0);
    ui_text(fb, SMALL, CANVAS_W / 2, 320, "Saved. ENTER close   (the report is in the terminal)",
            SILVER, CENTER);
}
void end_draw(Game *g, Framebuffer *fb)
{
    if (g->end_phase == END_RESULTS)
    {
        results_page(g, fb);
        return;
    }
    tea_table(g, fb);
    ui_text(fb, TITLE, CANVAS_W / 2, 24, "TEA PARTY", CREAM, CENTER | OUTLINE);
    gfx_fill_rect(fb, 0, MESSAGE_Y, CANVAS_W, CANVAS_H - MESSAGE_Y, palette[NAVY]);
    tea_text(g, fb);
}
