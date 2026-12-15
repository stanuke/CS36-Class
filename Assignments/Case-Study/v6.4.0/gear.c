#include "events.h"
// Arena Battle: gear slots unlocked by level (issue #35)
//
// Same shape as skills.c: one table, rolls passed in for tests, and the
// game's randomRoll() only in rollGearFor().

#include <stdio.h>
#include <string.h>

#include "combat.h"
#include "gear.h"
#include "skills.h"
#include "turn.h"

#define M CLASS_MAGE
#define W CLASS_WARRIOR
#define A CLASS_ANY

static const Gear GEAR[] = {
    [GEAR_NONE] = {"-", A, SLOT_WEAPON, RARITY_COMMON, 0, 0, 0},
    //  name                 class slot        rarity          pow def crit%
    {"Oak Staff", M, SLOT_WEAPON, RARITY_COMMON, 2, 0, 0},
    {"Runed Staff", M, SLOT_WEAPON, RARITY_UNCOMMON, 5, 0, 0},
    {"Crystal Wand", M, SLOT_WEAPON, RARITY_RARE, 8, 0, 2},
    {"Archmage Rod", M, SLOT_WEAPON, RARITY_EPIC, 11, 0, 3},
    {"Staff of Ages", M, SLOT_WEAPON, RARITY_LEGENDARY, 14, 0, 5},
    {"Iron Sword", W, SLOT_WEAPON, RARITY_COMMON, 2, 0, 0},
    {"Steel Axe", W, SLOT_WEAPON, RARITY_UNCOMMON, 5, 0, 0},
    {"War Hammer", W, SLOT_WEAPON, RARITY_RARE, 8, 0, 2},
    {"Dragon Blade", W, SLOT_WEAPON, RARITY_EPIC, 11, 0, 3},
    {"Kingsbane", W, SLOT_WEAPON, RARITY_LEGENDARY, 14, 0, 5},
    {"Leather Vest", A, SLOT_ARMOR, RARITY_COMMON, 0, 1, 0},
    {"Chain Mail", A, SLOT_ARMOR, RARITY_UNCOMMON, 0, 3, 0},
    {"Plate Armor", A, SLOT_ARMOR, RARITY_RARE, 0, 5, 0},
    {"Mithril Coat", A, SLOT_ARMOR, RARITY_EPIC, 0, 7, 0},
    {"Aegis Plate", A, SLOT_ARMOR, RARITY_LEGENDARY, 0, 9, 0},
    {"Lucky Coin", A, SLOT_TRINKET, RARITY_COMMON, 0, 0, 3},
    {"Fox Charm", A, SLOT_TRINKET, RARITY_UNCOMMON, 0, 0, 6},
    {"Owl Amulet", A, SLOT_TRINKET, RARITY_RARE, 0, 0, 9},
    {"Phoenix Feather", A, SLOT_TRINKET, RARITY_EPIC, 2, 0, 12},
    {"Eye of Fate", A, SLOT_TRINKET, RARITY_LEGENDARY, 4, 0, 15},
};

#undef M
#undef W
#undef A

#define GEAR_COUNT ((int)(sizeof(GEAR) / sizeof(GEAR[0])))

const Gear *getGear(int id)
{
    if (id <= GEAR_NONE || id >= GEAR_COUNT)
    {
        return NULL;
    }
    return &GEAR[id];
}

int gearCount(void)
{
    return GEAR_COUNT;
}

int findGearByName(const char *name)
{
    for (int id = GEAR_NONE + 1; name != NULL && id < GEAR_COUNT; id++)
    {
        if (strcmp(GEAR[id].name, name) == 0)
        {
            return id;
        }
    }
    return GEAR_NONE;
}

const char *slotName(GearSlot slot)
{
    static const char *NAMES[GEAR_SLOT_COUNT] = {"Weapon", "Armor", "Trinket"};
    return (slot >= 0 && slot < GEAR_SLOT_COUNT) ? NAMES[slot] : "?";
}

const char *gearNameOrDash(int id)
{
    const Gear *g = getGear(id);
    return g != NULL ? g->name : "-";
}

int slotUnlocked(GearSlot slot, int level)
{
    static const int UNLOCK[GEAR_SLOT_COUNT] = {WEAPON_LEVEL, ARMOR_LEVEL, TRINKET_LEVEL};
    return slot >= 0 && slot < GEAR_SLOT_COUNT && level >= UNLOCK[slot];
}

int gearScore(int id)
{
    const Gear *g = getGear(id);
    return g == NULL ? 0 : g->power + g->defence + g->critPct;
}

static int listed(const int list[], int count, int id)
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

int rollGearOffers(char cls, int level, const int equipped[GEAR_SLOT_COUNT],
                   const double tierRolls[RARITY_COUNT],
                   const double pickRolls[RARITY_COUNT], int offers[MAX_GEAR_OFFERS])
{
    int count = 0;
    for (int tier = RARITY_COUNT - 1; tier >= 0 && count < MAX_GEAR_OFFERS; tier--)
    {
        if (tierRolls[tier] >= RARITY_CHANCE_PCT[tier] / 100.0)
        {
            continue;
        }
        int candidates[GEAR_COUNT];
        int n = 0;
        for (int id = GEAR_NONE + 1; id < GEAR_COUNT; id++)
        {
            const Gear *g = &GEAR[id];
            if ((g->cls == cls || g->cls == CLASS_ANY) && (int)g->rarity == tier &&
                slotUnlocked(g->slot, level) && !listed(equipped, GEAR_SLOT_COUNT, id) &&
                !listed(offers, count, id))
            {
                candidates[n++] = id;
            }
        }
        if (n > 0)
        {
            int pick = (int)(pickRolls[tier] * n);
            if (pick < 0 || pick >= n)
            {
                pick = n - 1;
            }
            offers[count++] = candidates[pick];
        }
    }
    return count;
}

