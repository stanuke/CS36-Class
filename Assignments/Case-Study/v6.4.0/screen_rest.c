// Arena Battle: the rest stop screen (plan 4.1, 4.4)
//
// Every REST_EVERY rounds the player picks rest or a side battle by the
// campfire. The pick runs doRestStop() exactly as the terminal does (same
// rolls, same damage carried over); rest.c records what happened in a
// RestTrace and this screen plays it back on the battle sequencer: a heal
// by the fire, or the exchanges with the level-scaled monster.

#include <stdio.h>

#include "combat.h"
#include "gfx.h"
#include "layout.h"
#include "popups.h"
#include "screen_battle.h"
#include "turn.h"

enum
{
    FIRE_X = 330,
    FIRE_Y = 236
};

// The side that is not the player's stands in for the monster on the timeline.
static char foe_of(char side) { return side == CLASS_MAGE ? CLASS_WARRIOR : CLASS_MAGE; }

void rest_pick(Game *g, int choice)
{
    size_t first = g->events.count;
    rest_set_trace(&g->rest_trace);
    doRestStop(g->side, choice, g->m, g->w);
    rest_set_trace(NULL);
    if (g->rest == 2) // the AI warrior's stop waited for the player mage's
        doRestStop(CLASS_WARRIOR, chooseRest(CLASS_WARRIOR, g->side, g->m, g->w), g->m, g->w);
    g->rest = 0;
    // Side battle XP can level the player up: the reward screen shows it next.
    for (size_t i = first; i < g->events.count; i++)
        if (g->events.items[i].type == EV_LEVEL_UP && g->events.items[i].actor == g->side)
        {
            g->levelup += g->events.items[i].amount;
            g->level_to = g->events.items[i].moveId;
        }

    const RestTrace *t = &g->rest_trace;
    char me = g->side, foe = foe_of(me);
    BattleEvent ev[REST_TRACE_HITS + 1];
    int n = 0;
    if (t->choice == REST_CHOICE_REST)
        ev[n++] = (BattleEvent){EV_REST, me, me, t->healthAfter - t->healthBefore, NO_MOVE};
    else
    {
        for (int i = 0; i < t->hitCount; i++)
        {
            const SideHit *h = &t->hits[i];
            ev[n++] = (BattleEvent){h->missed ? EV_MISS : h->crit ? EV_CRIT : EV_HIT,
                                    h->byMonster ? foe : me, h->byMonster ? me : foe, h->amount,
                                    NO_MOVE};
        }
        if (t->won)
            ev[n++] = (BattleEvent){EV_FAINT, me, foe, 0, NO_MOVE};
    }
    Meters from[2];
    from[stage_slot(me)] = (Meters){t->healthBefore, 0, t->healthBefore};
    from[stage_slot(foe)] = (Meters){t->mon.health, 0, t->mon.health};
    timeline_build(&g->rest_seq, ev, (size_t)n, from);
    fx_seed(&g->fx, 0x5EED0000u + (unsigned)*g->count);
    g->rest_scene = 1;
}

void rest_key(Game *g, int key)
{
    if (!g->rest_scene || g->paused || g->log_open)
    {
        battle_key(g, key); // the two cards, or the pause menu and log over them
        return;
    }
    if (key == KEY_ESC || key == 'p')
        battle_key(g, key); // opens the pause menu
    else if (key == 'f')
        g->speed = g->speed == 1 ? 2 : 1;
    else if (key == ' ' || key == KEY_ENTER)
    {
        if (timeline_busy(&g->rest_seq))
            timeline_skip(&g->rest_seq); // SPACE skips, as in the battle
        else
            g->rest_scene = 0; // back to the battle (or a level-up first)
    }
}

// Where fighter slot (0 mage, 1 warrior) stands, its chest for effects.
static void spot(const Game *g, int slot, int *x, int *y, int *size)
{
    stage_spot(g->side, slot, x, y, size);
}
void rest_tick(Game *g)
{
    if (!g->rest_scene)
        battle_tick(g); // the cards: the scene behind still moves
    else if (!g->paused && !g->log_open)
    {
        g->tick++;
        fx_step(&g->fx);
        if (timeline_busy(&g->rest_seq))
            timeline_advance(&g->rest_seq, g->speed);
        const Cue *c;
        while ((c = timeline_next(&g->rest_seq)))
        {
            int x, y, size, target = stage_slot(c->ev.target);
            spot(g, target, &x, &y, &size);
            y -= size / 2;
            if (c->kind == CUE_IMPACT)
                fx_emit(&g->fx, c->ev.type == EV_CRIT ? EMIT_CRIT : EMIT_IMPACT, VFX_SLASH, x, y,
                        fx_count(c->ev.type == EV_CRIT ? 28 : 14));
            else if (c->kind == CUE_NUMBER && c->ev.type == EV_MISS)
                fx_emit(&g->fx, EMIT_PUFF, VFX_SLASH, x, y, fx_count(8));
            else if (c->kind == CUE_NUMBER && c->ev.type == EV_REST)
                fx_emit(&g->fx, EMIT_HEAL, VFX_ARCANE, x, y, fx_count(24));
        }
    }
    if (!g->paused && !g->log_open && g->tick % 5 == 0)
        fx_emit(&g->fx, EMIT_FLAME, VFX_FIRE, FIRE_X, FIRE_Y - 14, 1); // embers
}

