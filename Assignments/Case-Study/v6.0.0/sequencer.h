// Arena Battle: battle sequencer (plan 2.2)
// sequencer.h: the game resolves a round in one step; the sequencer then
// replays that round's events as a timeline of cues (attacker animation,
// projectile, impact, number, HP drain, message) for the window to show.
// It never rolls dice, so the fight is the same with or without it.

#ifndef SEQUENCER_H
#define SEQUENCER_H

#include "events.h"
#include "hud.h"

typedef enum
{
    CUE_ATTACK,     // attacker's attack animation
    CUE_PROJECTILE, // a spell flies from the attacker to the target
    CUE_IMPACT,     // the hit lands: target flinches
    CUE_NUMBER,     // floating -24 / CRIT! / MISS / DODGE / +12
    CUE_DRAIN,      // a bar moves by amount (HP, or the resource for EV_MOVE_USED)
    CUE_MESSAGE,    // the event's log line in the message box
    CUE_STATUS,     // burn, stun or lifesteal starts showing
    CUE_FAINT       // the target falls
} CueKind;

typedef struct
{
    CueKind kind;
    int start, length; // in 60 Hz ticks at 1x speed
    BattleEvent ev;
} Cue;

enum
{
    MAX_CUES = 160,
    SPEEDS = 2 // 1x and 2x
};

typedef struct
{
    Cue cues[MAX_CUES];
    int count;
    int length; // ticks until the last cue is over
    int clock;  // ticks played so far
    int fired;  // cues already started (their start <= clock)
    Meters from[2]; // HP and resource of mage (0) and warrior (1) before the round
} Timeline;

/**
 * @brief Turns a round's events into cues, in event order, starting at
 *        clock 0. from[] is what the bars showed before the round.
 */
void timeline_build(Timeline *t, const BattleEvent *events, size_t count, const Meters from[2]);

/** @brief 1 while cues are still playing (input waits). */
int timeline_busy(const Timeline *t);

/** @brief Moves the clock on by speed ticks (1 at 1x, 2 at 2x), up to the end. */
void timeline_advance(Timeline *t, int speed);

/** @brief The next cue that has started but not fired yet, or NULL. Call until NULL. */
const Cue *timeline_next(Timeline *t);

/** @brief Jumps to the end (SPACE/ENTER); the cues it passed still come out of
 *         timeline_next so the caller can settle them (the loser still falls). */
void timeline_skip(Timeline *t);

/**
 * @brief The bars for fighter 0 (mage) or 1 (warrior) at the current clock:
 *        from[] plus every drain cue that has started.
 */
Meters timeline_meters(const Timeline *t, int fighter);

/** @brief The event of the newest message cue that has started (back = 0), the
 *         one before it (back = 1) and so on, or NULL. */
const BattleEvent *timeline_message(const Timeline *t, int back);

#endif // SEQUENCER_H