int aiPickGear(const int offers[], int count, const int equipped[GEAR_SLOT_COUNT])
{
    int best = NO_GEAR_PICK;
    int bestGain = 0;
    for (int i = 0; i < count; i++)
    {
        const Gear *g = getGear(offers[i]);
        if (g == NULL)
        {
            continue;
        }
        int gain = gearScore(offers[i]) - gearScore(equipped[g->slot]);
        if (gain > bestGain) // only real upgrades; ties keep the earlier offer
        {
            best = offers[i];
            bestGain = gain;
        }
    }
    return best;
}

int equipGear(int equipped[GEAR_SLOT_COUNT], int id, int *power, int *defence,
              double *critChance)
{
    const Gear *g = getGear(id);
    if (g == NULL)
    {
        return -1;
    }
    int old = equipped[g->slot];
    const Gear *prev = getGear(old);
    if (prev != NULL)
    {
        *power -= prev->power;
        *defence -= prev->defence;
        *critChance -= prev->critPct / 100.0;
    }
    *power += g->power;
    *defence += g->defence;
    *critChance += g->critPct / 100.0;
    equipped[g->slot] = id;
    return old;
}

int equipMage(Mage *m, int id)
{
    return equipGear(m->gear, id, &m->spellPower, &m->defence, &m->critChance);
}

int equipWarrior(Warrior *w, int id)
{
    return equipGear(w->gear, id, &w->attack, &w->defence, &w->critChance);
}

int rollGearFor(char cls, const Mage *m, const Warrior *w, int offers[MAX_GEAR_OFFERS])
{
    int level = cls == CLASS_MAGE ? m->level : w->level;
    if (!slotUnlocked(SLOT_WEAPON, level))
    {
        return 0; // no slot open yet: no rolls, so early fights replay as before
    }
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
    return rollGearOffers(cls, level, cls == CLASS_MAGE ? m->gear : w->gear, tierRolls,
                          pickRolls, offers);
}

void wearGear(char cls, Mage *m, Warrior *w, int id)
{
    const Gear *g = getGear(id);
    if (g == NULL)
    {
        return;
    }
    int old = cls == CLASS_MAGE ? equipMage(m, id) : equipWarrior(w, id);
    events_emit((BattleEvent){EV_GEAR_EQUIPPED,cls,cls,old,id});
    printf("%s equips %s %s (%s)%s%s.\n", cls == CLASS_MAGE ? m->mName : w->wName,
           rarityTag(g->rarity), g->name, slotName(g->slot), old != GEAR_NONE ? ", replacing " : "",
           old != GEAR_NONE ? gearNameOrDash(old) : "");
}

// "+5 power +2% crit" for a menu line
void describeGear(const Gear *g, char *out, size_t size)
{
    int len = 0;
    out[0] = '\0';
    if (g->power > 0)
    {
        len += snprintf(out + len, size - (size_t)len, "+%d power ", g->power);
    }
    if (g->defence > 0 && (size_t)len < size)
    {
        len += snprintf(out + len, size - (size_t)len, "+%d defence ", g->defence);
    }
    if (g->critPct > 0 && (size_t)len < size)
    {
        len += snprintf(out + len, size - (size_t)len, "+%d%% crit ", g->critPct);
    }
    if (len > 0 && (size_t)len <= size)
    {
        out[len - 1] = '\0'; // drop the trailing space
    }
}

int offerGear(char cls, char playerSide, Mage *m, Warrior *w)
{
    int offers[MAX_GEAR_OFFERS];
    int n = rollGearFor(cls, m, w, offers);
    if (n == 0)
    {
        return GEAR_NONE;
    }
    const int *equipped = cls == CLASS_MAGE ? m->gear : w->gear;

    if (!isHuman(cls, playerSide))
    {
        int pick = aiPickGear(offers, n, equipped);
        if (pick == NO_GEAR_PICK)
        {
            return GEAR_NONE;
        }
        wearGear(cls, m, w, pick);
        return pick;
    }

    printf("\nNew gear for %s:\n", cls == CLASS_MAGE ? m->mName : w->wName);
    for (int i = 0; i < n; i++)
    {
        const Gear *g = getGear(offers[i]);
        char bonus[48];
        describeGear(g, bonus, sizeof(bonus));
        printf("  %d) %-11s %-7s %-16s %s (now: %s)\n", i + 1, rarityTag(g->rarity),
               slotName(g->slot), g->name, bonus, gearNameOrDash(equipped[g->slot]));
    }
    printf("  0) Skip\n");

    char prompt[32];
    snprintf(prompt, sizeof(prompt), "Equip which? (0-%d): ", n);
    int pick;
    do
    {
        pick = initializeStat(prompt);
    } while (pick > n);
    if (pick == 0)
    {
        return GEAR_NONE;
    }
    wearGear(cls, m, w, offers[pick - 1]);
    return offers[pick - 1];
}
