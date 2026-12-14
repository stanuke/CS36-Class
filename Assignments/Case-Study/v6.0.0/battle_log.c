#include "battle_log.h"
#include "moves.h"
#include "gear.h"
#include "palette.h"
#include <stdio.h>
#include <stdlib.h>

static const char *who(char side, const Mage *m, const Warrior *w)
{
    return side == CLASS_MAGE ? m->mName : side == CLASS_WARRIOR ? w->wName : "?";
}
static const char *move_name(int id)
{
    const Move *mv = getMove(id);
    return mv ? mv->name : "a move";
}
int log_line_for_event(const BattleEvent *e, const Mage *m, const Warrior *w, LogLine *out)
{
    const char *actor = who(e->actor, m, w), *target = who(e->target, m, w);
    char *t = out->text;
    size_t n = sizeof out->text;
    out->font = BODY;
    out->color = INK;
    switch (e->type)
    {
    case EV_ROUND:
        out->font = TITLE;
        out->color = NAVY;
        snprintf(t, n, "Round %d", e->amount);
        break;
    case EV_MOVE_USED:
        snprintf(t, n, "  %s used %s.", actor, move_name(e->moveId));
        break;
    case EV_MISS:
        out->color = SLATE;
        snprintf(t, n, "  %s missed.", actor);
        break;
    case EV_DODGE:
        out->color = SLATE;
        snprintf(t, n, "  %s dodged.", target);
        break;
    case EV_HIT:
        snprintf(t, n, "  %s takes %d.", target, e->amount);
        break;
    case EV_CRIT:
        out->color = RED;
        snprintf(t, n, "  CRIT! %s takes %d.", target, e->amount);
        break;
    case EV_BURN_APPLIED:
        out->color = ORANGE;
        snprintf(t, n, "  %s is burning (%d).", target, e->amount);
        break;
    case EV_BURN_TICK:
        out->color = ORANGE;
        snprintf(t, n, "  %s burns for %d.", target, e->amount);
        break;
    case EV_STUNNED:
        out->color = VIOLET;
        snprintf(t, n, "  %s is stunned.", target);
        break;
    case EV_STUN_SKIP:
        out->color = VIOLET;
        snprintf(t, n, "  %s is stunned and loses the turn.", actor);
        break;
    case EV_LIFESTEAL:
        out->color = GREEN;
        snprintf(t, n, "  %s drains %d HP.", actor, e->amount);
        break;
    case EV_REST:
        out->color = GREEN;
        snprintf(t, n, "  %s rests: +%d HP.", actor, e->amount);
        break;
    case EV_LEVEL_UP:
        out->color = DARK_GOLD;
        snprintf(t, n, "  %s reached level %d!", actor, e->moveId);
        break;
    case EV_SKILL_LEARNED:
        out->color = ROYAL;
        snprintf(t, n, "  %s learned %s.", actor, move_name(e->moveId));
        break;
    case EV_GEAR_EQUIPPED:
        out->color = ROYAL;
        snprintf(t, n, "  %s equipped %s.", actor, gearNameOrDash(e->moveId));
        break;
    case EV_NUKE:
        out->color = CRIMSON;
        snprintf(t, n, "  A nuke drops on the arena!");
        break;
    case EV_FAINT:
        out->color = CRIMSON;
        snprintf(t, n, "  %s faints.", target);
        break;
    default: // EV_XP: every round gives some; the summary line adds it up
        return 0;
    }
    return 1;
}
int log_build(BattleLog *log, const EventQueue *q, const Mage *m, const Warrior *w)
{
    log->count = 0;
    for (size_t i = 0; i < q->count; i++)
    {
        LogLine line;
        if (!log_line_for_event(&q->items[i], m, w, &line))
            continue;
        if (log->count == log->capacity)
        {
            int capacity = log->capacity ? log->capacity * 2 : 64;
            LogLine *bigger = realloc(log->lines, (size_t)capacity * sizeof *bigger);
            if (bigger == NULL)
                return -1;
            log->lines = bigger;
            log->capacity = capacity;
        }
        log->lines[log->count++] = line;
    }
    return log->count;
}
void log_free(BattleLog *log)
{
    free(log->lines);
    *log = (BattleLog){0};
}
