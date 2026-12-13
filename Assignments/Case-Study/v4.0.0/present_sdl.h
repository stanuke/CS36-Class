// Arena Battle: SDL2 streaming-texture window presenter

#ifndef PRESENT_SDL_H
#define PRESENT_SDL_H

#include "battle.h"

/** @brief Returns 1 if compiled with SDL2 support, 0 otherwise. */
int present_sdl_available(void);

/**
 * @brief Opens an SDL2 window displaying the Pokemon-style bobbing battle scene.
 *        Press SPACE/ENTER to advance a combat round, ESC/Q or close to exit.
 * @param roundNum    In/out pointer to number of rounds played so far.
 * @param logs        Address of BattleRound log array (may grow via growLogs).
 * @param capacity    Address of log capacity.
 * @param sprite_dir  Directory containing <class>/idle.txt 2-bit sprites.
 * @param max_frames  If > 0, stops automatically after this many frames (for CI).
 * @return 0 on clean exit, -1 if SDL2 could not initialize or is unavailable.
 */
int present_run_battle_window(Mage *m, Warrior *w, int *roundNum,
                              BattleRound **logs, int *capacity,
                              const char *sprite_dir, int max_frames);

#endif // PRESENT_SDL_H
