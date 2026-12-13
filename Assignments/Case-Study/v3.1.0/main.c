// Arena Battle: main program

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "battle.h"
#include "logs.h"

// ./arena history: show every saved battle as tables, read from the CSV files.
static int showHistory(void)
{
    FILE *results = fopen(RESULTS_FILE, "r");
    FILE *rounds = fopen(ROUNDS_FILE, "r"); // NULL is fine: no round tables
    if (printHistory(results, rounds) <= 0) // -1 no file, 0 no rows
    {
        printf("No battles yet. Play one with ./arena, then run ./arena history.\n");
    }
    if (results != NULL)
    {
        fclose(results);
    }
    if (rounds != NULL)
    {
        fclose(rounds);
    }
    return EXIT_SUCCESS;
}

int main(int argc, char *argv[])
{
    // argv[0] is the program name; argv[1] is the first word typed after it.
    if (argc == 2 && strcmp(argv[1], "history") == 0)
    {
        return showHistory();
    }
    if (argc != 1)
    {
        fprintf(stderr, "Usage: %s            play a battle\n"
                        "       %s history    show every saved battle\n",
                argv[0], argv[0]);
        return EXIT_FAILURE;
    }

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

    printf("\nRun \"./arena history\" to see every saved battle.\n");

    free(m);
    free(w);
    free(logs);

    return 0;
}
