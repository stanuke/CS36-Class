// Arena Battle: the move table (issue #31)
// moves.h: every spell and attack, what it costs, how hard it hits, and the
//          AI's rule for picking one.

#ifndef MOVES_H
#define MOVES_H

#include "battle.h"

// Which class a move belongs to (same letters as battleWinner's 'M' / 'W')
#define CLASS_MAGE 'M'
#define CLASS_WARRIOR 'W'

// Rarity tiers (issue #32): rarer skills hit harder or add an effect
typedef enum
{
    RARITY_COMMON,
    RARITY_UNCOMMON,
    RARITY_RARE,
    RARITY_EPIC,
    RARITY_LEGENDARY,
    RARITY_COUNT
} Rarity;

// What a move does on a hit, besides damage
typedef enum
{
    EFFECT_NONE,
    EFFECT_BURN,      // target loses BURN_PCT% of the hit each round for BURN_TURNS rounds
    EFFECT_STUN,      // target skips its next move
    EFFECT_LIFESTEAL, // attacker heals LIFESTEAL_PCT% of the damage dealt
} Effect;

#define BURN_TURNS 3
#define BURN_PCT 20
#define LIFESTEAL_PCT 50

// A move's damage is powerPct percent of the fighter's spell power (mage)
// or attack (warrior). cost is mana for the mage, stamina for the warrior.
typedef struct
{
    const char *name;
    char cls;
    int cost;
    int powerPct;
    Rarity rarity;
    Effect effect;
} Move;

// Move ids: index into the move table in moves.c. Every fighter starts
// with the first two of its class; the rest are learned (skills.c).
enum
{
    // Mage
    MOVE_ARCANE_BOLT,
    MOVE_FIREBALL,
    MOVE_FROST_SHARD,
    MOVE_EMBER_LASH,
    MOVE_STATIC_SPARK,
    MOVE_LEECH_RAY,
    MOVE_FROST_LANCE,
    MOVE_LIGHTNING_ARC,
    MOVE_SOUL_DRAIN,
    MOVE_METEOR,
    MOVE_VOID_BOLT,
    MOVE_TIME_STOP,
    MOVE_STARFALL,
    MOVE_OBLIVION,
    MOVE_PHOENIX_FLAME,
    // Warrior
    MOVE_SWING,
    MOVE_HEAVY_STRIKE,
    MOVE_JAB,
    MOVE_RENDING_CUT,
    MOVE_CLEAVE,
    MOVE_BLOODTHIRST,
    MOVE_SHIELD_BASH,
    MOVE_WHIRLWIND,
    MOVE_VAMPIRIC_STRIKE,
    MOVE_EARTHSHAKER,
    MOVE_EXECUTIONER,
    MOVE_SEARING_BLADE,
    MOVE_TITAN_FALL,
    MOVE_RAGNAROK,
    MOVE_GODSLAYER,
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
// The id of the move called name (exact match), or NO_MOVE.
int findMoveByName(const char *name);
// "COMMON", "UNCOMMON", "RARE", "EPIC", "LEGENDARY" ("?" if out of range)
const char *rarityName(Rarity r);
// "", "burn", "stun", "lifesteal"
const char *effectName(Effect e);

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
