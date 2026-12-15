// Case Study 1
// Arena Battle: Characters (Mage vs Warrior)
// battle.h: constants, data types and function prototypes

#ifndef BATTLE_H
#define BATTLE_H

#include <stdio.h>

//---------- Symbolic Constants ----------
// Starting size of the round log (fights have no round limit: see growLogs)
#define MAX_ROUNDS 20
// What health do players resign at
#define RESIGN_HEALTH 10
// Mana needed for a Mage to cast a spell
#define SPELL_COST 10
// Max length of Name
#define MAX_LENGTH 20
// Smallest starting stat initializeStat accepts (there is no upper limit)
#define STAT_MIN 0
// Most moves one fighter can know (see moves.h): number keys 1-9 pick them
#define MAX_KNOWN_MOVES 9
// Warrior stamina: strong attacks cost it, it refills a little every round
#define WARRIOR_MAX_STAMINA 50
#define STAMINA_REGEN 10
// Gear slots: weapon, armor, trinket (gear.h checks it matches GEAR_SLOT_COUNT)
#define GEAR_SLOTS 3
// playerSide for two-player (hotseat) mode: both sides pick from the menus
#define SIDE_BOTH 'T'

// important data types

// Lasting effects of skills (issue #32), the same for both classes
typedef struct
{
    int burnTurns;  // rounds of burn left
    int burnDamage; // damage per burn tick (ignores defence)
    int stunned;      // 1: skips its next move
    int stunCooldown; // > 0: can't be stunned again yet (no stun-lock)
} Status;

typedef struct
{
    int exp_point; // XP toward the next level (xp.h)
    int level;     // 1 and up (0 in a struct made with {0} counts as 1)
    char mName[MAX_LENGTH];
    int weight;
    double accuracy;
    double dodgeChance;
    double critChance;
    double critDamage;
    int mHealth;
    int mMana;
    int maxMana; // starting mana (+ level bonuses): a rest refills up to it
    int spellPower;
    int defence;
    int largestHit; // anti-cheat - use later for damage calculation w respect to level
    int moves[MAX_KNOWN_MOVES]; // move ids (moves.h); empty means the basic move only
    int moveCount;
    int maxHealth; // starting health: lifesteal heals up to it (0 = no cap)
    Status status;
    int gear[GEAR_SLOTS]; // equipped gear ids by slot (gear.h); 0 = empty
} Mage;

typedef struct
{
    int exp_point; // XP toward the next level (xp.h)
    int level;     // 1 and up (0 in a struct made with {0} counts as 1)
    char wName[MAX_LENGTH];
    int weight;
    double accuracy;
    double dodgeChance;
    double critChance;
    double critDamage;
    int wHealth;
    int attack;
    int defence;
    int largestHit; // anti-cheat - use later for damage calculation w respect to level
    int stamina;
    int maxStamina;
    int moves[MAX_KNOWN_MOVES]; // move ids (moves.h); empty means the basic move only
    int moveCount;
    int maxHealth; // starting health: lifesteal heals up to it (0 = no cap)
    Status status;
    int gear[GEAR_SLOTS]; // equipped gear ids by slot (gear.h); 0 = empty
} Warrior;

typedef struct
{
    int round;
    int mageDamage;
    int warriorDamage;
} BattleRound;

/**
 * @brief Whether a person (not the AI) controls fighter cls ('M' or 'W').
 * @param playerSide 'M' or 'W' (one player), SIDE_BOTH (two players) or 0 (auto).
 */
static inline int isHuman(char cls, char playerSide)
{
    return playerSide == SIDE_BOTH || cls == playerSide;
}

//---------- Full Character creations: calls every function ----------
// Prompt for name and stats; also set the class's fixed weight, accuracy, dodge and crit.
void mageInit(Mage *m);
void warriorInit(Warrior *w);

// The same without prompts (the window's setup screen): name, typed stats,
// the class constants, maxHealth/maxMana and level 1.
void mageCreate(Mage *m, const char *name, int health, int mana, int power, int defence);
void warriorCreate(Warrior *w, const char *name, int health, int attack, int defence);

