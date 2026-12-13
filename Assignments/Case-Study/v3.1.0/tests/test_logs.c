// Tests for logs.c and the battle helpers it depends on.

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "battle.h"
#include "logs.h"

#define TEST_RESULTS "tests/tmp_results.csv"
#define TEST_ROUNDS "tests/tmp_rounds.csv"

static void testBonusPoints(void)
{
    assert(bonusPoints(50, 10) == 80);
    assert(bonusPoints(10, 10) == 0);
    assert(bonusPoints(5, 40) == 0); // never negative
}

static void testBattleWinner(void)
{
    Mage m = {.mHealth = 40};
    Warrior w = {.wHealth = RESIGN_HEALTH}; // exactly at resign line = lost
    assert(battleWinner(&m, &w) == 'M');
    w.wHealth = 40;
    m.mHealth = 3;
    assert(battleWinner(&m, &w) == 'W');
    m.mHealth = 40;
    assert(battleWinner(&m, &w) == 0);
}

static void testTotalsUseRoundsPlayed(void)
{
    BattleRound logs[MAX_ROUNDS] = {{0, 5, 7}, {1, 9, 2}, {2, 100, 100}};
    assert(totalOf(logs, 2, 'm') == 14);
    assert(totalOf(logs, 2, 'W') == 9);
    int mBig = 0, wBig = 0;
    biggestOf(logs, 2, &mBig, &wBig);
    assert(mBig == 9 && wBig == 7);
}

static void testLogAndTally(void)
{
    remove(TEST_RESULTS);
    remove(TEST_ROUNDS);

    // file doesn't exist yet: tally is 0, not an error
    assert(readTally(TEST_RESULTS, "Gandalf") == 0);

    Mage m = {.mName = "Gandalf", .mHealth = 60};
    Warrior w = {.wName = "Conan", .wHealth = 10};

    for (int battle = 0; battle < 2; battle++)
    {
        FILE *f = openLog(TEST_RESULTS, RESULTS_HEADER);
        assert(f != NULL);
        logResult(f, &m, &w, 4);
        fclose(f);
    }
    // a draw must not count toward anyone's tally
    w.wHealth = 50;
    FILE *f = openLog(TEST_RESULTS, RESULTS_HEADER);
    logResult(f, &m, &w, MAX_ROUNDS);
    fclose(f);

    assert(readTally(TEST_RESULTS, "Gandalf") == 2 * 100);
    assert(readTally(TEST_RESULTS, "Conan") == 0);

    // header written exactly once across reopens
    f = fopen(TEST_RESULTS, "r");
    char line[128];
    int headers = 0, rows = 0;
    while (fgets(line, sizeof(line), f) != NULL)
    {
        if (strcmp(line, RESULTS_HEADER) == 0)
            headers++;
        else
            rows++;
    }
    fclose(f);
    assert(headers == 1 && rows == 3);

    BattleRound logs[MAX_ROUNDS] = {{0, 5, 7}, {1, 9, 2}};
    f = openLog(TEST_ROUNDS, ROUNDS_HEADER);
    logBattle(f, logs, 2);
    fclose(f);
    f = fopen(TEST_ROUNDS, "r");
    char buf[256] = {0};
    fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    assert(strcmp(buf, ROUNDS_HEADER "1,5,7\n2,9,2\n") == 0);

    assert(printHistory(NULL, NULL) == -1);

    // two battles: 2 rounds then 1 round
    f = fopen(TEST_RESULTS, "w");
    fputs(RESULTS_HEADER "Ann,Bob,40,5,2,70\n" DRAW_NAME ",Ann/Bob,0,0,1,0\n", f);
    fclose(f);
    f = fopen(TEST_ROUNDS, "w");
    fputs(ROUNDS_HEADER "1,5,7\n2,9,2\n1,0,0\n", f);
    fclose(f);
    FILE *res = fopen(TEST_RESULTS, "r");
    FILE *rnd = fopen(TEST_ROUNDS, "r");
    assert(printHistory(res, rnd) == 2);
    fclose(res);
    fclose(rnd);

    remove(TEST_RESULTS);
    remove(TEST_ROUNDS);
}

int main(void)
{
    testBonusPoints();
    testBattleWinner();
    testTotalsUseRoundsPlayed();
    testLogAndTally();
    printf("test_logs: all passed\n");
    return 0;
}
