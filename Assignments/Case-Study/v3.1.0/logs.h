// Arena Battle: CSV logging
// logs.h: file names and prototypes for saving battle results

#ifndef LOGS_H
#define LOGS_H

#include <stdio.h>

#include "battle.h"

//---------- File names and header lines ----------
#define RESULTS_FILE "results.csv"
#define ROUNDS_FILE "rounds.csv"
#define RESULTS_HEADER "winner,loser,winnerHP,loserHP,rounds,bonusPts\n"
#define ROUNDS_HEADER "round,mageDamage,warriorDamage\n"
// Written in the winner column when nobody resigns
#define DRAW_NAME "draw"

//---------- Writing ----------
FILE *openLog(const char *path, const char *header);
int bonusPoints(int winnerHealth, int loserHealth);
void logBattle(FILE *fptr, BattleRound *logs, int rounds);
void logResult(FILE *fptr, Mage *m, Warrior *w, int rounds);

//---------- Reading ----------
int readTally(const char *path, const char *name);

/**
 * @brief Prints every saved battle as tables: one summary table from
 *        results.csv, then each battle's rounds from rounds.csv.
 * @param results Open results.csv (read mode), or NULL.
 * @param rounds  Open rounds.csv (read mode), or NULL to skip round tables.
 * @return Number of battles printed, or -1 if results is NULL.
 */
int printHistory(FILE *results, FILE *rounds);

#endif // LOGS_H
