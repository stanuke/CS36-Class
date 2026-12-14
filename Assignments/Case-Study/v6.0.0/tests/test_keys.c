#include "screen_battle.h"
#include "rest.h"
#include <assert.h>
#include <stdlib.h>
#if defined(__has_include) && __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
static void key(Game *g, int key)
{
    SDL_Event e = {.type = SDL_KEYDOWN};
    e.key.keysym.sym = key;
    assert(SDL_PushEvent(&e) == 1);
    app_poll(g, NULL);
}
// Skill, gear and rest offers: number keys, 0 to skip, arrows + ENTER on cards.
static void offers(void)
{
    Mage m = {.mName = "Merlin", .mHealth = 50, .maxHealth = 100, .mMana = 40, .maxMana = 40,
              .spellPower = 20, .level = 3, .accuracy = 1};
    Warrior w = {.wName = "Conan", .wHealth = 100, .maxHealth = 100, .attack = 20,
                 .accuracy = 1};
    giveStarterMoves(&m, &w);
    int count = 0, cap = 8, moves = m.moveCount;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");

    g.skills = 2;
    g.offers[0] = MOVE_FROST_SHARD;
    g.offers[1] = MOVE_EMBER_LASH;
    assert(game_choice(&g) == PICK_SKILL);
    key(&g, '3'); // only two offers: no third card to take, and no move is played
    assert(g.skills == 2 && !count && m.moveCount == moves);
    key(&g, SDLK_RIGHT);
    assert(g.cursor == 1);
    key(&g, SDLK_RIGHT);
    assert(g.cursor == 2); // the Skip card
    key(&g, SDLK_LEFT);
    key(&g, SDLK_RETURN);
    assert(!g.skills && !g.cursor && m.moveCount == moves + 1 &&
           m.moves[moves] == MOVE_EMBER_LASH && !count);

    g.skills = 1;
    g.offers[0] = MOVE_FROST_SHARD;
    key(&g, '0');
    assert(!g.skills && m.moveCount == moves + 1);
    g.skills = 1;
    key(&g, 'd');
    key(&g, SDLK_KP_ENTER); // ENTER on the Skip card skips too
    assert(!g.skills && m.moveCount == moves + 1);
    g.skills = 1;
    key(&g, '1');
    assert(!g.skills && m.moveCount == moves + 2 && m.moves[moves + 1] == MOVE_FROST_SHARD);

    int staff = findGearByName("Crystal Wand"), coat = findGearByName("Mithril Coat");
    g.items = 2;
    g.gear[0] = staff;
    g.gear[1] = coat;
    assert(game_choice(&g) == PICK_GEAR);
    key(&g, '2');
    assert(!g.items && m.gear[SLOT_ARMOR] == coat && m.gear[SLOT_WEAPON] == GEAR_NONE);
    g.items = 1;
    g.gear[0] = staff;
    key(&g, '0');
    assert(!g.items && m.gear[SLOT_WEAPON] == GEAR_NONE);
    g.items = 1;
    key(&g, SDLK_RETURN);
    assert(m.gear[SLOT_WEAPON] == staff);

    g.rest = 1;
    assert(game_choice(&g) == PICK_REST);
    key(&g, '0'); // the rest stop has no skip
    key(&g, '3');
    assert(g.rest && m.mHealth == 50);
    key(&g, SDLK_RIGHT);
    key(&g, SDLK_LEFT);
    key(&g, SDLK_RETURN);
    assert(!g.rest && m.mHealth == restHeal(50, 100));
    assert(game_choice(&g) == PICK_MOVE && !count);
    game_close(&g);
    free(logs);
}
static void fighters(Mage *m, Warrior *w)
{
    *m = (Mage){.mName = "Merlin", .mHealth = 100, .maxHealth = 100, .mMana = 60, .maxMana = 60,
                .spellPower = 20, .accuracy = 1};
    *w = (Warrior){.wName = "Conan", .wHealth = 100, .maxHealth = 100, .attack = 20,
                   .accuracy = 1};
    giveStarterMoves(m, w);
}
// Pause menu (plan 3.1): every option, number keys never reach the cards, and
// the battle comes back exactly as it was.
static void pause_menu(void)
{
    Mage m;
    Warrior w;
    fighters(&m, &w);
    int count = 0, cap = 8;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    key(&g, SDLK_RIGHT);
    game_tick(&g);
    int tick = g.tick;
    key(&g, SDLK_ESCAPE);
    assert(g.paused && g.menu == MENU_RESUME && !g.done);
    for (int i = 0; i < 5; i++)
        game_tick(&g);
    assert(g.tick == tick); // animations freeze
    key(&g, SDLK_DOWN);
    assert(g.menu == MENU_LOG && g.cursor == 1);
    key(&g, '2');
    key(&g, SDLK_RETURN);
    key(&g, '9');
    key(&g, 'q');
    assert(g.paused && !count && !g.done && g.cursor == 1);
    key(&g, '1'); // Resume
    assert(!g.paused && g.cursor == 1 && !count && m.mMana == 60);
    game_tick(&g);
    assert(g.tick == tick + 1);
    key(&g, 'p');
    assert(g.paused);
    key(&g, SDLK_ESCAPE); // ESC again resumes too
    assert(!g.paused && !g.done);
    key(&g, 'p');
    key(&g, 'p');
    assert(!g.paused);

    // The menu also opens over an offer and leaves it waiting.
    g.skills = 1;
    g.offers[0] = MOVE_FROST_SHARD;
    g.cursor = 0;
    int moves = m.moveCount;
    key(&g, SDLK_RIGHT);
    key(&g, 'p');
    key(&g, '0');
    key(&g, SDLK_UP);
    key(&g, SDLK_UP);
    key(&g, SDLK_UP);
    assert(g.menu == MENU_LOG);
    key(&g, SDLK_UP);
    key(&g, SDLK_RETURN);
    assert(!g.paused && g.skills == 1 && g.cursor == 1 && m.moveCount == moves);
    g.skills = 0;
    g.cursor = 0;

    // 4 Quit asks first: 2, ESC and ENTER on No all go back to the menu.
    key(&g, SDLK_ESCAPE);
    key(&g, '4');
    assert(g.confirm && !g.yes && g.paused);
    key(&g, '2');
    assert(!g.confirm && g.paused && !g.done);
    key(&g, '4');
    key(&g, SDLK_ESCAPE);
    assert(!g.confirm && g.paused);
    key(&g, '4');
    key(&g, SDLK_RETURN);
    assert(!g.confirm && g.paused && !g.done && g.menu == MENU_QUIT);
    for (int i = 0; i < MENU_COUNT; i++)
        key(&g, 's');
    assert(g.menu == MENU_QUIT);
    key(&g, SDLK_RETURN);
    assert(g.confirm);
    key(&g, SDLK_LEFT);
    assert(g.yes);
    key(&g, SDLK_RETURN);
    assert(g.done && g.quit && !count);
    game_close(&g);

    // 3 End battle stops the fight like ESC used to, with no quit.
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    key(&g, 'p');
    key(&g, '3');
    assert(g.done && !g.quit && !count);
    game_close(&g);

    // 4 then 1 quits; Q alone never does.
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    key(&g, 'q');
    assert(!g.done && !g.paused);
    key(&g, SDLK_ESCAPE);
    key(&g, '4');
    key(&g, '1');
    assert(g.done && g.quit && !count);
    game_close(&g);

    // Closing the window ends the fight even with the menu open.
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    key(&g, 'p');
    SDL_Event quit = {.type = SDL_QUIT};
    assert(SDL_PushEvent(&quit) == 1);
    app_poll(&g, NULL);
    assert(g.done && !count);
    game_close(&g);
    free(logs);
}
int main(void)
{
    assert(!SDL_Init(SDL_INIT_EVENTS));
    srand(42);
    Mage m = {.mName = "Merlin",
              .mHealth = 100,
              .mMana = 10,
              .spellPower = 20,
              .moveCount = 9,
              .accuracy = 1};
    Warrior w = {.wName = "Conan", .wHealth = 100, .attack = 20, .accuracy = 1};
    for (int i = 0; i < 9; i++)
        m.moves[i] = i;
    int count = 0, cap = 8;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    key(&g, SDLK_RIGHT);
    assert(g.cursor == 1);
    key(&g, SDLK_RETURN);
    assert(!count);
    key(&g, 'e');
    assert(g.cursor == 4);
    key(&g, 'q');
    assert(!g.done && g.cursor == 0);
    key(&g, 's');
    assert(g.cursor == 2);
    key(&g, SDLK_UP);
    assert(!g.cursor);
    key(&g, '1');
    assert(count == 1);
    game_close(&g);
    free(logs);
    offers();
    pause_menu();
    SDL_Quit();
}
#else
int main(void) { return 0; }
#endif
