#include "anim.h"
#include "scene.h"
#include <string.h>

const char *const anim_names[ANIM_STATES] = {"idle", "attack", "hit", "faint", "victory"};

int clip_length(const Clip *c) { return c->count * c->ticks; }

int clip_frame(const Clip *c, int elapsed)
{
    int f = elapsed < 0 ? 0 : elapsed / c->ticks;
    if (c->mode == LOOP)
        return f % c->count;
    if (f < c->count)
        return f;
    return c->mode == HOLD ? c->count - 1 : -1;
}

const Clip *manifest_clip(const Manifest *m, const char *name)
{
    for (int i = 0; m && i < m->count; i++)
        if (!strcmp(m->clips[i].name, name))
            return &m->clips[i];
    return NULL;
}

void anim_default(Manifest *m)
{
    static const Clip clips[ANIM_STATES] = {{"idle", 4, 10, LOOP},
                                            {"attack", 4, 5, ONCE},
                                            {"hit", 2, 6, ONCE},
                                            {"faint", 3, 8, HOLD},
                                            {"victory", 2, 12, LOOP}};
    m->count = ANIM_STATES;
    memcpy(m->clips, clips, sizeof clips);
}

// The fighter's own clip, or the built-in one when its anim.txt leaves it out.
static const Clip *clip_for(const Manifest *m, AnimState state)
{
    static Manifest builtin;
    if (!builtin.count)
        anim_default(&builtin);
    const Clip *c = manifest_clip(m, anim_names[state]);
    return c ? c : manifest_clip(&builtin, anim_names[state]);
}

void anim_play(Animator *a, AnimState state, int tick)
{
    a->state = state;
    a->start = tick;
}

int anim_update(Animator *a, const Manifest *m, int tick)
{
    const Clip *c = clip_for(m, a->state);
    int frame = clip_frame(c, tick - a->start);
    if (frame >= 0)
        return frame;
    // A one-shot (attack, hit) is over: back to the idle loop.
    a->start += clip_length(c);
    a->state = ANIM_IDLE;
    return clip_frame(clip_for(m, ANIM_IDLE), tick - a->start);
}

// 0 at both ends of the clip, 8 in the middle: the shape of a lunge.
static int arc(int elapsed, int length)
{
    if (elapsed < 0 || elapsed >= length)
        return 0;
    int half = length / 2 ? length / 2 : 1;
    return 8 * (elapsed < half ? elapsed : length - elapsed) / half;
}

Pose anim_pose(const Animator *a, const Manifest *m, int tick, int phase, int facing)
{
    const Clip *c = clip_for(m, a->state);
    int e = tick - a->start, length = clip_length(c);
    switch (a->state)
    {
    case ANIM_ATTACK:
        // Anticipation (pull back), then the lunge toward the foe and back.
        if (e < length / 4)
            return (Pose){-facing * 2, 0};
        return (Pose){facing * arc(e - length / 4, length - length / 4) * 3 / 2,
                      -arc(e - length / 4, length - length / 4) / 2};
    case ANIM_HIT:
        return (Pose){-facing * (e < length ? (length - e) * 6 / length : 0), 0};
    case ANIM_FAINT:
        return (Pose){0, (e < length ? e : length) * 16 / length};
    case ANIM_VICTORY:
        return (Pose){0, 3 * scene_bob_offset(tick / 6, phase)};
    default:
        // The idle bob: 3px of travel, out of step between the two fighters.
        return (Pose){0, scene_bob_offset(tick / 8, phase)};
    }
}
