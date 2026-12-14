// Tests for issue #35: slot unlock levels, gear offers, the AI's pick,
// stat bonuses when equipping and swapping, and gear in saved profiles.

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "battle.h"
#include "gear.h"
#include "profile.h"

static const double ALL_PASS[RARITY_COUNT] = {0, 0, 0, 0, 0};
static const double NONE_PASS[RARITY_COUNT] = {0.99, 0.99, 0.99, 0.99, 0.99};
static const double FIRST[RARITY_COUNT] = {0, 0, 0, 0, 0};

static int nearly(double a, double b)
{
    return fabs(a - b) < 1e-9;
}

static void test_table(void)
{
    assert(getGear(GEAR_NONE) == NULL);
    assert(getGear(gearCount()) == NULL);
    assert(getGear(-1) == NULL);
    // every slot has a piece in every tier for each class
    const char classes[2] = {CLASS_MAGE, CLASS_WARRIOR};
    for (int c = 0; c < 2; c++)
    {
        for (int slot = 0; slot < GEAR_SLOT_COUNT; slot++)
        {
            for (int tier = 0; tier < RARITY_COUNT; tier++)
            {
                int found = 0;
                for (int id = 1; id < gearCount(); id++)
                {
                    const Gear *g = getGear(id);
                    found |= (g->cls == classes[c] || g->cls == CLASS_ANY) &&
                             (int)g->slot == slot && (int)g->rarity == tier;
                }
                assert(found);
            }
        }
    }
    assert(findGearByName("Oak Staff") != GEAR_NONE);
    assert(findGearByName("Bad Hat") == GEAR_NONE);
    assert(strcmp(gearNameOrDash(GEAR_NONE), "-") == 0);
}

static void test_slot_gating(void)
{
    assert(!slotUnlocked(SLOT_WEAPON, 2) && slotUnlocked(SLOT_WEAPON, 3));
    assert(!slotUnlocked(SLOT_ARMOR, 4) && slotUnlocked(SLOT_ARMOR, 5));
    assert(!slotUnlocked(SLOT_TRINKET, 7) && slotUnlocked(SLOT_TRINKET, 8));

    int none[GEAR_SLOT_COUNT] = {0};
    int offers[MAX_GEAR_OFFERS];
    // level 2: no slot, no offers even if every tier passes
    assert(rollGearOffers(CLASS_MAGE, 2, none, ALL_PASS, FIRST, offers) == 0);
    // level 3: weapons only
    int n = rollGearOffers(CLASS_MAGE, 3, none, ALL_PASS, FIRST, offers);
    assert(n == MAX_GEAR_OFFERS);
    for (int i = 0; i < n; i++)
    {
        assert(getGear(offers[i])->slot == SLOT_WEAPON);
        assert(getGear(offers[i])->cls == CLASS_MAGE); // no warrior weapons for a mage
    }
    assert(getGear(offers[0])->rarity == RARITY_LEGENDARY); // rarest first
    // nothing passes: nothing offered
    assert(rollGearOffers(CLASS_MAGE, 8, none, NONE_PASS, FIRST, offers) == 0);
}

static void test_offers_skip_equipped(void)
{
    int equipped[GEAR_SLOT_COUNT] = {findGearByName("Oak Staff"), 0, 0};
    double common[RARITY_COUNT] = {0, 0.99, 0.99, 0.99, 0.99};
    int offers[MAX_GEAR_OFFERS];
    // level 3 mage, common tier: Oak Staff is the only common mage weapon and it's worn
    assert(rollGearOffers(CLASS_MAGE, 3, equipped, common, FIRST, offers) == 0);
}

static void test_equip_and_swap(void)
{
    int equipped[GEAR_SLOT_COUNT] = {0};
    int power = 10, defence = 2;
    double crit = 0.05;

    int hammer = findGearByName("War Hammer"); // +8 power, +2% crit
    assert(equipGear(equipped, hammer, &power, &defence, &crit) == GEAR_NONE);
    assert(power == 18 && defence == 2 && nearly(crit, 0.07));

    int axe = findGearByName("Steel Axe"); // +5 power: swapping takes the hammer's bonus off
    assert(equipGear(equipped, axe, &power, &defence, &crit) == hammer);
    assert(power == 15 && nearly(crit, 0.05) && equipped[SLOT_WEAPON] == axe);

    int plate = findGearByName("Plate Armor"); // other slot: both stay on
    equipGear(equipped, plate, &power, &defence, &crit);
    assert(defence == 7 && equipped[SLOT_WEAPON] == axe && equipped[SLOT_ARMOR] == plate);

    // not a piece of gear: nothing changes
    assert(equipGear(equipped, GEAR_NONE, &power, &defence, &crit) == -1);
    assert(power == 15 && defence == 7);

    Warrior w = {.attack = 10, .critChance = 0.05};
    equipWarrior(&w, hammer);
    assert(w.attack == 18 && w.gear[SLOT_WEAPON] == hammer);
}

static void test_ai_pick(void)
{
    int equipped[GEAR_SLOT_COUNT] = {findGearByName("Dragon Blade"), 0, 0};
    int offers[] = {findGearByName("Steel Axe"), findGearByName("Leather Vest"),
                    findGearByName("Fox Charm")};
    // Steel Axe is worse than the Dragon Blade; the charm (+6) beats the vest (+1)
    assert(aiPickGear(offers, 3, equipped) == findGearByName("Fox Charm"));
    int worse[] = {findGearByName("Steel Axe")};
    assert(aiPickGear(worse, 1, equipped) == NO_GEAR_PICK);
    assert(aiPickGear(offers, 0, equipped) == NO_GEAR_PICK);
}

static void test_profile_gear(void)
{
    Profile p;
    // a row from before v5.4.0 (no gear column) still loads
    assert(parseProfileLine("Ann,W,8,0,Cleave\n", &p) == 1);
    assert(p.gear[0] == 0 && p.gear[1] == 0 && p.gear[2] == 0 && p.skillCount == 1);

    // gear goes back into its slots; unknown names are skipped
    assert(parseProfileLine("Ann,W,8,0,,Plate Armor|Bad Hat|Iron Sword\n", &p) == 1);
    assert(p.skillCount == 0);
    assert(p.gear[SLOT_WEAPON] == findGearByName("Iron Sword"));
    assert(p.gear[SLOT_ARMOR] == findGearByName("Plate Armor"));
    assert(p.gear[SLOT_TRINKET] == GEAR_NONE);

    char line[256];
    formatProfileLine(&p, line, sizeof(line));
    assert(strcmp(line, "Ann,W,8,0,,Iron Sword|Plate Armor\n") == 0);

    // applying it equips the gear on top of the typed stats
    Warrior w = {.wName = "Ann", .wHealth = 100, .attack = 10, .defence = 1};
    applyProfileToWarrior(&w, &p);
    assert(w.attack == 10 + 7 * 2 + 2);  // 7 levels of +2, Iron Sword +2
    assert(w.defence == 1 + 7 * 1 + 5); // 7 levels of +1, Plate Armor +5
    Profile back;
    profileFromWarrior(&w, &back);
    assert(memcmp(back.gear, p.gear, sizeof(back.gear)) == 0);
}

int main(void)
{
    test_table();
    test_slot_gating();
    test_offers_skip_equipped();
    test_equip_and_swap();
    test_ai_pick();
    test_profile_gear();
    puts("test_gear: all passed");
    return 0;
}
