// Arena Battle: combat mechanics (issue #2)
//
// YOUR TURN: every function marked TODO is a stub that compiles but returns
// a placeholder. `make test` runs tests/test_combat.c, which fails until each
// one follows its rules below. Work top to bottom; each one is a few lines.
//
// The game already calls these (battle.c), so once the tests pass the game
// plays with misses, crits, no-draw fights and the tea party.

#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#include "combat.h"

/**
 * @brief accuracy = 0.70 + weight / 300.0, kept between 0.0 and 1.0.
 *        Mage (60) -> 0.90, Warrior (90) -> 1.00.
 */
void setAccuracy(double *accuracy, int weight)
{
    // TODO
    // - Why does `weight / 300` (no .0) give 0 for every weight under 300?
    // - "kept between 0.0 and 1.0": what should weight 150 give?
    (void)accuracy;
    (void)weight;
}

/**
 * @brief dodgeChance = (100 - weight) / 200.0, kept between 0.0 and 0.5.
 *        Mage (60) -> 0.20, Warrior (90) -> 0.05.
 */
void setDodgeChance(double *dodgeChance, int weight)
{
    // TODO: same shape as setAccuracy. What does weight 120 give before clamping?
    (void)dodgeChance;
    (void)weight;
}

/**
 * @brief Sets the crit chance, kept between 0.0 and 1.0.
 */
void setCritChance(double *critChance, double chance)
{
    // TODO: you're writing through a pointer. Which do you assign to: critChance or *critChance?
    (void)critChance;
    (void)chance;
}

/**
 * @brief Sets the crit bonus in percent; never below 0.
 */
void setCritDamage(double *critDamage, double percent)
{
    // TODO
    (void)critDamage;
    (void)percent;
}

/** See combat.h for the full contract. */
int attackCrit(int damage, double hitChance, double critChance, double critDamage,
               double hitRoll, double critRoll)
{
    // TODO
    // 1. Miss first: if the hit doesn't land, the crit roll doesn't matter.
    // 2. Crit damage is damage * (1 + critDamage / 100). Work in double,
    //    then convert to int at the end. Crit of 15 at +100%: 30.
    // 3. Why do the rolls come in as parameters instead of calling
    //    randomRoll() in here? (Look at how tests/test_combat.c calls this.)
    (void)damage;
    (void)hitChance;
    (void)critChance;
    (void)critDamage;
    (void)hitRoll;
    (void)critRoll;
    return 0;
}

/**
 * @brief A fighter is out once health is at or below RESIGN_HEALTH.
 * @return 1 if out, 0 if still fighting.
 */
int dead(int health)
{
    // TODO: one line. battleWinner() and the round loop in battle.c call this,
    // so the "< vs <=" disagreement from before can't come back.
    (void)health;
    return 0;
}

/**
 * @brief Stalemate: NEITHER fighter can hurt the other any more, so the
 *        fight would never end. Then they sit down for tea.
 *
 *  The mage can't hurt the warrior if they're out of mana (less than
 *  SPELL_COST), or if even a crit spell is <= the warrior's defence.
 *  The warrior can't hurt the mage if even a crit attack is <= the
 *  mage's defence. A crit only counts if critChance > 0.
 *
 * @return 1 if neither can hurt the other, else 0.
 */
int isStalemate(Mage *m, Warrior *w)
{
    // TODO
    // - A small helper for "biggest possible hit" saves writing the crit math twice.
    // - Only one side blocked is NOT a stalemate: the other side still wins.
    (void)m;
    (void)w;
    return 0;
}

/**
 * @brief Tea party: the player is one fighter ('M' or 'W', either case)
 *        and picks a cup from 1 to TEA_CUPS. If it's the poisoned cup the
 *        player dies; otherwise the OTHER fighter drank the poison.
 * @return 'M' or 'W': who survives.
 */
char teaPartyWinner(char playerSide, int chosenCup, int poisonedCup)
{
    // TODO: man 3 toupper. Write it so 'm' and 'M' both work.
    (void)playerSide;
    (void)chosenCup;
    (void)poisonedCup;
    return 0;
}

/**
 * @brief Deals NUKE_DAMAGE to both fighters. Nobody wins: battleWinner()
 *        calls it a draw when both are dead.
 */
void nuke(Mage *m, Warrior *w)
{
    // TODO: reuse mageTakeDamage / warriorTakeDamage (battle.c) instead of
    // setting health directly. What does defence do against 9999999?
    (void)m;
    (void)w;
}

/**
 * @brief Doubles the round log (fights have no round limit any more).
 * @param logs     Current array (may be NULL with *capacity == 0).
 * @param capacity In: current size. Out: new size, only if it worked.
 * @return The new array, or NULL if out of memory (the old one is still valid).
 *         New slots must be zeroed: totalOf adds them up.
 */
BattleRound *growLogs(BattleRound *logs, int *capacity)
{
    // TODO: man 3 realloc
    // - What size do you grow to when *capacity is 0? (MAX_ROUNDS is a good start.)
    // - Why is `logs = realloc(logs, ...)` a memory leak when realloc fails?
    // - realloc doesn't zero the new part. man 3 memset, and work out the
    //   address of the first new slot.
    (void)logs;
    (void)capacity;
    return NULL;
}

// ---------- Already written ----------

/**
 * @brief A random number in [0, 1). main() seeds rand() once with srand():
 *        from the clock normally, or from $ARENA_SEED to replay a fight.
 */
double randomRoll(void)
{
    return rand() / ((double)RAND_MAX + 1.0);
}
