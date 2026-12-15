// Two-player (hotseat) mode: who counts as a person, and the window's turn order.
#include "screen_battle.h"
#include "turn.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void human_sides(void)
{
    assert(isHuman('M', SIDE_BOTH) && isHuman('W', SIDE_BOTH));
    assert(isHuman('M', 'M') && !isHuman('W', 'M'));
    assert(isHuman('W', 'W') && !isHuman('M', 'W'));
    assert(!isHuman('M', 0) && !isHuman('W', 0)); // auto-battle
}

static void fighters(Mage *m, Warrior *w)
{
    *m = (Mage){0};
    *w = (Warrior){0};
    mageCreate(m, "Merlin", 100, 100, 30, 5);
    warriorCreate(w, "Conan", 120, 25, 5);
    giveStarterMoves(m, w);
}

// Lets the round's playback finish so the router can hand the screen over.
static void settle(Game *g)
{
    for (int i = 0; i < 2000 && game_busy(g); i++)
        game_tick(g);
    game_tick(g);
}

// The mage's pick is held until the warrior picks; only then a round plays.
static void hotseat_turns(void)
{
    Mage m;
    Warrior w;
    fighters(&m, &w);
    int count = 0, cap = 8;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    game_init(&g, &m, &w, &count, &logs, &cap, SIDE_BOTH, "sprites");
    assert(g.hotseat && g.side == 'M' && !g.holding);

    assert(game_choice(&g) == PICK_MOVE);
    game_key(&g, '1');
    assert(g.holding && g.side == 'W' && count == 0); // nothing played yet
    assert(game_choice(&g) == PICK_MOVE);
    game_key(&g, '1');
    assert(!g.holding && count == 1); // both picked: round 1 played
    settle(&g);
    // After the round (and any offers) the mage is up again
    while (g.skills || g.items || g.levelup || g.rest || g.rest_scene)
    {
        game_key(&g, g.rest ? '1' : g.levelup ? KEY_ENTER : '0');
        settle(&g);
    }
    assert(g.side == 'M' && game_choice(&g) == PICK_MOVE);

    // Queued offers go to their own side in turn: mage first, then warrior.
    g.seats[0].skills = 1;
    g.seats[0].offers[0] = MOVE_FROST_SHARD;
    g.seats[1].items = 0;
    g.seats[1].skills = 1;
    g.seats[1].offers[0] = MOVE_RENDING_CUT;
    hotseat_next(&g);
    assert(g.side == 'M' && g.skills == 1 && g.offers[0] == MOVE_FROST_SHARD);
    int mageMoves = m.moveCount, warriorMoves = w.moveCount;
    game_key(&g, '1');
    assert(m.moveCount == mageMoves + 1);
    // the router hands the screen to the warrior's offer straight away
    assert(g.side == 'W' && g.skills == 1 && g.offers[0] == MOVE_RENDING_CUT);
    game_key(&g, '1');
    assert(w.moveCount == warriorMoves + 1);

    // A rest stop asks the mage, then the warrior.
    g.rest_queue = 2;
    hotseat_next(&g);
    assert(g.side == 'M' && g.rest == 1);
    g.rest = 0;
    hotseat_next(&g);
    assert(g.side == 'W' && g.rest == 1 && !g.rest_queue);
    g.rest = 0;
    hotseat_next(&g);
    assert(g.side == 'M'); // nothing left: next round, mage first

    game_close(&g);
    free(logs);
}

// A whole two-player fight played by keys reaches the end screens.
static void hotseat_game(void)
{
    srand(11);
    Mage m;
    Warrior w;
    fighters(&m, &w);
    int count = 0, cap = 8;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    game_init(&g, &m, &w, &count, &logs, &cap, SIDE_BOTH, "sprites");
    for (int i = 0; i < 20000 && !g.ending; i++)
    {
        int key = 0;
        if (game_busy(&g))
            key = ' ';
        else if (g.screen == SCREEN_REWARDS)
            key = g.levelup ? KEY_ENTER : '1';
        else if (g.screen == SCREEN_REST)
            key = g.rest_scene ? KEY_ENTER : '1';
        else if (game_choice(&g) == PICK_MOVE)
            key = '1';
        else
            key = ' ';
        game_key(&g, key);
        game_tick(&g);
    }
    assert(g.ending && count > 0);
    assert(g.side == 0); // the end shows both fighters, like auto-battle
    char buf[64];
    int color;
    game_outcome(&g, buf, sizeof buf, &color);
    assert(strstr(buf, "YOU") == NULL); // never "YOU WON": there are two of you
    game_close(&g);
    free(logs);
}

int main(void)
{
    // The window's end screens may save CSVs: keep them out of the game folder.
    mkdir("build", 0755);
    mkdir("build/two_player_tmp", 0755);
    assert(!chdir("build/two_player_tmp"));
    human_sides();
    hotseat_turns();
    hotseat_game();
    printf("test_two_player: all passed\n");
    return 0;
}
