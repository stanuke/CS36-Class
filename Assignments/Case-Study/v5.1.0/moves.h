// Arena Battle: the move table (issue #31)
// moves.h: every spell and attack, what it costs, how hard it hits, and the
//          AI's rule for picking one.

#ifndef MOVES_H
#define MOVES_H

#include "battle.h"

// Which class a move belongs to (same letters as battleWinner's 'M' / 'W')
#define CLASS_MAGE 'M'
#define CLASS_WARRIOR 'W'

// A move's damage is powerPct percent of the fighter's spell power (mage)
// or attack (warrior). cost is mana for the mage, stamina for the warrior.
typedef struct
{
    const char *name;
    char cls;
    int cost;
    int powerPct;
} Move;

// Move ids: index into the move table in moves.c
enum
{
    MOVE_ARCANE_BOLT,
    MOVE_FIREBALL,
    MOVE_SWING,
    MOVE_HEAVY_STRIKE,
    MOVE_COUNT
};

// No move this turn (nothing affordable)
#define NO_MOVE -1

//---------- Looking moves up ----------
// The move with this id, or NULL if id is out of range.
const Move *getMove(int id);
// The free/cheapest move every fighter starts with: Arcane Bolt or Swing.
int basicMove(char cls);
// Damage before defence and crits: basePower * powerPct / 100.
int moveDamage(int id, int basePower);

//---------- A fighter's known moves ----------
// Adds id to the list unless it's already there or the list is full.
// Returns 1 if it was added.
int learnMove(int moves[], int *count, int id);
// Gives each fighter its two starting moves and fills the warrior's stamina.
void giveStarterMoves(Mage *m, Warrior *w);
// Copies a fighter's known moves into out[] (the basic move if it knows
// none, as in a struct made with {0}); returns how many.
int knownMoves(char cls, const int moves[], int count, int out[MAX_KNOWN_MOVES]);

//---------- Choosing ----------
/**
 * @brief The AI's choice: the known move with the most damage that it can
 *        afford with resource. Ties go to the earlier move in the list.
 * @return A move id, or NO_MOVE if nothing is affordable.
 */
int aiChooseMove(const int moves[], int count, int resource, int basePower);

#endif // MOVES_H
