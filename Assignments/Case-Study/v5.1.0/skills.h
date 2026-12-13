// Arena Battle: learnable skills with rarity tiers (issue #32)
// skills.h: after each round, roll which new skills each fighter is offered.

#ifndef SKILLS_H
#define SKILLS_H

#include "battle.h"
#include "moves.h"

// At most this many skills are offered after one round
#define MAX_OFFERS 3

// Chance (percent) that each tier shows up after a round, by Rarity
extern const int RARITY_CHANCE_PCT[RARITY_COUNT];

/**
 * @brief Picks the skills offered to one fighter, from fixed rolls (so
 *        tests can choose them). Tiers are tried rarest first: a tier
 *        passes if tierRolls[tier] < its chance; then pickRolls[tier] in
 *        [0, 1) picks one of that tier's skills for cls that the fighter
 *        doesn't know yet. Stops at MAX_OFFERS.
 * @return Number of offers written to offers[] (0 to MAX_OFFERS), all
 *         different and none already known.
 */
int rollOffers(char cls, const int known[], int knownCount,
               const double tierRolls[RARITY_COUNT], const double pickRolls[RARITY_COUNT],
               int offers[MAX_OFFERS]);

// rollOffers with randomRoll() for every roll (tier rolls first, in order).
int randomOffers(char cls, const int known[], int knownCount, int offers[MAX_OFFERS]);

/**
 * @brief The AI's pick: the rarest offer, and among equal rarity the one
 *        with the most damage for basePower.
 * @return A move id, or NO_MOVE if count is 0.
 */
int aiPickOffer(const int offers[], int count, int basePower);

#endif // SKILLS_H