// Mage init prompts: ask the user for value, returns int value to store
int mageInitHealth(void);
int mageInitMana(void);
int mageInitSpellPower(void);
int mageInitDefense(void);

// Warrior init prompts: ask user for num, returns num to store
int warriorInitHealth(void);
int warriorInitAttack(void);
int warriorInitDefense(void);

//---------- Actions (pointer parameters change the caller's variables) ----------
// Spends SPELL_COST mana; returns spellPower, or 0 if there isn't enough mana.
int mageCastSpell(int *mana, int spellPower);
// Subtracts (damage - defense) from *health, never below 0; returns the health lost.
int mageTakeDamage(int *health, int defense, int damage);
int warriorTakeDamage(int *health, int defense, int damage);

//---------- Battle report (arrays) ----------
// Sum of the mage's ('m') or warrior's ('w') damage over the first rounds entries.
int totalOf(BattleRound *logs, int rounds, char c);
// Raises *mLargest / *wLargest to each side's biggest single-round damage.
void biggestOf(BattleRound *logs, int rounds, int *mLargest, int *wLargest);
// Prints both fighters' name, health (and the mage's mana).
void displayStats(Mage *m, Warrior *w);
// Prints the winner, then a per-round damage table with totals and biggest hits.
void printBattleReport(BattleRound *logs, Mage *m, Warrior *w, int roundNum);
// Prints who won and who resigned, or that the battle is a draw.
void printWinner(Mage *m, Warrior *w);

/**
 * @brief Decides who won, using dead(). Both dead (nuke) or neither
 *        (peace at the tea party) is a draw.
 * @return 'M' if the mage won, 'W' if the warrior won, 0 for a draw.
 */
char battleWinner(Mage *m, Warrior *w);

//---------- Getter methods: returns integer stat after valid user input ----------
/**
 * @brief Gets an integer value given a string prompt .
 * @param statPrompt[] Char array prompt, e.g. "Enter warrior's health:".
 * @return A non-negative integer the user typed.
 */
int initializeStat(const char statPrompt[]);

/**
 * @brief Re-prompts until the user types one of the letters in allowed.
 * @return The letter typed, upper-cased.
 */
char askChoice(const char *prompt, const char *allowed);

//---------- Setter methods: intialize variables/pointer values ----------
// Re-prompts until a name is typed; keeps the first word, cut at a comma (max 19 chars).
void setName(char characterName[], char *message);

/**
 * @brief Stalemate scene: offers to poison the tea and runs the cup game.
 *        The loser's health is set to 0; peace leaves both alive (a draw).
 * @param playerSide 'M' or 'W' if the player already picked a side, or 0 /
 *                   SIDE_BOTH to ask who poisons the tea.
 */
void teaParty(Mage *m, Warrior *w, char playerSide);
/**
 * @brief The poisoned tea after the questions: rolls the poisoned cup
 *        (rand() % TEA_CUPS + 1), says it, and sets the loser's health to 0.
 *        teaParty() and the window's tea party (plan 4.5) both end here.
 * @param side 'M' or 'W': who the player is. cup: the cup they picked, 1-TEA_CUPS.
 * @return The poisoned cup.
 */
int teaPartyPour(Mage *m, Warrior *w, char side, int cup);

/**
 * @brief Plays the fight round by round until someone is dead(): no round
 *        limit, and a stalemate goes to the tea party. Each round the mage
 *        moves first, then the warrior (if still standing).
 * @param roundNum   Round to start counting from (usually 0).
 * @param logs       Address of the caller's log pointer: growLogs may move it.
 * @param capacity   Address of the log's current size.
 * @param m          Mage
 * @param w          Warrior
 * @param playerSide 'M' or 'W': that side picks moves from a menu, the other
 *                   is the AI. SIDE_BOTH: two players, both pick from menus.
 *                   0: both sides are AI (auto-battle).
 * @return Number of rounds played.
 */
int simulateRounds(int roundNum, BattleRound **logs, int *capacity, Mage *m, Warrior *w,
                   char playerSide);
// end of simulate Rounds protoype

#endif // BATTLE_H
