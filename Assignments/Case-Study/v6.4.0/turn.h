// Arena Battle: turn-based rounds (issue #31)
// turn.h: picking a side, the move menu, and playing each fighter's move.

#ifndef TURN_H
#define TURN_H

#include "battle.h"
#include "moves.h"
#include "skills.h"

//---------- Setup ----------
/**
 * @brief Asks which side the player controls.
 * @return 'M' (play the mage), 'W' (play the warrior), SIDE_BOTH (two
 *         players take turns at one keyboard) or 0 (auto-battle: both AI).
 */
char askPlayerSide(void);

//---------- What a fighter can do ----------
// The mage's mana or the warrior's stamina: what move costs are paid from.
int resourceOf(char cls, const Mage *m, const Warrior *w);
// Spell power (mage) or attack (warrior): what a move's power% applies to.
int basePowerOf(char cls, const Mage *m, const Warrior *w);
// "mana" or "stamina"
const char *resourceName(char cls);
// The fighter's burn/stun status
const Status *statusOf(char cls, const Mage *m, const Warrior *w);
// "[COMMON]" ... "[LEGENDARY]"
const char *rarityTag(Rarity r);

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
// The player's pick if a person controls cls (isHuman), otherwise the AI's.
int chooseMove(char cls, char playerSide, const Mage *m, const Warrior *w);

//---------- Playing ----------
/**
 * @brief The mage uses move (NO_MOVE: out of mana, says so): pays the
 *        cost, rolls hit and crit, damages the warrior, applies the
 *        move's effect, prints it. A stunned mage loses the move instead.
 * @return Damage the warrior actually took.
 */
int mageTurn(Mage *m, Warrior *w, int move);
// Same for the warrior's move against the mage.
int warriorTurn(Mage *m, Warrior *w, int move);
// The warrior gets STAMINA_REGEN stamina back (up to max).
void regenStamina(Warrior *w);

/**
 * @brief A move's effect after it hit (nothing if hit == MISSED): burn and
 *        stun go on the defender's status, lifesteal heals the attacker by
 *        LIFESTEAL_PCT% of taken, never above attackerMax (if > 0).
 */
void applyEffect(Effect effect, int hit, int taken, const char *attackerName,
                 int *attackerHealth, int attackerMax, const char *defenderName,
                 Status *defender);
// One round of burn: loses burnDamage (no defence), one turn fewer. Returns the damage.
int burnTick(const char *name, int *health, Status *status);
// End of round: burn ticks (counted for the side that set the fire), stamina
// refill, and stun cooldowns count down (a stunned fighter can't be stunned
// again the round after it lost a turn).
void endRound(Mage *m, Warrior *w, BattleRound *round);

//---------- Learning skills (issue #32) ----------
// Rolls this round's skill offers for one side (0 if its move list is full).
int rollSkillOffers(char cls, const Mage *m, const Warrior *w, int offers[MAX_OFFERS]);
// Adds the skill to that side's moves and says so.
void learnSkill(char cls, Mage *m, Warrior *w, int id);
/**
 * @brief After a round: rolls offers for cls; the player picks one or 0 to
 *        skip from a menu, the AI takes aiPickOffer().
 * @return The skill learned, or NO_MOVE.
 */
int offerSkills(char cls, char playerSide, Mage *m, Warrior *w);

#endif // TURN_H
