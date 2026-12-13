// Arena Battle: turn-based rounds (issue #31)
// turn.h: picking a side, the move menu, and playing each fighter's move.

#ifndef TURN_H
#define TURN_H

#include "battle.h"
#include "moves.h"

//---------- Setup ----------
/**
 * @brief Asks which side the player controls.
 * @return 'M' (play the mage), 'W' (play the warrior) or 0 (auto-battle:
 *         both sides are AI).
 */
char askPlayerSide(void);

//---------- What a fighter can do ----------
// The mage's mana or the warrior's stamina: what move costs are paid from.
int resourceOf(char cls, const Mage *m, const Warrior *w);
// Spell power (mage) or attack (warrior): what a move's power% applies to.
int basePowerOf(char cls, const Mage *m, const Warrior *w);
// "mana" or "stamina"
const char *resourceName(char cls);

//---------- Choosing ----------
// The AI's move for that side (aiChooseMove on the fighter's known moves).
int aiMoveFor(char cls, const Mage *m, const Warrior *w);
/**
 * @brief Prints the numbered move menu and reads the player's pick;
 *        bad input or a move they can't afford re-prompts.
 * @return The chosen move id, or NO_MOVE (without asking) if nothing is
 *         affordable.
 */
int askPlayerMove(char cls, const Mage *m, const Warrior *w);
// The player's pick if cls is the player's side, otherwise the AI's.
int chooseMove(char cls, char playerSide, const Mage *m, const Warrior *w);

//---------- Playing ----------
/**
 * @brief The mage uses move (NO_MOVE: out of mana, says so): pays the
 *        cost, rolls hit and crit, damages the warrior, prints it.
 * @return Damage the warrior actually took.
 */
int mageTurn(Mage *m, Warrior *w, int move);
// Same for the warrior's move against the mage.
int warriorTurn(Mage *m, Warrior *w, int move);
// End of round: the warrior gets STAMINA_REGEN stamina back (up to max).
void regenStamina(Warrior *w);

#endif // TURN_H
