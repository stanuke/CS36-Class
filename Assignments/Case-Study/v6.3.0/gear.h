// Arena Battle: gear slots unlocked by level (issue #35)
// gear.h: weapons, armor and trinkets with the skills' rarity tiers; each
//         piece adds power, defence or crit chance while it's equipped.

#ifndef GEAR_H
#define GEAR_H

#include "battle.h"
#include "moves.h"

typedef enum
{
    SLOT_WEAPON,
    SLOT_ARMOR,
    SLOT_TRINKET,
    GEAR_SLOT_COUNT
} GearSlot;

// battle.h sizes the fighters' gear arrays with GEAR_SLOTS; stop the build
// if the two ever disagree.
_Static_assert(GEAR_SLOT_COUNT == GEAR_SLOTS, "GEAR_SLOTS must match GearSlot");

// Level each slot opens at
#define WEAPON_LEVEL 3
#define ARMOR_LEVEL 5
#define TRINKET_LEVEL 8

// At most this many pieces are offered after one round
#define MAX_GEAR_OFFERS 3

// Id 0 is "nothing equipped", so a struct made with {0} wears no gear
#define GEAR_NONE 0

// Any class can wear it
#define CLASS_ANY 'A'

typedef struct
{
    const char *name;
    char cls; // CLASS_MAGE, CLASS_WARRIOR or CLASS_ANY
    GearSlot slot;
    Rarity rarity;
    int power;   // + spell power (mage) or attack (warrior)
    int defence; // + defence
    int critPct; // + crit chance, in percentage points
} Gear;

//---------- The table ----------
// The piece with this id, or NULL (GEAR_NONE and out-of-range ids).
const Gear *getGear(int id);
// Number of ids, GEAR_NONE included.
int gearCount(void);
// The id of the piece called name, or GEAR_NONE.
int findGearByName(const char *name);
// "Weapon", "Armor", "Trinket"
const char *slotName(GearSlot slot);

//---------- Rules (no printing) ----------
// 1 if a fighter of this level can use the slot.
int slotUnlocked(GearSlot slot, int level);
// A rough worth used to compare pieces: power + defence + crit points.
int gearScore(int id);
/**
 * @brief Picks the gear offered to one fighter from fixed rolls, like
 *        rollOffers() for skills: rarest tier first, a tier passes if its
 *        roll is under RARITY_CHANCE_PCT, then pickRolls picks one piece of
 *        that tier the fighter can wear (its class or any, slot unlocked
 *        at level, not already equipped).
 * @return Number of offers (0 to MAX_GEAR_OFFERS), all different.
 */
int rollGearOffers(char cls, int level, const int equipped[GEAR_SLOT_COUNT],
                   const double tierRolls[RARITY_COUNT],
                   const double pickRolls[RARITY_COUNT], int offers[MAX_GEAR_OFFERS]);
/**
 * @brief The AI's pick: the offer that beats what it wears in that slot by
 *        the most (gearScore). NO_GEAR_PICK if nothing is an upgrade.
 */
int aiPickGear(const int offers[], int count, const int equipped[GEAR_SLOT_COUNT]);
#define NO_GEAR_PICK -1

/**
 * @brief Puts piece id in its slot: removes the old piece's bonuses from
 *        the stats, then adds the new one's.
 * @return The id that was in the slot before (GEAR_NONE if empty), or -1
 *         if id isn't a piece of gear (nothing changes).
 */
int equipGear(int equipped[GEAR_SLOT_COUNT], int id, int *power, int *defence,
              double *critChance);

//---------- Fighters ----------
int equipMage(Mage *m, int id);
int equipWarrior(Warrior *w, int id);
/**
 * @brief After a round: rolls gear offers for cls; the player picks one or
 *        0 to skip from a menu, the AI takes aiPickGear().
 * @return The id equipped, or GEAR_NONE.
 */
int offerGear(char cls, char playerSide, Mage *m, Warrior *w);
// Rolls this round's gear offers for one side (randomRoll for every roll).
int rollGearFor(char cls, const Mage *m, const Warrior *w, int offers[MAX_GEAR_OFFERS]);
// Equips the piece and says so.
void wearGear(char cls, Mage *m, Warrior *w, int id);
// "+5 power +2% crit": the piece's bonuses for a menu line or card
void describeGear(const Gear *g, char *out, size_t size);
// "Oak Staff" or "-" for an empty slot
const char *gearNameOrDash(int id);

#endif // GEAR_H
