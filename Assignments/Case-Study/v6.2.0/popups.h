// Arena Battle: floating combat numbers (plan 2.3)
// popups.h: -24, CRIT!, MISS, DODGE and +12 rise over a fighter and fade
// out with the dither while their number cue plays.

#ifndef POPUPS_H
#define POPUPS_H

#include "gfx.h"
#include "sequencer.h"

/**
 * @brief The popup for an event: its text ("-24", "MISS", "+12"), colour,
 *        the label above it ("CRIT!" or "") and the fighter it floats over
 *        (0 mage, 1 warrior).
 * @return 1 if the event has a popup, 0 if not.
 */
int popup_text(const BattleEvent *e, char *text, size_t size, int *color, const char **label,
               int *fighter);

/** @brief Pixels a popup has risen and its dither level (0-8) `elapsed` ticks in. */
void popup_motion(int elapsed, int length, int *rise, int *level);

/** @brief Draws every number cue running on t's clock over the stage. */
void popups_draw(Framebuffer *fb, const Timeline *t, char side);

#endif // POPUPS_H
