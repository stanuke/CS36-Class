// Case Study 1
// Arena Battle: Characters (Mage vs Warrior)
// battle.h: constants, data types and function prototypes

#ifndef BATTLE_H
#define BATTLE_H

#include <stdio.h>

//---------- Symbolic Constants ----------
// Limits rounds to prevent infinite loops
#define MAX_ROUNDS 20
// What health do players resign at
#define RESIGN_HEALTH 10
// Mana needed for a Mage to cast a spell
#define SPELL_COST 10
// Max length of Name
#define MAX_LENGTH 20

// important data types
typedef struct
{
    char mName[MAX_LENGTH];
    int mHealth;
    int mMana;
    int spellPower;
    int defence;
    int largestHit; // anti-cheat - use later for damage calculation w respect to level
} Mage;

typedef struct
{
    char wName[MAX_LENGTH];
    int wHealth;
    int attack;
    int defence;
    int largestHit; // anti-cheat - use later for damage calculation w respect to level
} Warrior;

typedef struct
{
    int round;
    int mageDamage;
    int warriorDamage;
} BattleRound;

//---------- Full Character creations: calls every function ----------
void mageInit(Mage *m);
void warriorInit(Warrior *w);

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
int mageCastSpell(int *mana, int spellPower);
int mageTakeDamage(int *health, int defense, int damage);
int warriorTakeDamage(int *health, int defense, int damage);

//---------- Battle report (arrays) ----------
int totalOf(BattleRound *logs, char c);
void biggestOf(BattleRound *logs, int *mLargest, int *wLargest);
void displayStats(Mage *m, Warrior *w);
void printBattleReport(BattleRound *logs, Mage *m, Warrior *w, int roundNum);
void printWinner(Mage *m, Warrior *w);
void logBattle(FILE *fptr, BattleRound *logs, Mage *m, Warrior *w);

//---------- Getter methods: returns integer stat after valid user input ----------
/**
 * @brief Gets an integer value given a string prompt .
 * @param statPrompt[] Char array prompt, e.g. "Enter warrior's health:".
 * @return Returns integer only when value < INT_MAX.
 */
int initializeStat(const char statPrompt[]);

//---------- Setter methods: intialize variables/pointer values ----------
void setName(char characterName[], char *message);

/**
 * @brief Simulates attack dmg from characters and damage taken
 * @param int roundNum
 * @param BattleRound logs[]
 * @param Mage *m
 * @param Warrior *w
 * @return Return ending round number.
 */
void simulateRounds(int roundNum, BattleRound *logs, Mage *m, Warrior *w);
// end of simulate Rounds protoype

#endif // BATTLE_H
