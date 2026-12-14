#include "popups.h"
#include "palette.h"
#include "stage.h"
#include "ui.h"
#include <stdio.h>

int popup_text(const BattleEvent *e, char *text, size_t size, int *color, const char **label,
               int *fighter)
{
    *label = "";
    *fighter = stage_slot(e->target);
    switch (e->type)
    {
    case EV_HIT:
        *color = WHITE;
        snprintf(text, size, "-%d", e->amount);
        return 1;
    case EV_CRIT:
        *color = RED;
        *label = "CRIT!";
        snprintf(text, size, "-%d", e->amount);
        return 1;
    case EV_BURN_TICK:
        *color = ORANGE;
        snprintf(text, size, "-%d", e->amount);
        return 1;
    case EV_MISS:
    case EV_DODGE:
        *color = SILVER;
        snprintf(text, size, e->type == EV_MISS ? "MISS" : "DODGE");
        return 1;
    case EV_LIFESTEAL:
    case EV_REST:
        *color = LEAF;
        *fighter = stage_slot(e->actor);
        snprintf(text, size, "+%d", e->amount);
        return 1;
    default:
        return 0;
    }
}

void popup_motion(int elapsed, int length, int *rise, int *level)
{
    // Rise fast, slow down, then fade out over the last third.
    int fade = length / 3 ? length / 3 : 1;
    *rise = elapsed < 16 ? elapsed : 16 + (elapsed - 16) / 4;
    *level = elapsed < 0 || elapsed >= length ? 0
             : elapsed < length - fade      ? 8
                                            : ((length - elapsed) * 8 + fade - 1) / fade;
}

void popups_draw(Framebuffer *fb, const Timeline *t, char side)
{
    for (int i = 0; i < t->count && t->cues[i].start <= t->clock; i++)
    {
        const Cue *c = &t->cues[i];
        char text[16];
        const char *label;
        int color, fighter, rise, level, x, y, size;
        if (c->kind != CUE_NUMBER || !popup_text(&c->ev, text, sizeof text, &color, &label, &fighter))
            continue;
        popup_motion(t->clock - c->start, c->length, &rise, &level);
        if (!level)
            continue;
        stage_spot(side, fighter, &x, &y, &size);
        int top = y - size - 16 - rise;
        ui_text_fade(fb, TITLE, x, top, text, color, CENTER | OUTLINE | (*label ? DOUBLE : 0),
                     level);
        if (*label)
            ui_text_fade(fb, TITLE, x, top - 14, label, GOLD, CENTER | OUTLINE, level);
    }
}
