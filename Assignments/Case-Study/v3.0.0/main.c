// Arena Battle: main program

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "battle.h"
#include "logs.h"

int main(void)
{
    // Same seed = same fight. ARENA_SEED=42 ./arena replays a battle exactly
    // (the UI tests rely on this); otherwise use the clock.
    const char *seed = getenv("ARENA_SEED");
    srand(seed != NULL ? (unsigned)atoi(seed) : (unsigned)time(NULL));

    // calloc zeroes everything, so unused rounds and largestHit start at 0
    Mage *m = calloc(1, sizeof(Mage));
    Warrior *w = calloc(1, sizeof(Warrior));
    int capacity = MAX_ROUNDS;
    BattleRound *logs = calloc(capacity, sizeof(BattleRound));
    if (m == NULL || w == NULL || logs == NULL)
    {
        fprintf(stderr, "Out of memory.\n");
        free(m);
        free(w);
        free(logs);
        return EXIT_FAILURE;
    }

    mageInit(m);
    warriorInit(w);

    int roundNum = simulateRounds(0, &logs, &capacity, m, w);
    printBattleReport(logs, m, w, roundNum);

    // ---------- Save this battle ----------
    FILE *results = openLog(RESULTS_FILE, RESULTS_HEADER);
    FILE *rounds = openLog(ROUNDS_FILE, ROUNDS_HEADER);
    logResult(results, m, w, roundNum);
    logBattle(rounds, logs, roundNum);
    if (results != NULL)
    {
        fclose(results);
    }
    if (rounds != NULL)
    {
        fclose(rounds);
    }

    // ---------- Running tally across battles ----------
    char winner = battleWinner(m, w);
    if (winner != 0)
    {
        const char *name = (winner == 'M') ? m->mName : w->wName;
        printf("%s's bonus point tally: %d\n", name, readTally(RESULTS_FILE, name));
    }

    printf("\n=== Battle history (%s) ===\n", RESULTS_FILE);
    FILE *history = fopen(RESULTS_FILE, "r");
    printLogs(history);
    if (history != NULL)
    {
        fclose(history);
    }

    free(m);
    free(w);
    free(logs);

    return 0;
}
