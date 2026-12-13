// Arena Battle: CSV logging (issue #2, item 6)
//
// After every battle, save the result to a CSV file so results persist
// between runs. The winner earns bonus points equal to 2x the difference
// in health, and keeps a running tally across battles.
//
// Files written:
//   results.csv  one row per battle:  winner,loser,winnerHP,loserHP,rounds,bonusPts
//   rounds.csv   one row per round:   round,mageDamage,warriorDamage

#include <stdio.h>
#include <string.h>

#include "logs.h"

/**
 * @brief Opens a CSV file for adding rows, writing the header line
 *        only if the file is new or empty.
 * @param path   File name, e.g. RESULTS_FILE.
 * @param header Column names line, e.g. RESULTS_HEADER.
 * @return Open FILE pointer, or NULL if it couldn't be opened.
 */
FILE *openLog(const char *path, const char *header)
{
    // "a" creates the file if needed and adds to the end; "w" would erase
    // every earlier battle.
    FILE *fptr = fopen(path, "a");
    if (fptr == NULL)
    {
        perror(path);
        return NULL;
    }

    // Where the end of the file is tells us how big it is: 0 means empty.
    if (fseek(fptr, 0, SEEK_END) == 0 && ftell(fptr) == 0)
    {
        fputs(header, fptr);
    }
    return fptr;
}

/**
 * @brief Bonus points for the winner: 2x the difference in health.
 * @return Bonus points (never negative).
 */
int bonusPoints(int winnerHealth, int loserHealth)
{
    int diff = winnerHealth - loserHealth;
    return diff > 0 ? 2 * diff : 0;
}

/**
 * @brief Appends one row per round played to rounds.csv.
 * @param rounds Number of rounds actually played (simulateRounds' return).
 */
void logBattle(FILE *fptr, BattleRound *logs, int rounds)
{
    if (fptr == NULL || logs == NULL)
    {
        return;
    }
    for (int i = 0; i < rounds; i++)
    {
        fprintf(fptr, "%d,%d,%d\n", i + 1, logs[i].mageDamage, logs[i].warriorDamage);
    }
}

/**
 * @brief Appends the battle result (winner, loser, bonus) to results.csv.
 *        A draw is written with DRAW_NAME as the winner, the two fighters
 *        as "mage/warrior" in the loser column, and 0 bonus points.
 * @param rounds Number of rounds played.
 */
void logResult(FILE *fptr, Mage *m, Warrior *w, int rounds)
{
    if (fptr == NULL)
    {
        return;
    }

    switch (battleWinner(m, w))
    {
    case 'M':
        fprintf(fptr, "%s,%s,%d,%d,%d,%d\n",
                m->mName, w->wName, m->mHealth, w->wHealth, rounds,
                bonusPoints(m->mHealth, w->wHealth));
        break;
    case 'W':
        fprintf(fptr, "%s,%s,%d,%d,%d,%d\n",
                w->wName, m->mName, w->wHealth, m->mHealth, rounds,
                bonusPoints(w->wHealth, m->mHealth));
        break;
    default:
        fprintf(fptr, "%s,%s/%s,%d,%d,%d,%d\n",
                DRAW_NAME, m->mName, w->wName, m->mHealth, w->wHealth, rounds, 0);
        break;
    }
}

/**
 * @brief Reads results.csv and adds up every bonusPts the given
 *        name has earned as a winner (the "active tally").
 * @return Total bonus points, or 0 if the file doesn't exist yet.
 */
int readTally(const char *path, const char *name)
{
    FILE *fptr = fopen(path, "r");
    if (fptr == NULL)
    {
        return 0; // no battles logged yet
    }

    char line[128];
    int tally = 0;

    // skip the header line
    if (fgets(line, sizeof(line), fptr) == NULL)
    {
        fclose(fptr);
        return 0;
    }

    while (fgets(line, sizeof(line), fptr) != NULL)
    {
        char winner[MAX_LENGTH];
        char loser[2 * MAX_LENGTH];
        int winnerHP, loserHP, rounds, bonus;

        // %[^,] stops at the comma; %s would swallow the whole line
        int parsed = sscanf(line, "%19[^,],%39[^,],%d,%d,%d,%d",
                            winner, loser, &winnerHP, &loserHP, &rounds, &bonus);
        if (parsed == 6 && strcmp(winner, name) == 0)
        {
            tally += bonus;
        }
    }

    fclose(fptr);
    return tally;
}

