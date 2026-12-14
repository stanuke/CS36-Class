// Unit tests for mageCastSpell, mageTakeDamage, warriorTakeDamage (issue #6)
//
// Rules these tests pin down:
//   - damage taken = damage - defense
//   - defense >= damage blocks everything: 0 taken, health unchanged
//   - health never drops below 0; the return value is what was really lost
//   - a spell costs SPELL_COST mana; with less than that nothing is cast

#include <assert.h>
#include <stdio.h>

#include "battle.h"

// ---------- take damage: same rules for both characters ----------
typedef int (*TakeDamageFn)(int *health, int defense, int damage);

static void check_normal_hit(TakeDamageFn takeDamage)
{
    int health = 50;
    assert(takeDamage(&health, 5, 20) == 15);
    assert(health == 35);
}

static void check_defense_blocks_all(TakeDamageFn takeDamage)
{
    int health = 50;
    assert(takeDamage(&health, 20, 20) == 0); // defense == damage
    assert(health == 50);
    assert(takeDamage(&health, 30, 20) == 0); // defense > damage
    assert(health == 50);
}

static void check_health_floor(TakeDamageFn takeDamage)
{
    int health = 10;
    assert(takeDamage(&health, 0, 25) == 10); // only 10 left to lose
    assert(health == 0);
    assert(takeDamage(&health, 0, 25) == 0);  // already at 0
    assert(health == 0);
}

static void check_zero_damage(TakeDamageFn takeDamage)
{
    int health = 40;
    assert(takeDamage(&health, 0, 0) == 0);
    assert(health == 40);
}

static void test_take_damage(void)
{
    TakeDamageFn fns[] = {mageTakeDamage, warriorTakeDamage};
    for (size_t i = 0; i < sizeof(fns) / sizeof(fns[0]); i++)
    {
        check_normal_hit(fns[i]);
        check_defense_blocks_all(fns[i]);
        check_health_floor(fns[i]);
        check_zero_damage(fns[i]);
    }
}

// ---------- mageCastSpell ----------
static void test_cast_with_plenty_of_mana(void)
{
    int mana = 50;
    assert(mageCastSpell(&mana, 30) == 30);
    assert(mana == 50 - SPELL_COST);
}

static void test_cast_with_exact_mana(void)
{
    int mana = SPELL_COST;
    assert(mageCastSpell(&mana, 30) == 30);
    assert(mana == 0);
}

static void test_cast_without_enough_mana(void)
{
    int mana = SPELL_COST - 1;
    assert(mageCastSpell(&mana, 30) == 0);
    assert(mana == SPELL_COST - 1); // nothing spent
}

static void test_cast_until_empty(void)
{
    int mana = 3 * SPELL_COST + 5;
    int casts = 0;
    while (mageCastSpell(&mana, 1) > 0)
    {
        casts++;
    }
    assert(casts == 3);
    assert(mana == 5);
}

int main(void)
{
    test_take_damage();
    test_cast_with_plenty_of_mana();
    test_cast_with_exact_mana();
    test_cast_without_enough_mana();
    test_cast_until_empty();
    puts("test_damage: all passed");
    return 0;
}
