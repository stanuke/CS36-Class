// Arena Battle: the window's battle log (plan 3.2)
// battle_log.h: turns battle events into coloured sentences, one per event,
// for the log page after the banner and for the pause menu's Battle log.

#ifndef BATTLE_LOG_H
#define BATTLE_LOG_H

#include "battle.h"
#include "events.h"
#include "ui.h"

typedef struct
{
    LogLine *lines;
    int count, capacity;
} BattleLog;

/**
 * @brief The sentence for one event: "Round 2" headers in the title font,
 *        then indented body lines ("  Merlin used Fireball."). Crits are
 *        red, heals green, burns orange.
 * @return 1 if the event has a line, 0 if it is left out (XP ticks).
 */
int log_line_for_event(const BattleEvent *e, const Mage *m, const Warrior *w, LogLine *out);

/**
 * @brief Rebuilds log from every event in q, growing its array by doubling
 *        (like growLogs). Lines already there are replaced.
 * @return The number of lines, or -1 if memory ran out (the lines made so far stay).
 */
int log_build(BattleLog *log, const EventQueue *q, const Mage *m, const Warrior *w);
void log_free(BattleLog *log);

#endif // BATTLE_LOG_H
