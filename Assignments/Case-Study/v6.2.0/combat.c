#include "events.h"
// Arena Battle: combat mechanics (issue #2)
//
// Accuracy, dodge, crits, death, stalemates (the tea party), nuke() and the
// growable round log. battle.c calls these every round; tests/test_combat.c
// checks each one.

#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#include "combat.h"
#include "turn.h"

// Keeps value inside [low, high].
static double clamp(double value, double low, double high)
{
    if (value < low)
    {
        return low;
    }
    if (value > high)
    {
        return high;
    }
    return value;
}

// Damage after a crit: damage * (1 + bonus%). Done in double, truncated to int.
static int critHit(int damage, double critDamage)
{
    return (int)(damage * (1.0 + critDamage / 100.0));
}

// The most a hit can do: the crit value if crits are possible, else the base.
static int biggestHit(int damage, double critChance, double critDamage)
{
    return critChance > 0.0 ? critHit(damage, critDamage) : damage;
}

/**
 * @brief accuracy = 0.70 + weight / 300.0, kept between 0.0 and 1.0.
 *        Mage (60) -> 0.90, Warrior (90) -> 1.00.
 */
void setAccuracy(double *accuracy, int weight)
{
    // weight / 300.0, not / 300: integer division would give 0 below 300
    *accuracy = clamp(0.70 + weight / 300.0, 0.0, 1.0);
}

/**
 * @brief dodgeChance = (100 - weight) / 200.0, kept between 0.0 and 0.5.
 *        Mage (60) -> 0.20, Warrior (90) -> 0.05.
 */
void setDodgeChance(double *dodgeChance, int weight)
{
    *dodgeChance = clamp((100 - weight) / 200.0, 0.0, 0.5);
}

/**
 * @brief Sets the crit chance, kept between 0.0 and 1.0.
 */
void setCritChance(double *critChance, double chance)
{
    *critChance = clamp(chance, 0.0, 1.0);
}

/**
 * @brief Sets the crit bonus in percent; never below 0.
 */
void setCritDamage(double *critDamage, double percent)
{
    *critDamage = percent < 0.0 ? 0.0 : percent;
}

/** See combat.h for the full contract. */
int attackCrit(int damage, double hitChance, double critChance, double critDamage,
               double hitRoll, double critRoll)
{
    // Rolls come in as parameters so tests can pick them; battle.c passes randomRoll().
    if (hitRoll >= hitChance)
    {
        return MISSED; // a miss can't crit
    }
    if (critRoll < critChance)
    {
        return critHit(damage, critDamage);
    }
    return damage;
}

/**
 * @brief A fighter is out once health is at or below RESIGN_HEALTH.
 * @return 1 if out, 0 if still fighting.
 */
int dead(int health)
{
    return health <= RESIGN_HEALTH;
}

/**
 * @brief Stalemate: NEITHER fighter can hurt the other any more, so the
 *        fight would never end. Then they sit down for tea.
 *
 *  The mage can't hurt the warrior if it can't afford any move, or if
 *  even a crit of its strongest affordable move is <= the warrior's
 *  defence. The warrior can't hurt the mage if even a crit of its
 *  strongest move (stamina refills, so any known move) is <= the mage's
 *  defence. A crit only counts if critChance > 0.
 *
 * @return 1 if neither can hurt the other, else 0.
 */
int isStalemate(Mage *m, Warrior *w)
{
    // Mana never comes back, so the mage only counts moves it can pay for now.
    int mageMove = aiMoveFor(CLASS_MAGE, m, w);
    int mageBlocked = mageMove == NO_MOVE ||
                      biggestHit(moveDamage(mageMove, m->spellPower),
                                 m->critChance, m->critDamage) <= w->defence;

    // Stamina refills, so every move the warrior knows counts.
    int moves[MAX_KNOWN_MOVES];
    int count = knownMoves(CLASS_WARRIOR, w->moves, w->moveCount, moves);
    int warriorBest = aiChooseMove(moves, count, w->maxStamina, w->attack);
    int warriorBlocked = biggestHit(moveDamage(warriorBest, w->attack),
                                    w->critChance, w->critDamage) <= m->defence;

    return mageBlocked && warriorBlocked; // one side blocked: the other still wins
}

/**
 * @brief Tea party: the player is one fighter ('M' or 'W', either case)
 *        and picks a cup from 1 to TEA_CUPS. If it's the poisoned cup the
 *        player dies; otherwise the OTHER fighter drank the poison.
 * @return 'M' or 'W': who survives.
 */
char teaPartyWinner(char playerSide, int chosenCup, int poisonedCup)
{
    char player = (char)toupper((unsigned char)playerSide);
    char other = (player == 'M') ? 'W' : 'M';

    return (chosenCup == poisonedCup) ? other : player;
}

/**
 * @brief Deals NUKE_DAMAGE to both fighters. Nobody wins: battleWinner()
 *        calls it a draw when both are dead.
 */
void nuke(Mage *m, Warrior *w)
{
    // Defence is subtracted first, but 9999999 is far beyond any defence,
    events_emit((BattleEvent){EV_NUKE,0,0,0,NO_MOVE});
    // and TakeDamage caps the damage at current health, so both end at 0.
    mageTakeDamage(&m->mHealth, m->defence, NUKE_DAMAGE);
    warriorTakeDamage(&w->wHealth, w->defence, NUKE_DAMAGE);
    if(dead(m->mHealth))events_emit((BattleEvent){EV_FAINT,0,'M',0,NO_MOVE});
    if(dead(w->wHealth))events_emit((BattleEvent){EV_FAINT,0,'W',0,NO_MOVE});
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
    int oldCapacity = *capacity;
    int newCapacity = (oldCapacity == 0) ? MAX_ROUNDS : oldCapacity * 2;

    // Keep realloc's result in a new pointer: on failure it returns NULL and
    // the old block is still ours (and still the caller's to free).
    BattleRound *bigger = realloc(logs, (size_t)newCapacity * sizeof(BattleRound));
    if (bigger == NULL)
    {
        return NULL;
    }

    // realloc doesn't zero the new part; totalOf adds every slot.
    memset(bigger + oldCapacity, 0, (size_t)(newCapacity - oldCapacity) * sizeof(BattleRound));
    *capacity = newCapacity;
    return bigger;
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
