// Arena Battle: main program
//
// Parses argv (default SDL2 window, --no-gfx/--text for the terminal, or
// "history"), seeds rand() from $ARENA_SEED or the clock, sets up the
// fighters (terminal prompts with --no-gfx, the setup screen in the window),
// runs one turn-based battle,
// prints the report, appends it to the CSV logs and shows the bonus tally.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "battle.h"
#include "logs.h"
#include "present_sdl.h"
#include "profile.h"
#include "turn.h"
#include "xp.h"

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

static void printUsage(const char *prog)
{
    fprintf(stderr,
            "Usage: %s             [--windowed] [--lite] [--reduce-motion] [--random-arena]\n"
            "                          SDL2 graphics (default)\n"
            "       %s --no-gfx    play in text-only terminal mode\n"
            "       %s --text      alias for --no-gfx\n"
            "       %s history     show every saved battle\n",
            prog, prog, prog, prog);
}

int main(int argc, char *argv[])
{
    int use_gfx = 1;

    if (argc == 2 && strcmp(argv[1], "history") == 0)
    {
        return showHistory();
    }
    for (int i = 1; i < argc; i++)
    {
        if (!strcmp(argv[i], "--no-gfx") || !strcmp(argv[i], "--text"))
            use_gfx = 0;
        else if (!strcmp(argv[i], "--windowed"))
            options.windowed = 1;
        else if (!strcmp(argv[i], "--lite"))
            options.lite = 1;
        else if (!strcmp(argv[i], "--reduce-motion"))
            options.reduce_motion = 1; // no screen shake
        else if (!strcmp(argv[i], "--random-arena"))
            options.random_arena = 1; // seeded pick instead of by level
        else
        {
            printUsage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    // Same seed = same fight. ARENA_SEED=42 ./arena --no-gfx replays a battle exactly
    // (the UI tests rely on this); otherwise use the clock.
    const char *seed = getenv("ARENA_SEED");
    options.seed = seed ? (unsigned)strtoul(seed, NULL, 10) : (unsigned)time(NULL);
    srand(options.seed);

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

    int roundNum = 0;
    if (use_gfx)
    {
        // The window asks for the fighters itself (setup screen, or ARENA_AUTOSETUP=1).
        const char *frames_env = getenv("ARENA_GFX_FRAMES");
        int max_frames = frames_env != NULL ? atoi(frames_env) : 0;
        int rc = present_run_battle_window(m, w, &roundNum, &logs, &capacity, "sprites",
                                           max_frames);
        if (rc != 0)
        {
            free(m);
            free(w);
            free(logs);
            return rc < 0 ? EXIT_FAILURE : EXIT_SUCCESS; // 1: closed before the fight
        }
    }
    else
    {
        mageInit(m);
        warriorInit(w);
        giveStarterMoves(m, w);
        loadFighters(PROFILES_FILE, m, w); // level, XP and skills from earlier battles
        char playerSide = askPlayerSide(); // 'M', 'W', or 0 for auto-battle
        roundNum = simulateRounds(0, &logs, &capacity, m, w, playerSide);
    }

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

    // ---------- XP for the win, then save both profiles (issue #33) ----------
    awardWinXp(m, w);
    printXpBars(m, w);
    saveFighters(PROFILES_FILE, m, w);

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
