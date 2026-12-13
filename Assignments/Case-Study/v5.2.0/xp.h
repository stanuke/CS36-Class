// Arena Battle: XP, levels and the XP bar (issue #33)

#ifndef XP_H
#define XP_H

#include <stddef.h>

#include "battle.h"

// XP needed to go from level n to n + 1 is XP_PER_LEVEL * n (100, 200, ...)
#define XP_PER_LEVEL 100
// A win is worth WIN_XP_PER_LEVEL * the winner's level on top of damage dealt
#define WIN_XP_PER_LEVEL 25
// Slots in the ASCII XP bar
#define XP_BAR_WIDTH 10

// What one level adds to each class's base stats
#define MAGE_LEVEL_HP 10
#define MAGE_LEVEL_MANA 10
#define MAGE_LEVEL_POWER 2
#define WARRIOR_LEVEL_HP 12
#define WARRIOR_LEVEL_ATTACK 2
#define LEVEL_DEFENCE 1

//---------- Pure rules (no printing) ----------
// XP needed to leave this level (levels below 1 count as 1).
int xpForNextLevel(int level);
// The winner's bonus: WIN_XP_PER_LEVEL * level.
int winBonusXp(int level);
/**
 * @brief Adds gained XP; every time *xp reaches xpForNextLevel(*level),
 *        that much is spent and *level goes up, so one big gain can jump
 *        several levels. Negative gains are ignored.
 * @return How many levels were gained.
 */
int addXp(int *level, int *xp, int gained);
/**
 * @brief Writes "Lv 3 [#######---] 140/300 XP" into out (at most size bytes).
 *        Filled slots round down; the bar is never over-full.
 */
void xpBar(char *out, size_t size, int level, int xp);

//---------- Applying it to fighters ----------
// Raises the fighter's stats (health, max health, power, defence) by levels.
void levelUpMage(Mage *m, int levels);
void levelUpWarrior(Warrior *w, int levels);
// Gives XP, says so and announces (and applies) any level up.
void gainMageXp(Mage *m, int gained);
void gainWarriorXp(Warrior *w, int gained);
// End of round: each side gets XP equal to the damage it dealt this round.
void awardRoundXp(Mage *m, Warrior *w, const BattleRound *round);
// End of battle: the winner (if any) gets winBonusXp(level).
void awardWinXp(Mage *m, Warrior *w);
// Prints both fighters' XP bars.
void printXpBars(const Mage *m, const Warrior *w);

#endif // XP_H
