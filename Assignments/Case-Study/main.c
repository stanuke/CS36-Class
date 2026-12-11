// Arena Battle: main program

#include <stdio.h>
#include <stdlib.h>

#include "battle.h"
#include "logs.h"

int main(void)
{
    // calloc zeroes everything, so unused rounds and largestHit start at 0
    Mage *m = calloc(1, sizeof(Mage));
    Warrior *w = calloc(1, sizeof(Warrior));
    BattleRound *logs = calloc(MAX_ROUNDS, sizeof(BattleRound));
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

    int roundNum = simulateRounds(0, logs, m, w);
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
