#ifndef SCREEN_BATTLE_H
#define SCREEN_BATTLE_H
#include "events.h"
#include "gear.h"
#include "skills.h"
#include "stage.h"
#include "layout.h"
enum
{
    KEY_UP = 256,
    KEY_DOWN,
    KEY_LEFT,
    KEY_RIGHT,
    KEY_PGUP,
    KEY_PGDN,
    KEY_ENTER = 13,
    KEY_ESC = 27
};
typedef enum
{
    PICK_MOVE,
    PICK_SKILL,
    PICK_GEAR,
    PICK_REST,
    ADVANCE,
    FINISHED
} Choice;
typedef struct
{
    Mage *m;
    Warrior *w;
    BattleRound **rounds;
    int *count, *capacity;
    char side;
    Stage stage;
    int tick, cursor, done;
    // Pause menu (plan 3.1): open flag, highlighted row 0-3, the quit
    // confirmation and whether its cursor is on Yes. quit = closed without
    // the end sequence.
    int paused, menu, confirm, yes, quit;
    int offers[MAX_OFFERS], skills, gear[MAX_GEAR_OFFERS], items, rest;
    EventQueue events;
} Game;
void game_init(Game *g, Mage *m, Warrior *w, int *count, BattleRound **logs, int *capacity,
               char side, const char *root);
void game_close(Game *g);
void game_draw(Game *g, Framebuffer *fb);
void game_tick(Game *g);
void game_key(Game *g, int key);
// Pause menu rows, numbered 1-4 on screen.
enum
{
    MENU_RESUME,
    MENU_LOG,
    MENU_END,
    MENU_QUIT,
    MENU_COUNT
};
Choice game_choice(Game *g);
void app_poll(Game *g, void *window);
#endif
