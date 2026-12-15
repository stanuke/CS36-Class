// Arena Battle: the window's screen router (plan 4.1)
//
// One Game runs the whole window. g->screen says which screen gets the keys,
// the 60 Hz ticks and the drawing: title -> setup -> battle, the battle hands
// off to rewards (skill and gear offers) and the rest stop and gets the
// screen back, and the fight ends on the end screen.

#include "screen_battle.h"

// The battle pauses for an offer or the rest stop once its round has played out.
static void route(Game *g)
{
    if (g->screen == SCREEN_REWARDS && !g->skills && !g->items && !g->levelup)
        g->screen = SCREEN_BATTLE;
    if (g->screen == SCREEN_REST && !g->rest && !g->rest_scene)
        g->screen = SCREEN_BATTLE;
    if (g->screen != SCREEN_BATTLE || g->ending || g->paused || g->log_open || game_busy(g))
        return;
    hotseat_next(g); // two players: whose turn at the screen it is now
    // A level-up on the last round shows on the end screen instead.
    if (g->skills || g->items || (g->levelup && game_choice(g) != FINISHED))
        g->screen = SCREEN_REWARDS;
    else if (g->rest || g->rest_scene)
        g->screen = SCREEN_REST;
}
void game_key(Game *g, int key)
{
    route(g);
    switch (g->screen)
    {
    case SCREEN_TITLE:
        title_key(g, key);
        break;
    case SCREEN_SETUP:
        setup_key(g, key);
        break;
    case SCREEN_REWARDS:
        rewards_key(g, key);
        break;
    case SCREEN_REST:
        rest_key(g, key);
        break;
    case SCREEN_END:
        end_key(g, key);
        break;
    default:
        battle_key(g, key);
        break;
    }
    route(g);
}
void game_text(Game *g, const char *text)
{
    if (g->screen == SCREEN_SETUP)
        setup_text(g, text);
}
// ARENA_AUTOSETUP=1: the key a watcher would press next, or 0 to let time run.
// SPACE plays each round and skips its playback, so a headless run ends quickly.
static int autoplay_key(Game *g)
{
    if (g->screen == SCREEN_END && g->end_phase == END_TEA_ASK)
        return 'n'; // a stalemate ends in peace
    if (g->log_open || g->screen == SCREEN_END || g->screen < SCREEN_BATTLE)
        return KEY_ENTER;
    if (g->screen == SCREEN_REWARDS)
        return '0';
    if (g->screen == SCREEN_REST)
        return g->rest_scene ? KEY_ENTER : '1';
    if (g->ending || game_busy(g) || game_choice(g) == ADVANCE)
        return ' ';
    return 0;
}
void game_tick(Game *g)
{
    route(g);
    int key = g->autoplay && !g->done ? autoplay_key(g) : 0;
    if (key)
        game_key(g, key);
    switch (g->screen)
    {
    case SCREEN_TITLE:
        g->tick++;
        break;
    case SCREEN_SETUP:
        setup_tick(g);
        break;
    case SCREEN_REWARDS:
        rewards_tick(g);
        break;
    case SCREEN_REST:
        rest_tick(g);
        break;
    case SCREEN_END:
        end_tick(g);
        break;
    default:
        battle_tick(g);
        break;
    }
    route(g);
}
void game_draw(Game *g, Framebuffer *fb)
{
    route(g);
    switch (g->screen)
    {
    case SCREEN_TITLE:
        title_draw(g, fb);
        break;
    case SCREEN_SETUP:
        setup_draw(g, fb);
        break;
    case SCREEN_REWARDS:
        rewards_draw(g, fb);
        break;
    case SCREEN_REST:
        rest_draw(g, fb);
        break;
    case SCREEN_END:
        end_draw(g, fb);
        break;
    default:
        battle_draw(g, fb);
        break;
    }
}
