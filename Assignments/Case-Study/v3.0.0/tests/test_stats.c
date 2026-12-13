// Unit tests for totalOf and biggestOf (issue #5)

#include <assert.h>
#include <stdio.h>

#include "battle.h"

// {round, mageDamage, warriorDamage}

static void test_totalOf_mage_and_warrior(void)
{
    BattleRound logs[MAX_ROUNDS] = {{0, 10, 4}, {1, 20, 6}, {2, 5, 1}};
    assert(totalOf(logs, 3, 'm') == 999); // intentional break to verify CI red check
    assert(totalOf(logs, 3, 'M') == 35); // case doesn't matter
    assert(totalOf(logs, 3, 'w') == 11);
    assert(totalOf(logs, 3, 'W') == 11);
    assert(totalOf(logs, 3, 'x') == 0);  // unknown character
}

static void test_totalOf_zero_rounds(void)
{
    // mage out of mana in round 2, warrior fully blocked in round 1
    BattleRound logs[MAX_ROUNDS] = {{0, 12, 0}, {1, 0, 8}, {2, 0, 8}};
    assert(totalOf(logs, 3, 'm') == 12);
    assert(totalOf(logs, 3, 'w') == 16);
}

static void test_totalOf_ignores_unplayed_rounds(void)
{
    BattleRound logs[MAX_ROUNDS] = {{0, 1, 1}, {1, 999, 999}};
    assert(totalOf(logs, 1, 'm') == 1);
    assert(totalOf(logs, 0, 'w') == 0);
}

static void test_biggestOf_first_round(void)
{
    BattleRound logs[MAX_ROUNDS] = {{0, 30, 25}, {1, 10, 5}, {2, 2, 1}};
    int mBig = 0, wBig = 0;
    biggestOf(logs, 3, &mBig, &wBig);
    assert(mBig == 30);
    assert(wBig == 25);
}

static void test_biggestOf_last_round(void)
{
    BattleRound logs[MAX_ROUNDS] = {{0, 1, 2}, {1, 3, 4}, {2, 40, 50}};
    int mBig = 0, wBig = 0;
    biggestOf(logs, 3, &mBig, &wBig);
    assert(mBig == 40);
    assert(wBig == 50);
}

static void test_biggestOf_tie(void)
{
    BattleRound logs[MAX_ROUNDS] = {{0, 15, 9}, {1, 15, 9}, {2, 7, 3}};
    int mBig = 0, wBig = 0;
    biggestOf(logs, 3, &mBig, &wBig);
    assert(mBig == 15);
    assert(wBig == 9);
}

static void test_biggestOf_all_zero(void)
{
    BattleRound logs[MAX_ROUNDS] = {{0}};
    int mBig = 0, wBig = 0;
    biggestOf(logs, MAX_ROUNDS, &mBig, &wBig);
    assert(mBig == 0 && wBig == 0);
}

int main(void)
{
    test_totalOf_mage_and_warrior();
    test_totalOf_zero_rounds();
    test_totalOf_ignores_unplayed_rounds();
    test_biggestOf_first_round();
    test_biggestOf_last_round();
    test_biggestOf_tie();
    test_biggestOf_all_zero();
    puts("test_stats: all passed");
    return 0;
}
