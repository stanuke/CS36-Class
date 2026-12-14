#include "stage.h"
#include "layout.h"
#include <stdio.h>
#include <string.h>
#include "present_sdl.h"
void stage_init(Stage *s, const char *root, const Mage *m, const Warrior *w)
{
    *s = (Stage){0};
    for (int i = 0; i < 2; i++)
    {
        s->legacy[i] = sprite2b_load_class(root, i ? "warrior" : "mage", "idle");
        s->shown[i] = meters(i ? 'W' : 'M', m, w);
        for (int back = 0; back < 2; back++)
        {
            char path[256];
            snprintf(path, sizeof path, "%s/%s/%s/anim.txt", root, i ? "warrior" : "mage",
                     back ? "back" : "front");
            // No anim.txt yet (only idle_0 is drawn): use the built-in clips quietly.
            FILE *f = fopen(path, "r");
            if (f)
                fclose(f);
            if (!f || !manifest_load(&s->clips[i][back], path))
                anim_default(&s->clips[i][back]);
        }
    }
    stage_arena(s, "colosseum");
}
void stage_arena(Stage *s, const char *name)
{
    char dir[256], path[300];
    arena_free(&s->arena);
    snprintf(dir, sizeof dir, "arenas/%s", name);
    snprintf(path, sizeof path, "%s/arena.txt", dir);
    // No art yet is normal (stay quiet); broken art says why, then falls back.
    FILE *f = fopen(path, "r");
    if (f)
        fclose(f);
    if (!f || !arena_load(&s->arena, dir))
        arena_fallback(&s->arena);
}
void stage_react(Stage *s, const BattleEvent *e, int tick)
{
    if (e->type == EV_MOVE_USED)
        anim_play(&s->anim[stage_slot(e->actor)], ANIM_ATTACK, tick);
    else if ((e->type == EV_HIT || e->type == EV_CRIT || e->type == EV_BURN_TICK) &&
             s->anim[stage_slot(e->target)].state != ANIM_FAINT)
    {
        anim_play(&s->anim[stage_slot(e->target)], ANIM_HIT, tick); // the knockback lean
        s->flash[stage_slot(e->target)] = tick + flash_ticks();
    }
    else if (e->type == EV_FAINT)
        anim_play(&s->anim[stage_slot(e->target)], ANIM_FAINT, tick);
}
int flash_ticks(void) { return 2 * LOGIC_HZ / app_fps(); }
void stage_shake(Framebuffer *fb, int dx, int dy)
{
    if (!dx && !dy)
        return;
    int w = fb->width, h = MESSAGE_Y < fb->height ? MESSAGE_Y : fb->height;
    uint32_t *p = fb->pixels, ink = palette[INK];
    // Walk rows away from the direction they move so no source is overwritten first.
    for (int k = 0; k < h; k++)
    {
        int y = dy > 0 ? h - 1 - k : k, from = y - dy;
        uint32_t *row = p + y * w;
        if (from < 0 || from >= h)
        {
            for (int x = 0; x < w; x++)
                row[x] = ink;
            continue;
        }
        memmove(row + (dx > 0 ? dx : 0), p + from * w + (dx < 0 ? -dx : 0),
                (size_t)(w - (dx < 0 ? -dx : dx)) * sizeof *row);
        for (int x = 0; x < (dx < 0 ? -dx : dx); x++)
            row[dx > 0 ? x : w - 1 - x] = ink;
    }
}
// The frame for the fighter's clip, else idle_0, else NULL (legacy art or placeholder).
static Sprite4 *frame_art(int fighter, int back, AnimState state, int frame)
{
    char path[128];
    const char *cls = fighter ? "warrior" : "mage", *view = back ? "back" : "front";
    snprintf(path, sizeof path, "sprites/%s/%s/%s_%d.txt", cls, view, anim_names[state], frame);
    Sprite4 *sprite = art(path);
    if (sprite || (state == ANIM_IDLE && frame == 0))
        return sprite;
    snprintf(path, sizeof path, "sprites/%s/%s/idle_0.txt", cls, view);
    return art(path);
}
void stage_close(Stage *s)
{
    for (int i = 0; i < 2; i++)
        sprite2b_destroy(s->legacy[i]);
    arena_free(&s->arena);
}
void stage_spot(char side, int fighter, int *x, int *y, int *size)
{
    int back = (fighter == 1) == (side == 'W');
    *x = back ? PLAYER_X : FOE_X;
    *y = back ? PLAYER_Y : FOE_Y;
    *size = back ? 128 : 96;
}
void stage_draw(Framebuffer *fb, Stage *s, const Mage *m, const Warrior *w, char side, int tick,
                int dx, int dy)
{
    arena_draw(fb, &s->arena, tick, arena_sway(tick), dx, dy);
    for (int back = 0; back <= 1; back++)
    {
        int i = back ? (side == 'W') : (side != 'W');
        int x, y, size, r = back ? 112 : 88;
        stage_spot(side, i, &x, &y, &size);
        if (s->arena.platform[back])
            sprite4_draw(fb, s->arena.platform[back], x, y, 0, -1, NULL);
        else
        {
            gfx_fill_ellipse(fb, x, y, r, 17, palette[WOOD]);
            gfx_fill_ellipse(fb, x, y - 4, r, 15, palette[PARCHMENT]);
        }
        Manifest *clips = &s->clips[i][back];
        int frame = anim_update(&s->anim[i], clips, tick);
        // Fighters bob out of step; the player (left) faces right, the foe left.
        Pose pose = anim_pose(&s->anim[i], clips, tick, i * 4, back ? 1 : -1);
        Sprite4 *sprite = frame_art(i, back, s->anim[i].state, frame);
        int flash = tick < s->flash[i];
        if (sprite || !s->legacy[i])
            sprite4_draw(fb, sprite, x + pose.dx, y + pose.dy, 0, flash ? WHITE : -1, NULL);
        else
        {
            uint32_t colors[] = {0, palette[flash ? WHITE : INK],
                                 palette[flash ? WHITE : i ? CRIMSON : ROYAL],
                                 palette[flash ? WHITE : i ? BUTTER : ICE]};
            gfx_blit_sprite2b(fb, s->legacy[i], colors, x - size / 2 + pose.dx,
                              y - size + pose.dy, size / 16, !back);
        }
        hud(fb, m, w, i ? 'W' : 'M', back, s->shown[i]);
    }
}
