// Case Study 1
// Arena Battle: main program

#include <stdlib.h>

#include "battle.h"

int main(void)
{
    // Struct character initalization
    Mage *m = malloc(sizeof(Mage));
    Warrior *w = malloc(sizeof(Warrior));
    mageInit(m);
    warriorInit(w);

    // int roundCounter
    int roundNum = 0;

    BattleRound *logs = malloc(sizeof(BattleRound) * MAX_ROUNDS);

    simulateRounds(roundNum, logs, m, w);
    printBattleReport(logs, m, w, roundNum);

    free(m);
    free(w);
    free(logs);

    return 0;
}
