// Arena Battle: combat mechanics (issue #2)
// combat.h: tuning constants and prototypes for accuracy, dodge, crits,
//           death, stalemates (the tea party) and nuke().

#ifndef COMBAT_H
#define COMBAT_H

#include "battle.h"

//---------- Tuning constants ----------
// Weight is fixed per class: the mage is light, the warrior is heavy.
#define MAGE_WEIGHT 60
#define WARRIOR_WEIGHT 90

#define BASE_CRIT_CHANCE 0.05   // 5% of hits are crits
#define BASE_CRIT_DAMAGE 100.0  // a crit adds +100%, i.e. 2x damage

// attackCrit() returns this when the attack misses (0 would mean "hit for 0")
#define MISSED -1

#define NUKE_DAMAGE 9999999
#define NUKE_CHANCE 0.001       // per round
#define TEA_CUPS 3

//---------- Character setup (pointer = the stat to set) ----------
// Lighter fighters are less accurate but dodge more (see combat.c for formulas).
void setAccuracy(double *accuracy, int weight);
void setDodgeChance(double *dodgeChance, int weight);
// Crit chance is clamped to [0, 1]; crit bonus (percent) is never below 0.
void setCritChance(double *critChance, double chance);
void setCritDamage(double *critDamage, double percent);

//---------- One attack ----------
/**
 * @brief Decides whether an attack lands and whether it crits.
 * @param damage     Damage before defence (spell power or attack).
 * @param hitChance  Attacker's accuracy minus defender's dodge chance.
 * @param critChance 0.0 to 1.0.
 * @param critDamage Extra damage on a crit, in percent (100 = +100%).
 * @param hitRoll    Random number in [0, 1): the hit lands if hitRoll < hitChance.
 * @param critRoll   Random number in [0, 1): it crits if critRoll < critChance.
 * @return MISSED, the normal damage, or the crit damage.
 */
int attackCrit(int damage, double hitChance, double critChance, double critDamage,
               double hitRoll, double critRoll);

//---------- Ending a fight ----------
// 1 if health is at or below RESIGN_HEALTH (the fighter is out), else 0.
int dead(int health);
// 1 if neither fighter can hurt the other any more (time for the tea party).
int isStalemate(Mage *m, Warrior *w);
// Who survives the tea party ('M' or 'W'): the player dies if they pick the poisoned cup.
char teaPartyWinner(char playerSide, int chosenCup, int poisonedCup);
// Deals NUKE_DAMAGE to both fighters, leaving both at 0 health (a draw).
void nuke(Mage *m, Warrior *w);

//---------- Round log that grows when a fight runs long ----------
// Doubles the log (zeroing new slots); returns NULL on OOM, leaving logs valid.
BattleRound *growLogs(BattleRound *logs, int *capacity);

//---------- Randomness (already written) ----------
// Random number in [0, 1) from rand(); main() seeds it (ARENA_SEED or the clock).
double randomRoll(void);

#endif // COMBAT_H