// Night sky, a clearing and the campfire, flames flickering with the tick.
static void campfire(Framebuffer *fb, int tick)
{
    gfx_fill_gradient_v(fb, 0, 0, CANVAS_W, 190, palette[NAVY], palette[PLUM]);
    for (int i = 0; i < 40; i++) // the same stars every frame
        gfx_put_pixel(fb, (i * 97 + 13) % CANVAS_W, (i * 53 + 7) % 150,
                      palette[(i + tick / 20) % 7 ? SILVER : WHITE]);
    gfx_fill_rect(fb, 0, 170, CANVAS_W, 24, palette[FOREST]);
    for (int x = 0; x < CANVAS_W; x += 32) // treeline
        gfx_fill_triangle(fb, x - 6, 176, x + 16, 120 + (x * 7) % 30, x + 38, 176,
                          palette[FOREST]);
    gfx_fill_rect(fb, 0, 190, CANVAS_W, MESSAGE_Y - 190, palette[GREEN]);
    gfx_fill_ellipse(fb, FIRE_X, FIRE_Y + 4, 70, 18, palette[LEAF]); // firelight on the grass
    gfx_fill_rect(fb, FIRE_X - 26, FIRE_Y - 4, 52, 8, palette[LEATHER]);
    gfx_fill_rect(fb, FIRE_X - 18, FIRE_Y - 8, 36, 6, palette[WOOD]);
    int f = tick / 6 % 3;
    gfx_fill_triangle(fb, FIRE_X - 18, FIRE_Y - 6, FIRE_X - 2 + f, FIRE_Y - 44 - 3 * f,
                      FIRE_X + 18, FIRE_Y - 6, palette[ORANGE]);
    gfx_fill_triangle(fb, FIRE_X - 11, FIRE_Y - 6, FIRE_X + 2 - f, FIRE_Y - 32 + 2 * f,
                      FIRE_X + 11, FIRE_Y - 6, palette[GOLD]);
    gfx_fill_triangle(fb, FIRE_X - 5, FIRE_Y - 6, FIRE_X, FIRE_Y - 18 - f, FIRE_X + 5,
                      FIRE_Y - 6, palette[BUTTER]);
}
// The player's fighter from behind on the left, as in the battle.
static void fighter(Game *g, Framebuffer *fb)
{
    int slot = stage_slot(g->side), x, y, size;
    spot(g, slot, &x, &y, &size);
    const Sprite2B *s = g->staged ? g->stage.legacy[slot] : NULL;
    gfx_fill_ellipse(fb, x, y - 6, 60, 12, palette[FOREST]);
    if (!s)
    {
        ui_icon(fb, slot ? ICON_WARRIOR : ICON_MAGE, x - 8, y - 70);
        return;
    }
    uint32_t colors[] = {0, palette[INK], palette[slot ? CRIMSON : ROYAL],
                         palette[slot ? BUTTER : ICE]};
    int scale = size / s->height, bob = g->tick / 20 % 2;
    gfx_blit_sprite2b(fb, s, colors, x - s->width * scale / 2, y - s->height * scale + bob, scale,
                      0);
}
// Placeholder monster: a framed card with its tiny ASCII picture from rest.c.
static void monster(Game *g, Framebuffer *fb, int beaten)
{
    const Monster *mon = &g->rest_trace.mon;
    int x, y, size;
    spot(g, stage_slot(foe_of(g->side)), &x, &y, &size);
    gfx_fill_ellipse(fb, x, y, 56, 12, palette[FOREST]);
    if (beaten)
    {
        ui_text(fb, TITLE, x, y - 30, "KO", CRIMSON, CENTER | OUTLINE);
        return;
    }
    int bob = g->tick / 15 % 2;
    ui_window(fb, x - size / 2, y - size + bob, size, size - 8, DISABLED);
    for (int i = 0; i < 3; i++)
        ui_text(fb, BODY, x, y - size + 22 + i * 14 + bob, mon->art[i], INK, CENTER);
}
// "Lv 3 Goblin" or the fighter's name, over an HP bar with numbers.
static void panel(Framebuffer *fb, int x, int y, const char *name, Meters shown, int max)
{
    char buf[32];
    int pct = max > 0 ? shown.hp * 100 / max : 0;
    ui_window(fb, x, y, 256, 50, NORMAL);
    ui_text(fb, BODY, x + 14, y + 10, name, INK, 0);
    ui_icon(fb, HP, x + 14, y + 26);
    ui_bar(fb, x + 36, y + 30, 140, 8, shown.hp, max, shown.hp,
           pct > 50 ? LEAF : pct > 25 ? BUTTER : RED);
    snprintf(buf, sizeof buf, "%d/%d", shown.hp, max);
    ui_text(fb, SMALL, x + 186, y + 30, buf, SLATE, 0);
}
// The fight in words, monster named, newest at the bottom.
static int line_for(const Game *g, const BattleEvent *e, char *buf, size_t size, int *color)
{
    const char *me = g->side == CLASS_MAGE ? g->m->mName : g->w->wName;
    const char *mon = g->rest_trace.mon.name;
    int byMe = e->actor == g->side;
    *color = INK;
    if (e->type == EV_REST)
    {
        *color = GREEN;
        return snprintf(buf, size, "%s rests by the fire: +%d HP, %s refilled.", me, e->amount,
                        resourceName(g->side));
    }
    if (e->type == EV_MISS && byMe)
        return snprintf(buf, size, "%s misses the %s.", me, mon);
    if (e->type == EV_MISS)
        return snprintf(buf, size, "The %s misses %s.", mon, me);
    if (e->type == EV_FAINT)
    {
        *color = DARK_GOLD;
        return snprintf(buf, size, "The %s is beaten!", mon);
    }
    if (e->type == EV_CRIT)
        *color = RED;
    if (byMe)
        return snprintf(buf, size, "%s%s hits the %s for %d.", e->type == EV_CRIT ? "CRIT! " : "",
                        me, mon, e->amount);
    return snprintf(buf, size, "The %s hits %s for %d.", mon, me, e->amount);
}
static void messages(Game *g, Framebuffer *fb)
{
    const RestTrace *t = &g->rest_trace;
    char buf[128];
    int color;
    ui_window(fb, 6, CARD_Y, 628, 88, NORMAL);
    int done = !timeline_busy(&g->rest_seq); // then the result takes the bottom line
    for (int back = 0; back < 3 - done; back++)
    {
        const BattleEvent *e = timeline_message(&g->rest_seq, back);
        if (e && line_for(g, e, buf, sizeof buf, &color))
            ui_text(fb, BODY, 20, 318 - (back + done) * 20, buf, color, 0);
    }
    const char *hint = "SPACE skip   F speed";
    if (!timeline_busy(&g->rest_seq))
    {
        const char *me = g->side == CLASS_MAGE ? g->m->mName : g->w->wName;
        if (t->choice == REST_CHOICE_REST)
            snprintf(buf, sizeof buf, "Rested: %d/%d HP.", t->healthAfter, t->maxHealth);
        else if (t->won)
            snprintf(buf, sizeof buf, "%s wins: -%d HP, +%d XP.", me,
                     t->healthBefore - t->healthAfter, t->xp);
        else
            snprintf(buf, sizeof buf, "%s retreats from the %s: -%d HP, no XP.", me, t->mon.name,
                     t->healthBefore - t->healthAfter);
        ui_text(fb, BODY, 20, 318, buf, NAVY, 0);
        hint = "ENTER continue";
    }
    ui_text(fb, SMALL, 618 - ui_width(SMALL, hint), 338, hint, SLATE, 0);
}
void rest_draw(Game *g, Framebuffer *fb)
{
    if (g->log_open)
    {
        battle_log_draw(g, fb);
        return;
    }
    campfire(fb, g->tick);
    int me = stage_slot(g->side), foe = !me;
    int side_battle = g->rest_scene && g->rest_trace.choice == REST_CHOICE_SIDE;
    if (side_battle)
    {
        char name[48];
        int beaten = 0;
        for (int i = 0; i < g->rest_seq.fired; i++)
            beaten |= g->rest_seq.cues[i].kind == CUE_FAINT;
        monster(g, fb, beaten);
        snprintf(name, sizeof name, "Lv %d %s", g->rest_trace.mon.level, g->rest_trace.mon.name);
        panel(fb, FOE_PANEL_X, FOE_PANEL_Y, name, timeline_meters(&g->rest_seq, foe),
              g->rest_trace.mon.health);
    }
    fighter(g, fb);
    fx_draw(fb, &g->fx);
    if (g->rest_scene)
    {
        popups_draw(fb, &g->rest_seq, g->side);
        panel(fb, PLAYER_PANEL_X, PLAYER_PANEL_Y + 20,
              g->side == CLASS_MAGE ? g->m->mName : g->w->wName,
              timeline_meters(&g->rest_seq, me), g->rest_trace.maxHealth);
    }
    if (!side_battle) // the monster's panel takes the top
        ui_text(fb, TITLE, CANVAS_W / 2, 24, "REST STOP", CREAM, CENTER | OUTLINE);
    gfx_fill_rect(fb, 0, MESSAGE_Y, CANVAS_W, CANVAS_H - MESSAGE_Y, palette[NAVY]);
    if (g->rest_scene)
        messages(g, fb);
    else if (g->rest)
        battle_rest_cards(g, fb);
    if (g->paused)
        battle_pause_draw(g, fb);
}
