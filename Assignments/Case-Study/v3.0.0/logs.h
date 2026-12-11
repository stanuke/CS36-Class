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
int printLogs(FILE *fp);

#endif // LOGS_H
