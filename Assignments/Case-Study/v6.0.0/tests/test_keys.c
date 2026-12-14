#include "screen_battle.h"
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
    SDL_Quit();
}
#else
int main(void) { return 0; }
#endif
