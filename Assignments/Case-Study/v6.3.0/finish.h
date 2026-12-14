// Arena Battle: after the fight (report, saving, XP, bonus tally)
// finish.h: what main() did after every battle, in one place, so the
// window's end screen (plan 4.5) and the terminal run exactly the same steps.

#ifndef FINISH_H
#define FINISH_H

#include "battle.h"

typedef struct
{
    char winner; // 'M', 'W' or 0 for a draw
    int bonus;   // bonus points this battle gave the winner
    int tally;   // the winner's running tally from results.csv, this battle included
} BattleResult;

/**
 * @brief Prints the battle report, appends results.csv and rounds.csv,
 *        awards the win XP, prints the XP bars, saves profiles.csv and
 *        prints the winner's bonus tally (files in the current directory).
 * @param out Filled with the winner, bonus and tally if not NULL.
 */
void finishBattle(BattleRound *logs, Mage *m, Warrior *w, int roundNum, BattleResult *out);

#endif // FINISH_H
