// Screen router (plan 4.1): a scripted game reaches every screen in order,
// title -> setup -> battle -> rewards -> rest -> end, through keys alone.
#include "combat.h"
#include "screen_battle.h"
#include "turn.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fighters(Mage *m, Warrior *w)
{
    *m = (Mage){.mName = "Merlin", .mHealth = 400, .maxHealth = 400, .mMana = 300,
                .maxMana = 300, .spellPower = 30, .defence = 5, .level = 1, .accuracy = 0.9,
                .dodgeChance = 0.2, .critChance = 0.05, .critDamage = 100};
    *w = (Warrior){.wName = "Conan", .wHealth = 400, .maxHealth = 400, .attack = 25,
                   .defence = 5, .stamina = 50, .maxStamina = 50, .level = 1, .accuracy = 1,
                   .dodgeChance = 0.05, .critChance = 0.05, .critDamage = 100};
    giveStarterMoves(m, w);
}
// The key a player would press on whatever is showing now.
static int next_key(Game *g)
{
    if (g->screen == SCREEN_REWARDS)
        return '1';
    if (g->screen == SCREEN_REST)
        return '2';
    if (g->screen != SCREEN_BATTLE || g->ending || game_busy(g))
        return KEY_ENTER;
    Choice c = game_choice(g);
    if (c != PICK_MOVE)
        return ' ';
    int ids[MAX_KNOWN_MOVES], n = knownMoves('M', g->m->moves, g->m->moveCount, ids);
    int pick = aiMoveFor('M', g->m, g->w);
    for (int i = 0; i < n; i++)
        if (ids[i] == pick)
            return '1' + i;
    return KEY_ENTER;
}
// Plays a whole game from the title; returns the screens seen, in first-seen order.
static int play(unsigned seed, Screen order[SCREEN_COUNT])
{
    Mage m;
    Warrior w;
    fighters(&m, &w);
    int count = 0, cap = 4, seen = 0, visited[SCREEN_COUNT] = {0};
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    srand(seed);
    game_open(&g, &m, &w, &count, &logs, &cap, 'M', "sprites", SCREEN_TITLE);
    for (int i = 0; i < 20000 && !g.done; i++)
    {
        if (!visited[g.screen])
        {
            visited[g.screen] = 1;
            order[seen++] = g.screen;
        }
        game_key(&g, next_key(&g));
        game_tick(&g);
    }
    assert(g.done && !g.quit && !g.aborted);
    game_close(&g);
    free(logs);
    return seen;
}
int main(void)
{
    Screen order[SCREEN_COUNT];
    int found = 0;
    for (unsigned seed = 1; seed < 40 && !found; seed++)
    {
        int seen = play(seed, order);
        found = seen == SCREEN_COUNT;
    }
    assert(found);
    const Screen want[SCREEN_COUNT] = {SCREEN_TITLE,   SCREEN_SETUP, SCREEN_BATTLE,
                                       SCREEN_REWARDS, SCREEN_REST,  SCREEN_END};
    assert(!memcmp(order, want, sizeof want));

    // ESC on the title closes the window with nothing to save; ESC on setup goes back.
    Mage m;
    Warrior w;
    fighters(&m, &w);
    int count = 0, cap = 4;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    game_open(&g, &m, &w, &count, &logs, &cap, 'M', "sprites", SCREEN_TITLE);
    assert(!g.staged);
    game_key(&g, KEY_ENTER);
    assert(g.screen == SCREEN_SETUP);
    game_key(&g, KEY_ESC);
    assert(g.screen == SCREEN_TITLE && !g.done);
    game_key(&g, KEY_ESC);
    assert(g.done && g.aborted && !count);
    game_close(&g);

    // An offer hands the screen to rewards, the rest stop to its screen, and
    // both give it back to the battle once taken.
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    assert(g.screen == SCREEN_BATTLE && g.staged);
    g.skills = 1;
    g.offers[0] = MOVE_FROST_SHARD;
    g.rest = 1;
    game_tick(&g);
    assert(g.screen == SCREEN_REWARDS);
    game_key(&g, '0');
    assert(g.screen == SCREEN_REST);
    game_key(&g, 'p'); // the pause menu opens over the rest stop too
    assert(g.paused && g.screen == SCREEN_REST);
    game_key(&g, '3'); // End battle: back to the battle for the banner
    assert(g.screen == SCREEN_BATTLE && g.ending == END_BANNER);
    game_close(&g);
    free(logs);
    printf("test_screens: all passed\n");
    return 0;
}
