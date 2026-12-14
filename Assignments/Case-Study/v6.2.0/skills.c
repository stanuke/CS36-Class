// Arena Battle: learnable skills with rarity tiers (issue #32)
//
// Rolls are parameters (like attackCrit's) so tests can force any outcome;
// randomOffers() is the only place that rolls the dice.

#include "combat.h"
#include "skills.h"

const int RARITY_CHANCE_PCT[RARITY_COUNT] = {
    [RARITY_COMMON] = 40,
    [RARITY_UNCOMMON] = 20,
    [RARITY_RARE] = 8,
    [RARITY_EPIC] = 3,
    [RARITY_LEGENDARY] = 1,
};

static int contains(const int list[], int count, int id)
{
    for (int i = 0; i < count; i++)
    {
        if (list[i] == id)
        {
            return 1;
        }
    }
    return 0;
}

int rollOffers(char cls, const int known[], int knownCount,
               const double tierRolls[RARITY_COUNT], const double pickRolls[RARITY_COUNT],
               int offers[MAX_OFFERS])
{
    int count = 0;
    for (int tier = RARITY_COUNT - 1; tier >= 0 && count < MAX_OFFERS; tier--)
    {
        if (tierRolls[tier] >= RARITY_CHANCE_PCT[tier] / 100.0)
        {
            continue; // this tier didn't show up
        }

        // Skills of this tier and class the fighter could still learn
        int candidates[MOVE_COUNT];
        int n = 0;
        for (int id = 0; id < MOVE_COUNT; id++)
        {
            const Move *mv = getMove(id);
            if (mv->cls == cls && (int)mv->rarity == tier &&
                !contains(known, knownCount, id) && !contains(offers, count, id))
            {
                candidates[n++] = id;
            }
        }
        if (n > 0)
        {
            int pick = (int)(pickRolls[tier] * n);
            if (pick < 0 || pick >= n) // a roll outside [0, 1) still picks something valid
            {
                pick = n - 1;
            }
            offers[count++] = candidates[pick];
        }
    }
    return count;
}

int randomOffers(char cls, const int known[], int knownCount, int offers[MAX_OFFERS])
{
    double tierRolls[RARITY_COUNT];
    double pickRolls[RARITY_COUNT];
    for (int t = 0; t < RARITY_COUNT; t++)
    {
        tierRolls[t] = randomRoll();
    }
    for (int t = 0; t < RARITY_COUNT; t++)
    {
        pickRolls[t] = randomRoll();
    }
    return rollOffers(cls, known, knownCount, tierRolls, pickRolls, offers);
}

int aiPickOffer(const int offers[], int count, int basePower)
{
    int best = NO_MOVE;
    for (int i = 0; i < count; i++)
    {
        const Move *mv = getMove(offers[i]);
        if (mv == NULL)
        {
            continue;
        }
        const Move *cur = getMove(best);
        if (cur == NULL || mv->rarity > cur->rarity ||
            (mv->rarity == cur->rarity &&
             moveDamage(offers[i], basePower) > moveDamage(best, basePower)))
        {
            best = offers[i];
        }
    }
    return best;
}
