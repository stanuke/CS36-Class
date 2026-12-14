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
 * @brief Opens an SDL2 window on the title screen, then setup (names, stats,
 *        side; profiles load by name as in the terminal), then the
 *        Pokemon-style bobbing battle scene (plan 4.1 screen router).
 *        ARENA_AUTOSETUP=1 skips to the battle with the default fighters in
 *        auto-battle and presses the keys itself, so a headless run finishes.
 *        Number keys 1-9 pick the player's move from the text-box menu;
 *        SPACE/ENTER plays a round when there is nothing to pick (auto-battle,
 *        or out of mana/stamina); ESC or P opens the pause menu (resume, battle
 *        log, end battle, quit with a confirm); closing the window ends the fight.
 *        A finished fight shows the outcome banner, then the battle log page
 *        (ENTER/SPACE skips the banner; ENTER on the log goes to the end screen,
 *        whose ENTER closes the window; ESC on the log closes it at once).
 *        After the log come the end screens: the tea party on a stalemate
 *        (same rules and roll as teaParty()), then the XP bars and bonus
 *        tally, saved through finishBattle(); nothing asks in the terminal.
 * @param roundNum    In/out pointer to number of rounds played so far.
 * @param logs        Address of BattleRound log array (may grow via growLogs).
 * @param capacity    Address of log capacity.
 * @param sprite_dir  Directory containing <class>/idle.txt 2-bit sprites.
 * @param max_frames  If > 0, stops automatically after this many frames (for CI).
 * @return 0 if the caller still has to report and save the fight (ESC on
 *         the log, Quit game, frame limit), 2 if the end screens did it,
 *         1 if the window closed on the title or setup screen (no fight:
 *         nothing to report or save), -1 if SDL2 could not initialize or
 *         is unavailable.
 */
int present_run_battle_window(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                              const char *sprite_dir, int max_frames);

#endif // PRESENT_SDL_H
