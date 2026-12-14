// End screens (plan 4.5): the stalemate tea party in the window rolls the
// same cup as the terminal's teaParty() for the same seed and answers; the
// results page saves through finishBattle() like main() and fills the XP bars.
#include "combat.h"
#include "logs.h"
#include "screen_battle.h"
#include "xp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

// Neither can hurt the other: a stalemate before the first round.
static void stalemate(Mage *m, Warrior *w)
{
    *m = (Mage){0};
    *w = (Warrior){0};
    mageCreate(m, "Merlin", 100, 100, 3, 80);
    warriorCreate(w, "Conan", 120, 3, 80);
    giveStarterMoves(m, w);
}
static void stdin_from(const char *text)
{
    FILE *f = fopen("stdin.txt", "w");
    assert(f);
    fputs(text, f);
    fclose(f);
    assert(freopen("stdin.txt", "r", stdin));
}
static void keys(Game *g, const char *list)
{
    for (; *list; list++)
        game_key(g, *list == '\n' ? KEY_ENTER : *list == '>' ? KEY_RIGHT : *list);
}
// Fight over: banner, then the log, then ENTER to the end screen.
static void to_end(Game *g)
{
    game_tick(g);
    assert(g->ending == END_BANNER);
    keys(g, "\n\n");
    assert(g->screen == SCREEN_END);
}
// The window's tea party against teaParty() with the same answers.
static void same_tea(unsigned seed, char side, const char *terminal, const char *window)
{
    Mage m, tm;
    Warrior w, tw;
    stalemate(&tm, &tw);
    stalemate(&m, &w);
    assert(isStalemate(&m, &w));
    stdin_from(terminal);
    srand(seed);
    teaParty(&tm, &tw, side);
    int tnext = rand();

    int count = 0, cap = 4;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    srand(seed);
    game_init(&g, &m, &w, &count, &logs, &cap, side, "sprites");
    g.finished = 1; // only the tea here: no files
    to_end(&g);
    assert(g.end_phase == END_TEA_ASK);
    keys(&g, window);
    assert(rand() == tnext);
    assert(m.mHealth == tm.mHealth && w.wHealth == tw.wHealth);
    if (terminal[0] == 'y') // poisoned: the reveal, then the results
    {
        assert(g.end_phase == END_TEA_REVEAL && g.tea_poison >= 1 && g.tea_poison <= TEA_CUPS);
        assert(battleWinner(&m, &w) != 0);
        keys(&g, "\n");
    }
    assert(g.end_phase == END_RESULTS);
    game_close(&g);
    free(logs);
}
int main(void)
{
    mkdir("build", 0755);
    mkdir("build/end_tmp", 0755);
    assert(!chdir("build/end_tmp"));
    remove("results.csv");
    remove("rounds.csv");
    remove("profiles.csv");

    for (unsigned seed = 1; seed <= 8; seed++)
    {
        same_tea(seed, 0, "y\nm\n2\n", "ym2");
        same_tea(seed, 0, "y\nw\n3\n", "y>\n3"); // arrow to the warrior, ENTER
        same_tea(seed, 'M', "y\n1\n", "y1");
        same_tea(seed, 'W', "y\n2\n", ">>\n>\n"); // arrows + ENTER: Yes, then cup 2
        same_tea(seed, 'M', "n\n", "n");
    }

    // ESC backs out of the cup and side questions; ESC on the question is No.
    Mage m;
    Warrior w;
    stalemate(&m, &w);
    int count = 0, cap = 4;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    game_init(&g, &m, &w, &count, &logs, &cap, 0, "sprites");
    g.finished = 1;
    to_end(&g);
    keys(&g, "y");
    assert(g.end_phase == END_TEA_SIDE);
    keys(&g, "w");
    assert(g.end_phase == END_TEA_CUP && g.tea_side == 'W');
    keys(&g, "9");
    game_key(&g, KEY_ESC);
    assert(g.end_phase == END_TEA_SIDE);
    game_key(&g, KEY_ESC);
    assert(g.end_phase == END_TEA_ASK);
    game_key(&g, KEY_ESC);
    assert(g.end_phase == END_RESULTS && !dead(m.mHealth) && !dead(w.wHealth));
    game_close(&g);

    // A knockout: the results page saves like main() (finishBattle on a
    // copy gives the same fighters and files), then the XP bars fill.
    Mage m0 = {0};
    Warrior w0 = {0};
    mageCreate(&m0, "Merlin", 100, 100, 200, 5);
    warriorCreate(&w0, "Conan", 120, 25, 5);
    giveStarterMoves(&m0, &w0);
    m = m0;
    w = w0;
    count = 0;
    srand(4);
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    for (int i = 0; i < 200 && game_choice(&g) != FINISHED; i++)
        game_key(&g, game_busy(&g) ? ' ' : g.screen == SCREEN_REWARDS ? (g.levelup ? KEY_ENTER : '0')
                                                                       : '1');
    game_key(&g, ' ');
    assert(game_choice(&g) == FINISHED && battleWinner(&m, &w) == 'M');
    Mage mc = m;
    Warrior wc = w;
    BattleRound *copy = calloc(cap, sizeof *copy);
    memcpy(copy, logs, (size_t)cap * sizeof *copy);
    to_end(&g);
    assert(g.end_phase == END_RESULTS && g.finished && g.result.winner == 'M');
    assert(g.result.bonus == bonusPoints(mc.mHealth, wc.wHealth));
    assert(g.result.tally == readTally("results.csv", "Merlin") && g.result.tally > 0);
    FILE *f = fopen("profiles.csv", "r");
    assert(f);
    fclose(f);
    remove("results.csv");
    remove("rounds.csv");
    remove("profiles.csv");
    BattleResult r;
    finishBattle(copy, &mc, &wc, count, &r);
    assert(!memcmp(&mc, &m, sizeof m) && !memcmp(&wc, &w, sizeof w));
    assert(r.winner == g.result.winner && r.bonus == g.result.bonus && r.tally == g.result.tally);

    int level, xp;
    end_xp_shown(&g, 0, &level, &xp);
    assert(level == m0.level && xp == m0.exp_point); // starts where the fight began
    for (int i = 0; i < XP_FILL_TICKS / 2; i++)
        game_tick(&g);
    end_xp_shown(&g, 0, &level, &xp);
    assert(level * 1000 + xp > m0.level * 1000 + m0.exp_point);
    assert(level * 1000 + xp <= m.level * 1000 + m.exp_point);
    game_key(&g, KEY_ENTER); // fills the bars at once
    end_xp_shown(&g, 0, &level, &xp);
    assert(level == m.level && xp == m.exp_point && !g.done);
    end_xp_shown(&g, 1, &level, &xp);
    assert(level == w.level && xp == w.exp_point);
    game_key(&g, KEY_ENTER);
    assert(g.done);
    game_close(&g);
    free(copy);
    free(logs);
    printf("test_end: all passed\n");
    return 0;
}
