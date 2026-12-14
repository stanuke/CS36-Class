// Unit tests for the issue #2 combat mechanics in combat.c:
// accuracy, dodge, crits, resignation/death, stalemates, tea party, nuke,
// growable round logs, and randomRoll() bounds.

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "battle.h"
#include "combat.h"

// doubles rarely come out exact (0.1 + 0.2 != 0.3), so compare with a tolerance
static int nearly(double a, double b)
{
    return fabs(a - b) < 1e-9;
}

// ---------- setters ----------
static void test_setAccuracy(void)
{
    double acc = -1;
    setAccuracy(&acc, MAGE_WEIGHT);
    assert(nearly(acc, 0.90));
    setAccuracy(&acc, WARRIOR_WEIGHT);
    assert(nearly(acc, 1.00));
    setAccuracy(&acc, 150); // 0.70 + 0.5 = 1.2 -> clamped
    assert(nearly(acc, 1.00));
    setAccuracy(&acc, -300); // 0.70 - 1.0 = -0.3 -> clamped
    assert(nearly(acc, 0.0));
}

static void test_setDodgeChance(void)
{
    double dodge = -1;
    setDodgeChance(&dodge, MAGE_WEIGHT);
    assert(nearly(dodge, 0.20));
    setDodgeChance(&dodge, WARRIOR_WEIGHT);
    assert(nearly(dodge, 0.05));
    setDodgeChance(&dodge, 120); // -0.1 -> clamped
    assert(nearly(dodge, 0.0));
    setDodgeChance(&dodge, 0); // 0.5, the cap
    assert(nearly(dodge, 0.5));
    setDodgeChance(&dodge, -100); // 1.0 -> clamped to the cap
    assert(nearly(dodge, 0.5));
}

static void test_setCrit(void)
{
    double chance = -1, bonus = -1;
    setCritChance(&chance, BASE_CRIT_CHANCE);
    assert(nearly(chance, 0.05));
    setCritChance(&chance, 1.5);
    assert(nearly(chance, 1.0));
    setCritChance(&chance, -0.2);
    assert(nearly(chance, 0.0));

    setCritDamage(&bonus, BASE_CRIT_DAMAGE);
    assert(nearly(bonus, 100.0));
    setCritDamage(&bonus, 250.0);
    assert(nearly(bonus, 250.0)); // no upper limit
    setCritDamage(&bonus, -50.0);
    assert(nearly(bonus, 0.0));
}

// ---------- attackCrit: rolls are passed in, so no randomness here ----------
static void test_attackCrit_miss(void)
{
    assert(attackCrit(15, 0.80, 0.05, 100.0, 0.80, 0.0) == MISSED); // roll == chance misses
    assert(attackCrit(15, 0.80, 1.00, 100.0, 0.99, 0.0) == MISSED); // a miss can't crit
    assert(attackCrit(15, 0.0, 0.05, 100.0, 0.0, 0.5) == MISSED);   // 0% always misses
}

static void test_attackCrit_normal_hit(void)
{
    assert(attackCrit(15, 0.80, 0.05, 100.0, 0.10, 0.05) == 15); // crit roll == chance: no crit
    assert(attackCrit(15, 0.80, 0.05, 100.0, 0.79, 0.99) == 15);
    assert(attackCrit(0, 1.0, 0.05, 100.0, 0.0, 0.5) == 0);      // a hit for 0 is not a miss
}

static void test_attackCrit_crit(void)
{
    assert(attackCrit(15, 0.80, 0.05, 100.0, 0.10, 0.01) == 30); // +100% = 2x
    assert(attackCrit(15, 0.80, 0.05, 50.0, 0.10, 0.01) == 22);  // 22.5 -> 22
    assert(attackCrit(15, 0.80, 0.05, 0.0, 0.10, 0.01) == 15);   // +0% bonus
}

// ---------- dead ----------
static void test_dead(void)
{
    assert(dead(RESIGN_HEALTH) == 1);
    assert(dead(RESIGN_HEALTH - 1) == 1);
    assert(dead(0) == 1);
    assert(dead(RESIGN_HEALTH + 1) == 0);
    assert(dead(500) == 0);
}

// ---------- isStalemate ----------
static Mage makeMage(int mana, int spellPower, int defence)
{
    Mage m = {.mHealth = 100, .mMana = mana, .spellPower = spellPower, .defence = defence,
              .critChance = 0.05, .critDamage = 100.0};
    return m;
}

static Warrior makeWarrior(int attack, int defence)
{
    Warrior w = {.wHealth = 100, .attack = attack, .defence = defence,
                 .critChance = 0.05, .critDamage = 100.0};
    return w;
}