// One row of results.csv
typedef struct
{
    char winner[MAX_LENGTH];
    char loser[2 * MAX_LENGTH]; // a draw stores "mage/warrior" here
    int winnerHP;
    int loserHP;
    int rounds;
    int bonus;
} ResultRow;

// Reads the next valid row; skips lines that don't parse. 1 = got one, 0 = end.
static int nextResult(FILE *fp, ResultRow *r)
{
    char line[128];
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (sscanf(line, "%19[^,],%39[^,],%d,%d,%d,%d", r->winner, r->loser,
                   &r->winnerHP, &r->loserHP, &r->rounds, &r->bonus) == 6)
        {
            return 1;
        }
    }
    return 0;
}

#define SUMMARY_LINE "+-----+---------------------+---------------------+-----------+----------+--------+-------+\n"
#define ROUNDS_LINE "+-------+-------------+----------------+\n"

static void printSummaryTable(FILE *results)
{
    ResultRow r;
    int n = 0;

    printf(SUMMARY_LINE);
    printf("| %-3s | %-19s | %-19s | %-9s | %-8s | %-6s | %-5s |\n",
           "#", "Winner", "Loser", "Winner HP", "Loser HP", "Rounds", "Bonus");
    printf(SUMMARY_LINE);
    while (nextResult(results, &r))
    {
        printf("| %-3d | %-19.19s | %-19.19s | %-9d | %-8d | %-6d | %-5d |\n",
               ++n, r.winner, r.loser, r.winnerHP, r.loserHP, r.rounds, r.bonus);
    }
    printf(SUMMARY_LINE);
}

// Prints the next `count` rows of rounds.csv as one battle's table.
static void printRoundTable(FILE *rounds, int count)
{
    char line[128];
    int mageTotal = 0;
    int warriorTotal = 0;

    printf(ROUNDS_LINE);
    printf("| %-5s | %-11s | %-14s |\n", "Round", "Mage dmg", "Warrior dmg");
    printf(ROUNDS_LINE);
    for (int i = 0; i < count && fgets(line, sizeof(line), rounds) != NULL; i++)
    {
        int round, mageDamage, warriorDamage;
        if (sscanf(line, "%d,%d,%d", &round, &mageDamage, &warriorDamage) == 3)
        {
            printf("| %-5d | %-11d | %-14d |\n", round, mageDamage, warriorDamage);
            mageTotal += mageDamage;
            warriorTotal += warriorDamage;
        }
    }
    printf(ROUNDS_LINE);
    printf("| %-5s | %-11d | %-14d |\n", "Total", mageTotal, warriorTotal);
    printf(ROUNDS_LINE);
}

/** See logs.h. */
int printHistory(FILE *results, FILE *rounds)
{
    if (results == NULL)
    {
        return -1;
    }

    char header[128];
    if (fgets(header, sizeof(header), results) == NULL)
    {
        return 0; // empty file: no battles
    }
    long firstRow = ftell(results); // where the data starts, to read it twice

    printf("\n=================== Battle History (%s) ===================\n", RESULTS_FILE);
    printSummaryTable(results);

    // rounds.csv has no battle number: battle N owns the next `rounds` rows,
    // in the same order the battles appear in results.csv.
    if (rounds != NULL && fgets(header, sizeof(header), rounds) == NULL)
    {
        rounds = NULL;
    }

    fseek(results, firstRow, SEEK_SET);
    ResultRow r;
    int n = 0;
    while (nextResult(results, &r))
    {
        n++;
        if (rounds == NULL)
        {
            continue;
        }
        if (strcmp(r.winner, DRAW_NAME) == 0)
        {
            printf("\nBattle %d: draw (%s), %d rounds\n", n, r.loser, r.rounds);
        }
        else
        {
            printf("\nBattle %d: %s beat %s, %d rounds\n", n, r.winner, r.loser, r.rounds);
        }
        if (r.rounds > 0)
        {
            printRoundTable(rounds, r.rounds);
        }
        else
        {
            printf("(ended before any blows: tea party or nuke)\n");
        }
    }
    return n;
}
