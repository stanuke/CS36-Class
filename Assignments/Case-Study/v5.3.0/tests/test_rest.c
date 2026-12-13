// Tests for issue #34: the rest stop (heal cap, AI rule, XP formula,
// monster scaling) and scripted side battles.

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "battle.h"
#include "combat.h"
#include "moves.h"
#include "rest.h"
#include "xp.h"

static void test_when(void)
{
    assert(!isRestStop(0));
    assert(!isRestStop(4));
    assert(isRestStop(5));
    assert(!isRestStop(6));
    assert(isRestStop(10) && isRestStop(15));
}

static void test_rest_heal_is_capped(void)
{
    assert(restHeal(50, 100) == 80);  // +30
    assert(restHeal(90, 100) == 100); // capped at max
    assert(restHeal(100, 100) == 100);
    assert(restHeal(120, 100) == 120); // already over (lifesteal): unchanged
    assert(restHeal(0, 0) == 0);       // no max: no heal
}

static void test_ai_rule(void)
{
    assert(aiRestChoice(39, 100) == REST_CHOICE_REST);
    assert(aiRestChoice(40, 100) == REST_CHOICE_SIDE); // exactly 40%: fight
    assert(aiRestChoice(100, 100) == REST_CHOICE_SIDE);
    assert(aiRestChoice(1, 3) == REST_CHOICE_REST); // 33%
}

static void test_xp_and_monsters(void)
{
    assert(sideBattleXp(1) == 50);
    assert(sideBattleXp(4) == 200);
    assert(sideBattleXp(0) == 50);

    Monster a = monsterForLevel(1);
    Monster b = monsterForLevel(3);
    assert(a.level == 1 && b.level == 3);
    assert(b.health > a.health && b.attack > a.attack && b.defence > a.defence);
    assert(a.name != NULL && a.art[0] != NULL && a.art[2] != NULL);
    assert(monsterForLevel(0).level == 1);
}

static void test_side_battle_win(void)
{
    Monster mon = monsterForLevel(1); // 45 HP, 1 defence
    int monsterHealth = mon.health;
    int health = 100;
    int exchanges = 0;
    // every roll 0: the fighter always hits and crits (2x 30 = 60), so one hit wins
    double rolls[8] = {0};
    assert(sideBattle(&health, 25, 30, 0, 1.0, 0.0, &mon, &monsterHealth, rolls, 8,
                      &exchanges) == 1);
    assert(exchanges == 1 && monsterHealth == 0 && health == 100);
}

static void test_side_battle_retreat(void)
{
    Monster mon = monsterForLevel(1); // attack 12
    int monsterHealth = mon.health;
    int health = 40;
    int exchanges = 0;
    // fighter always misses (roll 0.99), monster always hits (roll 0)
    double rolls[16];
    for (int i = 0; i < 16; i += 4)
    {
        rolls[i] = 0.99;
        rolls[i + 1] = 0.99;
        rolls[i + 2] = 0.0;
        rolls[i + 3] = 0.99;
    }
    // 40 -> 28 -> 16, then 16 - 12 = 4 < 15: retreats at 15
    assert(sideBattle(&health, 15, 10, 0, 1.0, 0.0, &mon, &monsterHealth, rolls, 16,
                      &exchanges) == 0);
    assert(health == 15 && exchanges == 3 && monsterHealth == mon.health);

    // already under the retreat line: runs without losing more
    health = 10;
    assert(sideBattle(&health, 15, 10, 0, 1.0, 0.0, &mon, &monsterHealth, rolls, 16,
                      &exchanges) == 0);
    assert(health == 10);

    // out of rolls: a loss, nothing changes
    health = 40;
    assert(sideBattle(&health, 15, 10, 0, 1.0, 0.0, &mon, &monsterHealth, rolls, 3,
                      &exchanges) == 0);
    assert(health == 40 && exchanges == 0);
}

static void test_rest_refills(void)
{
    Mage m = {.mName = "M", .mHealth = 30, .maxHealth = 100, .mMana = 5, .maxMana = 80};
    Warrior w = {.wName = "W", .wHealth = 60, .maxHealth = 100, .stamina = 0,
                 .maxStamina = WARRIOR_MAX_STAMINA};
    doRestStop(CLASS_MAGE, REST_CHOICE_REST, &m, &w);
    assert(m.mHealth == 60 && m.mMana == 80);
    doRestStop(CLASS_WARRIOR, REST_CHOICE_REST, &m, &w);
    assert(w.wHealth == 90 && w.stamina == WARRIOR_MAX_STAMINA);
}

static void test_side_battle_never_knocks_out(void)
{
    // A weak fighter against a tough monster: whatever the rolls, it ends
    // above RESIGN_HEALTH (it retreats) and gets XP only for a win.
    for (unsigned seed = 1; seed <= 50; seed++)
    {
        srand(seed);
        Mage m = {.mName = "M", .level = 5, .mHealth = 30, .maxHealth = 30, .spellPower = 1,
                  .accuracy = 0.9, .dodgeChance = 0.2};
        Warrior w = {0};
        doRestStop(CLASS_MAGE, REST_CHOICE_SIDE, &m, &w);
        assert(!dead(m.mHealth));
        assert(m.exp_point == 0 && m.level == 5); // spell power 1 can't win
    }
}

int main(void)
{
    test_when();
    test_rest_heal_is_capped();
    test_ai_rule();
    test_xp_and_monsters();
    test_side_battle_win();
    test_side_battle_retreat();
    test_rest_refills();
    test_side_battle_never_knocks_out();
    puts("test_rest: all passed");
    return 0;
}