static void test_stalemate_both_blocked(void)
{
    Mage m = makeMage(50, 10, 40);  // crit spell 20 <= 30 defence
    Warrior w = makeWarrior(20, 30); // crit attack 40 <= 40 defence
    assert(isStalemate(&m, &w) == 1);
}

static void test_stalemate_out_of_mana(void)
{
    Mage m = makeMage(SPELL_COST - 1, 999, 40); // strong spell, but no mana
    Warrior w = makeWarrior(20, 0);
    assert(isStalemate(&m, &w) == 1);
}

static void test_not_stalemate_one_side_can_hurt(void)
{
    Mage m = makeMage(50, 10, 40);
    Warrior w = makeWarrior(25, 30); // crit attack 50 > 40: warrior can still win
    assert(isStalemate(&m, &w) == 0);

    Mage m2 = makeMage(50, 31, 100); // normal spell gets through 30 defence
    Warrior w2 = makeWarrior(5, 30);
    assert(isStalemate(&m2, &w2) == 0);

    Mage m3 = makeMage(0, 50, 0); // out of mana, but the warrior can hurt the mage
    Warrior w3 = makeWarrior(10, 0);
    assert(isStalemate(&m3, &w3) == 0);
}

static void test_stalemate_crit_counts(void)
{
    Mage m = makeMage(50, 20, 100); // normal 20 <= 30 defence, but a crit (40) gets through
    Warrior w = makeWarrior(5, 30);
    assert(isStalemate(&m, &w) == 0);

    m.critChance = 0.0; // no crits possible -> really blocked
    assert(isStalemate(&m, &w) == 1);
}

// ---------- tea party ----------
static void test_teaPartyWinner(void)
{
    assert(teaPartyWinner('M', 2, 2) == 'W'); // mage drank the poison
    assert(teaPartyWinner('M', 1, 3) == 'M'); // safe cup: warrior drank it
    assert(teaPartyWinner('w', 3, 3) == 'M'); // lower case works
    assert(teaPartyWinner('w', 1, 2) == 'W');
}

// ---------- nuke ----------
static void test_nuke(void)
{
    Mage m = makeMage(50, 10, 999);
    Warrior w = makeWarrior(10, 999);
    m.mHealth = 5000;
    w.wHealth = 7000;
    nuke(&m, &w);
    assert(m.mHealth == 0);
    assert(w.wHealth == 0);
    assert(battleWinner(&m, &w) == 0); // both dead: draw
}

// ---------- growLogs ----------
static void test_growLogs(void)
{
    int capacity = 0;
    BattleRound *logs = growLogs(NULL, &capacity);
    assert(logs != NULL);
    assert(capacity == MAX_ROUNDS);

    logs[0].mageDamage = 7;
    logs[MAX_ROUNDS - 1].warriorDamage = 9;

    logs = growLogs(logs, &capacity);
    assert(logs != NULL);
    assert(capacity == 2 * MAX_ROUNDS);
    assert(logs[0].mageDamage == 7);                 // old rounds kept
    assert(logs[MAX_ROUNDS - 1].warriorDamage == 9);
    for (int i = MAX_ROUNDS; i < capacity; i++)      // new rounds zeroed
    {
        assert(logs[i].round == 0 && logs[i].mageDamage == 0 && logs[i].warriorDamage == 0);
    }
    assert(totalOf(logs, capacity, 'm') == 7);
    free(logs);
}

// ---------- battleWinner uses dead() ----------
static void test_battleWinner(void)
{
    Mage m = makeMage(0, 0, 0);
    Warrior w = makeWarrior(0, 0);
    m.mHealth = 50;
    w.wHealth = RESIGN_HEALTH;
    assert(battleWinner(&m, &w) == 'M');
    w.wHealth = 50;
    m.mHealth = 0;
    assert(battleWinner(&m, &w) == 'W');
    m.mHealth = 50;
    assert(battleWinner(&m, &w) == 0); // peace
}

// ---------- randomRoll (already written) ----------
static void test_randomRoll_range(void)
{
    srand(1);
    for (int i = 0; i < 10000; i++)
    {
        double r = randomRoll();
        assert(r >= 0.0 && r < 1.0);
    }
}

int main(void)
{
    // Run unit tests by mechanic: setters, crits, death, stalemate, logs, RNG
    test_setAccuracy();
    test_setDodgeChance();
    test_setCrit();
    test_attackCrit_miss();
    test_attackCrit_normal_hit();
    test_attackCrit_crit();
    test_dead();
    test_battleWinner();
    test_stalemate_both_blocked();
    test_stalemate_out_of_mana();
    test_not_stalemate_one_side_can_hurt();
    test_stalemate_crit_counts();
    test_teaPartyWinner();
    test_nuke();
    test_growLogs();
    test_randomRoll_range();
    puts("test_combat: all passed");
    return 0;
}
