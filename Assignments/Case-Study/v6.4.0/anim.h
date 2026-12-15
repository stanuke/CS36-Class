// Arena Battle: per-fighter animation player (plan 2.1)
// anim.h: picks which clip a fighter shows and which frame of it, from the
// 60 Hz logic tick alone, so the same tick always draws the same pose.

#ifndef ANIM_H
#define ANIM_H

#include "sprite4b.h"

typedef enum
{
    ANIM_IDLE,
    ANIM_ATTACK,
    ANIM_HIT,
    ANIM_FAINT,
    ANIM_VICTORY,
    ANIM_STATES
} AnimState;

// Clip names in anim.txt, one per state ("idle", "attack", ...).
extern const char *const anim_names[ANIM_STATES];

// A fighter's state machine: which clip and the tick it started on.
typedef struct
{
    AnimState state;
    int start;
} Animator;

// Pixel nudge the procedural motion adds on top of the frame art.
typedef struct
{
    int dx, dy;
} Pose;

/** @brief Ticks a clip takes to play through once (frames x ticks_per_frame). */
int clip_length(const Clip *c);

/**
 * @brief Frame index `elapsed` ticks into the clip. LOOP wraps, HOLD stays
 *        on the last frame, ONCE returns -1 once it has played through.
 */
int clip_frame(const Clip *c, int elapsed);

/** @brief The clip called name, or NULL if the manifest has none. */
const Clip *manifest_clip(const Manifest *m, const char *name);

/** @brief The built-in manifest (plan 4.3) for fighters without an anim.txt. */
void anim_default(Manifest *m);

/** @brief Starts state at tick (replays it if it is already running). */
void anim_play(Animator *a, AnimState state, int tick);

/**
 * @brief Runs the state machine to tick: a finished ONCE clip (attack, hit)
 *        falls back to idle. Faint holds, idle and victory loop.
 * @return The frame index to draw now.
 */
int anim_update(Animator *a, const Manifest *m, int tick);

/**
 * @brief Procedural motion for the state at tick, so fighters move even with
 *        only idle_0 drawn: the idle bob (phase-offset per fighter), a lunge
 *        toward the foe on attack, a lean away on hit, a sink on faint and a
 *        hop on victory. facing is +1 if the foe is to the right, -1 if left.
 */
Pose anim_pose(const Animator *a, const Manifest *m, int tick, int phase, int facing);

#endif // ANIM_H
