// Arena Battle: the rest stop every few rounds (issue #34)
// rest.h: rest to heal, or take a quick side battle against a monster for XP.

#ifndef REST_H
#define REST_H

#include "battle.h"

#define REST_EVERY 5           // a rest stop after rounds 5, 10, 15, ...
#define REST_HEAL_PCT 30       // a rest heals 30% of max health
#define AI_REST_BELOW_PCT 40   // the AI rests when its health is under 40%
#define SIDE_XP_PER_LEVEL 50   // winning a side battle: 50 x level XP
#define RETREAT_PCT 25         // a fighter retreats (loses) below 25% health
#define MONSTER_ACCURACY 0.80
#define MONSTER_DODGE 0.10
#define MAX_SIDE_EXCHANGES 20  // a side battle never runs longer than this

#define REST_CHOICE_REST 1
#define REST_CHOICE_SIDE 2

typedef struct
{
    const char *name;
    const char *art[3]; // a tiny ASCII picture, 3 lines
    int level;
    int health;
    int attack;
    int defence;
} Monster;

// What one rest stop did, for the window to play back (plan 4.4). Text mode
// never sets a trace, so nothing changes there.
enum
{
    REST_TRACE_HITS = MAX_SIDE_EXCHANGES * 2
};
typedef struct
{
    int byMonster; // 0: the fighter swung, 1: the monster did
    int missed;    // 1: no damage
    int crit;      // 1: a critical hit
    int amount;    // health it took off (after defence)
} SideHit;
typedef struct
{
    char cls;   // who stopped: CLASS_MAGE or CLASS_WARRIOR
    int choice; // REST_CHOICE_REST or REST_CHOICE_SIDE
    int healthBefore, healthAfter, maxHealth;
    Monster mon;   // the side battle's monster (choice SIDE)
    int won, xp;   // side battle result and the XP it gave
    int hitCount;  // swings in order
    SideHit hits[REST_TRACE_HITS];
} RestTrace;
// Records the next doRestStop() calls into t (NULL: stop recording).
void rest_set_trace(RestTrace *t);

//---------- Rules (no printing) ----------
// 1 if a rest stop comes after this round number (1-based).
int isRestStop(int roundsPlayed);
// Health after a rest: + REST_HEAL_PCT% of maxHealth, never above it.
int restHeal(int health, int maxHealth);
// The AI's choice: REST_CHOICE_REST under AI_REST_BELOW_PCT% health, else side battle.
int aiRestChoice(int health, int maxHealth);
// XP for winning a side battle at this level.
int sideBattleXp(int level);
// A monster scaled to level (levels below 1 count as 1): more HP and attack each level.
Monster monsterForLevel(int level);

/**
 * @brief Fights the monster with fixed rolls (two per hit: hit then crit),
 *        fighter first, until the monster's health is gone (win) or the
 *        fighter's would drop below retreatAt (loss: it stops at retreatAt,
 *        or keeps its health if already lower). Changes *health and
 *        *monsterHealth.
 * @param rolls     Random numbers in [0, 1), used in order.
 * @param rollCount How many there are; the fight ends (a loss) if they run out.
 * @return 1 if the fighter won, 0 if not. *exchanges gets the rounds fought.
 */
int sideBattle(int *health, int retreatAt, int power, int defence, double accuracy,
               double dodge, const Monster *mon, int *monsterHealth, const double rolls[],
               int rollCount, int *exchanges);

//---------- The rest stop in the game ----------
// Asks the player "1) Rest  2) Side battle", or uses aiRestChoice for the AI.
int chooseRest(char cls, char playerSide, const Mage *m, const Warrior *w);
// Rest: heal and refill mana/stamina. Side battle: fight, take damage, win XP.
void doRestStop(char cls, int choice, Mage *m, Warrior *w);
// After a round: if it's a rest stop, the mage's then the warrior's turn at it.
void restStop(int roundsPlayed, char playerSide, Mage *m, Warrior *w);

#endif // REST_H
