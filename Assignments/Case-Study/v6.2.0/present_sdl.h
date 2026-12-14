// Arena Battle: SDL2 streaming-texture window presenter

#ifndef PRESENT_SDL_H
#define PRESENT_SDL_H

#include "battle.h"

typedef struct
{
    int windowed, lite, reduce_motion, random_arena;
    unsigned seed;
} AppOptions;
extern AppOptions options;
int app_fps(void);

/** @brief Returns 1 if compiled with SDL2 support, 0 otherwise. */
int present_sdl_available(void);

/**
 * @brief Opens an SDL2 window on the title screen, then setup, then the
 *        Pokemon-style bobbing battle scene (plan 4.1 screen router).
 *        Number keys 1-9 pick the player's move from the text-box menu;
 *        SPACE/ENTER plays a round when there is nothing to pick (auto-battle,
 *        or out of mana/stamina); ESC or P opens the pause menu (resume, battle
 *        log, end battle, quit with a confirm); closing the window ends the fight.
 *        A finished fight shows the outcome banner, then the battle log page
 *        (ENTER/SPACE skips the banner; ENTER on the log goes to the end screen,
 *        whose ENTER closes the window; ESC on the log closes it at once).
 *        A stalemate goes to teaParty() in the terminal after the window closes.
 * @param roundNum    In/out pointer to number of rounds played so far.
 * @param logs        Address of BattleRound log array (may grow via growLogs).
 * @param capacity    Address of log capacity.
 * @param playerSide  'M' or 'W' for the player's side, 0 for auto-battle.
 * @param sprite_dir  Directory containing <class>/idle.txt 2-bit sprites.
 * @param max_frames  If > 0, stops automatically after this many frames (for CI).
 * @return 0 on clean exit, 1 if the window closed on the title or setup screen
 *         (no fight: nothing to report or save), -1 if SDL2 could not
 *         initialize or is unavailable.
 */
int present_run_battle_window(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                              char playerSide, const char *sprite_dir, int max_frames);

#endif // PRESENT_SDL_H
