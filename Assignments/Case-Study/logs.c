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

/**
 * @brief Copies an open file to the screen, character by character.
 * @return 0 on success, 1 if fp is NULL.
 */
int printLogs(FILE *fp)
{
    if (fp == NULL)
    {
        fprintf(stderr, "printLogs: no file to print\n");
        return 1;
    }

    int c; // int, not char, so EOF (-1) can't be mistaken for a real byte
    while ((c = fgetc(fp)) != EOF)
    {
        putchar(c);
    }
    return 0;
}
