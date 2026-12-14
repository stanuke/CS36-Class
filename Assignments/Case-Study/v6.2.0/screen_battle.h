#ifndef SCREEN_BATTLE_H
#define SCREEN_BATTLE_H
#include "battle_log.h"
#include "events.h"
#include "gear.h"
#include "skills.h"
#include "stage.h"
#include "layout.h"
#include "sequencer.h"
#include "fx.h"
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
    // End sequence (plan 3.2): ending is END_BANNER then END_LOG, end_tick
    // times the banner fade; log_open shows the log page (also from the menu).
    int ending, end_tick, log_open, log_offset;
    BattleLog log;
    int offers[MAX_OFFERS], skills, gear[MAX_GEAR_OFFERS], items, rest;
    EventQueue events;
    // Sequencer (plan 2.2): the last round played back as cues; input waits
    // while it runs. speed is 1 or 2 (F toggles).
    Timeline seq;
    int speed;
    // Screen shake (plan 2.5): tick it started, how long, how hard.
    int shake_start, shake_len, shake_power;
    // Particles (plan 2.6): fixed pool, reseeded each round from the round
    // number so playback looks the same every time and rand() is untouched.
    Particles fx;
    // Status overlays (plan 2.7): burn and stun as the playback has shown
    // them so far, per fighter (0 mage, 1 warrior).
    int burning[2], stunned[2];
} Game;
void game_init(Game *g, Mage *m, Warrior *w, int *count, BattleRound **logs, int *capacity,
               char side, const char *root);
void game_close(Game *g);
void game_draw(Game *g, Framebuffer *fb);
void game_tick(Game *g);
void game_key(Game *g, int key);
enum
{
    END_NONE,
    END_BANNER,
    END_LOG
};
// Banner timing in 60 Hz ticks: fade in, hold, fade out (plan 3.2).
enum
{
    BANNER_FADE = 30,
    BANNER_HOLD = 90,
    BANNER_TICKS = 2 * BANNER_FADE + BANNER_HOLD
};
// Dither level 0-8 of the outcome banner end_tick ticks after the fight ends.
int banner_level(int end_tick);
// "YOU WON", "YOU LOST", "MERLIN WINS", "DRAW" or "STALEMATE"; *color is its strip colour.
const char *game_outcome(const Game *g, char *buf, size_t size, int *color);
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
// 1 while the last round is still playing out on screen.
int game_busy(const Game *g);
// This tick's screen shake offset; 0, 0 with --reduce-motion or no shake.
void game_shake(const Game *g, int *dx, int *dy);
// Whether fighter (0 mage, 1 warrior) shows flames / stars this tick.
void game_status(const Game *g, int fighter, int *burning, int *stunned);
void app_poll(Game *g, void *window);
#endif
