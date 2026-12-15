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
#include "finish.h"
#include "rest.h"
#include "setup.h"
#include "sprite2b.h"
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
// Screens (plan 4.1): the window moves title -> setup -> battle, the battle
// hands off to rewards and the rest stop and back, and ends on the end screen.
typedef enum
{
    SCREEN_TITLE,
    SCREEN_SETUP,
    SCREEN_BATTLE,
    SCREEN_REWARDS,
    SCREEN_REST,
    SCREEN_END,
    SCREEN_COUNT
} Screen;
// Two players: what one side gets after a round, kept until its turn at the screen.
typedef struct
{
    int offers[MAX_OFFERS], skills;
    int gear[MAX_GEAR_OFFERS], items;
    int levelup, level_to;
} Seat;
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
    // Router (plan 4.1): the screen that gets keys, ticks and draws; root is
    // the sprite folder the stage loads from once the fighters are ready.
    // aborted = closed before the fight began (nothing to save).
    Screen screen;
    char root[128];
    int staged, aborted;
    // Setup screen (plan 4.2): names, stat steppers and the side picker;
    // portraits are the class sprites. autoplay presses the keys itself
    // (ARENA_AUTOSETUP=1, auto-battle) so a headless run plays to the end.
    Setup setup;
    Sprite2B *portrait[2];
    int autoplay;
    char profiles[128]; // profiles.csv the setup loads saved fighters from
    // Rewards (plan 4.3): levels the player gained in the last round and the
    // level reached; the reward screen shows them before any offer.
    int levelup, level_to;
    // Rest stop scene (plan 4.4): what the player's stop did and its playback
    // (heal or side battle) on its own timeline; rest_scene is 1 while shown.
    RestTrace rest_trace;
    Timeline rest_seq;
    int rest_scene;
    // End screens (plan 4.5): the tea party on a stalemate, then XP and the
    // bonus tally. end_phase is an EndPhase; tea_* hold the cup game;
    // start_level/xp are both fighters' when the battle began (0 mage,
    // 1 warrior); finished = the results are saved (main must not again).
    int end_phase, end_start, end_cursor;
    int tea_side, tea_cup, tea_poison;
    int start_level[2], start_xp[2];
    BattleResult result;
    int finished;
    // Two players (SIDE_BOTH, hotseat): side is whoever picks right now. The
    // mage picks first and held keeps that move hidden (holding = 1) until
    // the warrior picks; then the round plays. seats[] (0 mage, 1 warrior)
    // keep each side's level-ups and offers until it is that side's turn,
    // and rest_queue counts the rest stops still to pick (mage, then warrior).
    int hotseat, holding, held;
    Seat seats[2];
    int rest_queue;
} Game;
void game_init(Game *g, Mage *m, Warrior *w, int *count, BattleRound **logs, int *capacity,
               char side, const char *root);
// Opens the window's game on screen first; the stage loads when the battle starts.
void game_open(Game *g, Mage *m, Warrior *w, int *count, BattleRound **logs, int *capacity,
               char side, const char *root, Screen first);
// Who plays: 'M', 'W', 0 (auto) or SIDE_BOTH (two players, the mage picks first).
void game_set_side(Game *g, char side);
// Two players: once the screen is free, hands it to the next side with
// something to do (offers, then rest stops), else back to the mage.
void hotseat_next(Game *g);
// Two players: one round from both picked moves. Nothing is learned yet:
// each side's skill and gear offers go to seats[] (rolled in the terminal's
// order) and *restQueue is 2 on a rest stop. Returns 1 if the nuke dropped.
int step_hotseat_round(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                       int mageMove, int warriorMove, Seat seats[2], int *restQueue);
// Switches screens (starting the battle loads the arena for the fighters' level).
void game_goto(Game *g, Screen screen);
// Typed text (SDL_TEXTINPUT) for the screen that takes it.
void game_text(Game *g, const char *text);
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
// The battle screen itself; game_key/tick/draw route to these (and to the
// other screens) by g->screen.
void battle_key(Game *g, int key);
void battle_tick(Game *g);
void battle_draw(Game *g, Framebuffer *fb);
// End screen phases (plan 4.5), in order; the tea party only on a stalemate.
typedef enum
{
    END_TEA_ASK,    // poison the tea? y/n
    END_TEA_SIDE,   // auto-battle: who are you? m/w
    END_TEA_CUP,    // pick a cup 1-3
    END_TEA_REVEAL, // the poisoned cup, who drank it
    END_RESULTS     // XP bars filling, level-ups, bonus tally
} EndPhase;
// Ticks the XP bars take to fill on the results page.
enum
{
    XP_FILL_TICKS = 90
};
// The end screen's first phase: the tea party on a stalemate, else the results.
void end_begin(Game *g);
// The XP bar fighter (0 mage, 1 warrior) shows now on the results page.
void end_xp_shown(const Game *g, int fighter, int *level, int *xp);
// Shared with the other screens: the pause menu and log page overlays, and
// the move and gear details the cards show.
void battle_pause_draw(Game *g, Framebuffer *fb);
void battle_log_draw(Game *g, Framebuffer *fb);
const char *move_effect_line(int effect);
IconId move_effect_icon(int effect);
int move_power_pips(const Move *mv);
IconId slot_icon(GearSlot slot);
void battle_rest_cards(Game *g, Framebuffer *fb);
// The player's rest stop choice (REST_CHOICE_REST/SIDE): runs doRestStop,
// then any AI stop that waited for it, and starts the scene.
void rest_pick(Game *g, int choice);
// Each screen's handlers (screen_*.c).
void title_key(Game *g, int key);
void title_draw(Game *g, Framebuffer *fb);
void setup_key(Game *g, int key);
void setup_text(Game *g, const char *text);
void setup_tick(Game *g);
void setup_draw(Game *g, Framebuffer *fb);
void rewards_key(Game *g, int key);
void rewards_tick(Game *g);
void rewards_draw(Game *g, Framebuffer *fb);
void rest_key(Game *g, int key);
void rest_tick(Game *g);
void rest_draw(Game *g, Framebuffer *fb);
void end_key(Game *g, int key);
void end_tick(Game *g);
void end_draw(Game *g, Framebuffer *fb);
#endif
