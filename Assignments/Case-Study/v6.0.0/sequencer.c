#include "sequencer.h"
#include "stage.h"

// Beat lengths in 60 Hz ticks at 1x.
enum
{
    ATTACK_TICKS = 20,  // the attack clip
    CAST_TICKS = 10,    // wind-up before a spell leaves the hand
    FLIGHT_TICKS = 18,  // projectile travel
    MELEE_TICKS = 12,   // a melee lunge reaches the target
    IMPACT_TICKS = 12,  // flash, flinch, shake
    NUMBER_TICKS = 48,  // floating number rise and fade
    DRAIN_TICKS = 24,   // bar slides to its new value
    BEAT_TICKS = 24,    // gap before the next event
    STATUS_TICKS = 18,
    FAINT_TICKS = 36,
    NUKE_TICKS = 48,
    TAIL_TICKS = 12
};

static void cue(Timeline *t, CueKind kind, int start, int length, BattleEvent ev)
{
    if (t->count < MAX_CUES)
        t->cues[t->count++] = (Cue){kind, start, length, ev};
    if (start + length > t->length)
        t->length = start + length;
}

void timeline_build(Timeline *t, const BattleEvent *events, size_t count, const Meters from[2])
{
    *t = (Timeline){.from = {from[0], from[1]}};
    int at = 0;
    for (size_t i = 0; i < count; i++)
    {
        BattleEvent e = events[i];
        switch (e.type)
        {
        case EV_MOVE_USED:
            // Attacker animates and pays; a spell then flies, a blade just lunges.
            cue(t, CUE_MESSAGE, at, 0, e);
            cue(t, CUE_ATTACK, at, ATTACK_TICKS, e);
            cue(t, CUE_DRAIN, at, DRAIN_TICKS, e);
            if (e.actor == 'M')
            {
                cue(t, CUE_PROJECTILE, at + CAST_TICKS, FLIGHT_TICKS, e);
                at += CAST_TICKS + FLIGHT_TICKS;
            }
            else
                at += MELEE_TICKS;
            break;
        case EV_HIT:
        case EV_CRIT:
        case EV_BURN_TICK:
            cue(t, CUE_IMPACT, at, IMPACT_TICKS, e);
            cue(t, CUE_NUMBER, at, NUMBER_TICKS, e);
            cue(t, CUE_DRAIN, at, DRAIN_TICKS, e);
            cue(t, CUE_MESSAGE, at, 0, e);
            at += BEAT_TICKS;
            break;
        case EV_MISS:
        case EV_DODGE:
            cue(t, CUE_NUMBER, at, NUMBER_TICKS, e);
            cue(t, CUE_MESSAGE, at, 0, e);
            at += BEAT_TICKS;
            break;
        case EV_LIFESTEAL:
        case EV_REST:
            if (e.type == EV_LIFESTEAL)
                cue(t, CUE_STATUS, at, NUMBER_TICKS, e);
            cue(t, CUE_NUMBER, at, NUMBER_TICKS, e);
            cue(t, CUE_DRAIN, at, DRAIN_TICKS, e);
            cue(t, CUE_MESSAGE, at, 0, e);
            at += BEAT_TICKS;
            break;
        case EV_BURN_APPLIED:
        case EV_STUNNED:
        case EV_STUN_SKIP:
            cue(t, CUE_STATUS, at, STATUS_TICKS, e);
            cue(t, CUE_MESSAGE, at, 0, e);
            at += e.type == EV_STUN_SKIP ? BEAT_TICKS : STATUS_TICKS;
            break;
        case EV_NUKE:
            cue(t, CUE_IMPACT, at, NUKE_TICKS, e);
            cue(t, CUE_MESSAGE, at, 0, e);
            at += NUKE_TICKS;
            break;
        case EV_FAINT:
            cue(t, CUE_FAINT, at, FAINT_TICKS, e);
            cue(t, CUE_MESSAGE, at, 0, e);
            at += FAINT_TICKS;
            break;
        case EV_XP:
            break; // the summary adds these up; no beat of its own
        default:   // round header, level up, AI skill and gear picks
            cue(t, CUE_MESSAGE, at, 0, e);
            at += e.type == EV_ROUND ? 0 : BEAT_TICKS;
            break;
        }
    }
    if (t->count && at + TAIL_TICKS > t->length)
        t->length = at + TAIL_TICKS; // let the last number settle
}

int timeline_busy(const Timeline *t) { return t->clock < t->length; }

void timeline_advance(Timeline *t, int speed)
{
    t->clock += speed;
    if (t->clock > t->length)
        t->clock = t->length;
}

const Cue *timeline_next(Timeline *t)
{
    if (t->fired < t->count && t->cues[t->fired].start <= t->clock)
        return &t->cues[t->fired++];
    return NULL;
}

void timeline_skip(Timeline *t) { t->clock = t->length; }

Meters timeline_meters(const Timeline *t, int fighter)
{
    Meters m = t->from[fighter];
    for (int i = 0; i < t->count && t->cues[i].start <= t->clock; i++)
    {
        const Cue *c = &t->cues[i];
        if (c->kind != CUE_DRAIN)
            continue;
        const BattleEvent *e = &c->ev;
        if (e->type == EV_MOVE_USED && stage_slot(e->actor) == fighter)
            m.resource -= e->amount;
        else if ((e->type == EV_LIFESTEAL || e->type == EV_REST) && stage_slot(e->actor) == fighter)
            m.hp += e->amount;
        else if (e->type != EV_MOVE_USED && e->type != EV_LIFESTEAL && e->type != EV_REST &&
                 stage_slot(e->target) == fighter)
            m.hp -= e->amount;
    }
    if (m.hp < 0)
        m.hp = 0;
    if (m.resource < 0)
        m.resource = 0;
    m.lag = m.hp;
    return m;
}

const BattleEvent *timeline_message(const Timeline *t, int back)
{
    for (int i = t->count - 1; i >= 0; i--)
        if (t->cues[i].kind == CUE_MESSAGE && t->cues[i].start <= t->clock && back-- == 0)
            return &t->cues[i].ev;
    return NULL;
}
