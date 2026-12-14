// Rest stop in the window (plan 4.4): the same seed gives the same fight as
// the terminal. A whole game is played in the window with scripted keys
// while its answers are recorded; the terminal then plays it with those
// answers on stdin, and both must end with identical fighters, round logs
// and rand() state. Side battles must carry their damage over exactly.
#include "combat.h"
#include "screen_battle.h"
#include "turn.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void make(Mage *m, Warrior *w)
{
    *m = (Mage){0};
    *w = (Warrior){0};
    mageCreate(m, "Merlin", 300, 200, 30, 5);
    warriorCreate(w, "Conan", 320, 25, 5);
    giveStarterMoves(m, w);
}
static void stdin_from(const char *text)
{
    FILE *f = fopen("build/rest_scene_stdin.txt", "w");
    assert(f);
    fputs(text, f);
    fclose(f);
    assert(freopen("build/rest_scene_stdin.txt", "r", stdin));
}
static char answers[8192];
static size_t used;
static int side_battles;
// Presses key and writes the same answer the terminal prompt would get.
static void answer(Game *g, int key)
{
    used += (size_t)snprintf(answers + used, sizeof answers - used, "%c\n", key);
    if (g->screen == SCREEN_REST && key == '2')
        side_battles++;
    game_key(g, key);
}
// Plays the window to the end of the fight; returns the rounds played.
static int window_game(unsigned seed, char side, Mage *m, Warrior *w, BattleRound **logs, int *cap)
{
    int count = 0;
    Game g;
    srand(seed);
    game_init(&g, m, w, &count, logs, cap, side, "sprites");
    for (int i = 0; i < 100000; i++)
    {
        game_tick(&g);
        Choice c = game_choice(&g);
        if (game_busy(&g) || (g.screen == SCREEN_REST && g.rest_scene))
            game_key(&g, ' '); // skip the playback; ENTER-like once it is over
        else if (g.screen == SCREEN_REWARDS && g.levelup)
            game_key(&g, KEY_ENTER);
        else if (g.screen == SCREEN_REWARDS)
            answer(&g, g.skills ? '1' : '0'); // learn the first skill, skip gear
        else if (g.screen == SCREEN_REST)
            answer(&g, '2'); // always the side battle
        else if (c == FINISHED)
            break;
        else if (c == ADVANCE)
            game_key(&g, ' ');
        else
        {
            // The first affordable move, as a number key.
            int ids[MAX_KNOWN_MOVES], n = side == 'M' ? knownMoves('M', m->moves, m->moveCount, ids)
                                                      : knownMoves('W', w->moves, w->moveCount, ids);
            int k = 0;
            while (getMove(ids[k])->cost > resourceOf(side, m, w))
                k++;
            assert(k < n);
            answer(&g, '1' + k);
        }
    }
    assert(game_choice(&g) == FINISHED);
    game_close(&g);
    return count;
}
static void same_game(unsigned seed, char side)
{
    Mage wm, tm;
    Warrior ww, tw;
    int wcap = 4, tcap = 4;
    BattleRound *wlogs = calloc(wcap, sizeof *wlogs), *tlogs = calloc(tcap, sizeof *tlogs);
    used = 0;
    answers[0] = '\0';
    make(&wm, &ww);
    int wrounds = window_game(seed, side, &wm, &ww, &wlogs, &wcap);
    int wnext = rand();

    make(&tm, &tw);
    stdin_from(answers);
    srand(seed);
    int trounds = simulateRounds(0, &tlogs, &tcap, &tm, &tw, side);
    int tnext = rand();
    // The terminal asked exactly what the window did. One exception: the
    // window asks a player warrior for its move before the round, the
    // terminal after the mage's turn, so not at all if the mage knocked it out.
    char left[16] = "";
    size_t k = fread(left, 1, sizeof left - 1, stdin);
    assert(k == 0 || (side == 'W' && dead(tw.wHealth) && k == 2 && left[1] == '\n'));

    assert(wrounds == trounds && wnext == tnext);
    assert(!memcmp(wlogs, tlogs, (size_t)wrounds * sizeof *wlogs));
    assert(!memcmp(&wm, &tm, sizeof wm) && !memcmp(&ww, &tw, sizeof ww));
    free(wlogs);
    free(tlogs);
}
// One rest stop on its own: the player's side battle, then (player mage) the
// AI warrior's stop that waited for it, against restStop() in the terminal.
static void one_stop(unsigned seed, char side)
{
    Mage m, tm;
    Warrior w, tw;
    make(&tm, &tw);
    tm.mHealth = 200;
    tw.wHealth = 260;
    m = tm;
    w = tw;

    stdin_from("2\n");
    srand(seed);
    restStop(REST_EVERY, side, &tm, &tw);
    int tnext = rand();

    int count = REST_EVERY, cap = 8;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    srand(seed);
    game_init(&g, &m, &w, &count, &logs, &cap, side, "sprites");
    if (side == 'W') // what step_one_round does before the player's turn
        doRestStop('M', chooseRest('M', side, &m, &w), &m, &w);
    g.rest = side == 'M' ? 2 : 1;
    game_tick(&g);
    assert(g.screen == SCREEN_REST);
    int before = side == 'M' ? m.mHealth : w.wHealth;
    game_key(&g, '2');
    assert(!g.rest && g.rest_scene && g.screen == SCREEN_REST);
    const RestTrace *t = &g.rest_trace;
    assert(t->cls == side && t->choice == REST_CHOICE_SIDE && t->healthBefore == before);
    assert(t->healthAfter == (side == 'M' ? m.mHealth : w.wHealth));
    // The playback ends where the fight did: both bars match the trace.
    int sum = 0;
    for (int i = 0; i < t->hitCount; i++)
        if (t->hits[i].byMonster)
            sum += t->hits[i].amount;
    assert(before - sum == t->healthAfter);
    game_key(&g, ' '); // skip
    assert(timeline_meters(&g.rest_seq, stage_slot(side)).hp == t->healthAfter);
    assert(timeline_meters(&g.rest_seq, !stage_slot(side)).hp == 0 || !t->won);
    game_key(&g, KEY_ENTER);
    game_tick(&g);
    assert(!g.rest_scene && g.screen != SCREEN_REST);
    assert(rand() == tnext);
    assert(!memcmp(&m, &tm, sizeof m) && !memcmp(&w, &tw, sizeof w));
    game_close(&g);
    free(logs);
}
int main(void)
{
    for (unsigned seed = 1; seed <= 6; seed++)
    {
        one_stop(seed, 'M');
        one_stop(seed, 'W');
    }
    for (unsigned seed = 1; seed <= 6; seed++)
    {
        same_game(seed, 'M');
        same_game(seed, 'W');
        same_game(seed, 0);
    }
    assert(side_battles > 0);
    printf("test_rest_scene: all passed (%d side battles)\n", side_battles);
    return 0;
}
