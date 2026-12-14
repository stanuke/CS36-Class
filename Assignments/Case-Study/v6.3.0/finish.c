// Arena Battle: after the fight (report, saving, XP, bonus tally)

#include <stdio.h>

#include "finish.h"
#include "logs.h"
#include "profile.h"
#include "xp.h"

void finishBattle(BattleRound *logs, Mage *m, Warrior *w, int roundNum, BattleResult *out)
{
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

    // The winner's health before the win XP (a level-up would add to it).
    char winner = battleWinner(m, w);
    int bonus = winner == 'M'   ? bonusPoints(m->mHealth, w->wHealth)
                : winner == 'W' ? bonusPoints(w->wHealth, m->mHealth)
                                : 0;

    // ---------- XP for the win, then save both profiles (issue #33) ----------
    awardWinXp(m, w);
    printXpBars(m, w);
    saveFighters(PROFILES_FILE, m, w);

    // ---------- Running tally across battles ----------
    int tally = 0;
    if (winner != 0)
    {
        const char *name = (winner == 'M') ? m->mName : w->wName;
        tally = readTally(RESULTS_FILE, name);
        printf("%s's bonus point tally: %d\n", name, tally);
    }

    printf("\nRun \"./arena history\" to see every saved battle.\n");
    if (out != NULL)
    {
        *out = (BattleResult){winner, bonus, tally};
    }
}
