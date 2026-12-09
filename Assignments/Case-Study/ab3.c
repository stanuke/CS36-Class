// Case Study 1
// Arena Battle: Characters (Mage vs Warrior)

#include <ctype.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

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

int main(void)
{
    // Struct character initalization
    Mage *m = malloc(sizeof(Mage));
    Warrior *w = malloc(sizeof(Warrior));
    mageInit(m);
    warriorInit(w);

    // int roundCounter
    int roundNum = 0;

    BattleRound *logs = malloc(sizeof(BattleRound) * MAX_ROUNDS);

    simulateRounds(roundNum, logs, m, w);
    printBattleReport(logs, m, w, roundNum);

    free(m);
    free(w);
    free(logs);

    return 0;
}

// ---------- Mage creation: full function call ----------
void mageInit(Mage *m)
{
    printf("\n=== Create your Mage ===\n");
    setName(m->mName, "Enter the mage's name (one word): ");
    m->mHealth = mageInitHealth();
    m->mMana = mageInitMana();
    m->spellPower = mageInitSpellPower();
    m->defence = mageInitDefense();
    printf("\n");
}

void warriorInit(Warrior *w)
{
    printf("\n ===Create your Warrior ===\n");
    setName(w->wName, "Enter the warrior's name (one word): ");
    w->wHealth = warriorInitHealth();
    w->attack = warriorInitAttack();
    w->defence = warriorInitDefense();
    printf("\n");
}

// ---------- Mage creation: stat initilization ----------
int mageInitHealth(void)
{
    int stat = initializeStat("Enter the mage's health: ");
    return stat;
}

int mageInitMana(void)
{
    int stat = initializeStat("Enter the mage's mana: ");
    return stat;
}

int mageInitSpellPower(void)
{
    int stat = initializeStat("Enter the mage's spell power: ");
    return stat;
}

int mageInitDefense(void)
{
    int stat = initializeStat("Enter the mage's defense: ");
    return stat;
}

// ---------- Warrior creation: stat initilization ----------
int warriorInitHealth(void)
{
    int stat = initializeStat("Enter the warrior's health: ");
    return stat;
}

int warriorInitAttack(void)
{
    int stat = initializeStat("Enter the warrior's attack: ");
    return stat;
}

int warriorInitDefense(void)
{
    int stat = initializeStat("Enter the warrior's defense: ");
    return stat;
}

// ---------- Actions ----------
int mageCastSpell(int *mana, int spellPower)
{
    if (*mana >= SPELL_COST)
    {
        *mana -= SPELL_COST;
        return spellPower;
    }
    return 0;
}

int mageTakeDamage(int *health, int defense, int damage)
{
    int damageTaken = damage - defense;

    if (damageTaken < 0)
    {
        damageTaken = 0;
    }
    if (damageTaken > *health)
    {
        damageTaken = *health;
    }

    *health -= damageTaken;
    return damageTaken;
}

int warriorTakeDamage(int *health, int defense, int damage)
{
    int damageTaken = damage - defense;

    if (damageTaken < 0)
    {
        damageTaken = 0;
    }
    if (damageTaken > *health)
    {
        damageTaken = *health;
    }

    *health -= damageTaken;
    return damageTaken;
}

// Round Simulation
void simulateRounds(int roundNum, BattleRound *logs, Mage *m, Warrior *w)
{
    printf("+-----------------------------+-----------------------------+\n");
    printf("|                      Character Stats                      |\n");
    printf("+-----------------------------+-----------------------------+\n");
    printf("| Mage: %-21.21s | Warrior: %-18.18s |\n", m->mName, w->wName);
    printf("+-----------------------------+-----------------------------+\n");
    printf("| HP: %-23d | HP: %-23d |\n", m->mHealth, w->wHealth);
    printf("| Defence: %-18d | Defence: %-18d |\n", m->defence, w->defence);
    printf("| Spell Power: %-14d | Attack: %-19d |\n", m->spellPower, w->attack);
    printf("| Mana: %-21d | %-27s |\n", m->mMana, "");
    printf("+-----------------------------+-----------------------------+\n");

    while (m->mHealth > RESIGN_HEALTH &&
           w->wHealth > RESIGN_HEALTH &&
           roundNum < MAX_ROUNDS)
    {
        printf("\n--- Round %d ---\n", roundNum + 1);

        int damageTaken = 0;

        // Simulate mage attack
        if (m->mMana >= SPELL_COST)
        {
            int spellDamage = mageCastSpell(&m->mMana, m->spellPower);
            damageTaken = warriorTakeDamage(&w->wHealth, w->defence, spellDamage);
            printf("%s casts a spell! %s blocks some of it and takes %d damage.\n",
                   m->mName, w->wName, damageTaken);
            logs[roundNum].mageDamage = spellDamage;
        }
        else
        {
            printf("%s has run out of mana and cannot attack.\n", m->mName);
        }

        // Simulate Warrior Damage
        if (w->wHealth >= RESIGN_HEALTH)
        {
            int weaponDamage = mageTakeDamage(&m->mHealth, m->defence, w->attack);
            printf("%s swings a weapon! %s blocks some of it and takes %d damage.\n",
                   w->wName, m->mName, weaponDamage);
            logs[roundNum].warriorDamage = weaponDamage;
        }
        displayStats(m, w);
        roundNum++;
    }
}

// ---------- Arrays and reports ----------
int totalOf(BattleRound *logs, char c)
{
    int sum = 0;
    if (toupper(c) == 'M')
    {
        for (size_t i = 0; i < MAX_ROUNDS; i++)
        {
            sum += logs[i].mageDamage;
        }
    }
    else if (toupper(c) == 'W')
    {
        for (size_t i = 0; i < MAX_ROUNDS; i++)
        {
            sum += logs[i].warriorDamage;
        }
    }
    return sum;
}

void biggestOf(BattleRound *logs, int *mLargest, int *wLargest)
{
    for (int i = 0; i < MAX_ROUNDS; i++)
    {
        if (logs[i].mageDamage > *mLargest)
        {
            *mLargest = logs[i].mageDamage;
        }
        if (logs[i].warriorDamage > *wLargest)
        {
            *wLargest = logs[i].warriorDamage;
        }
    }
} // end of biggestOf

void displayStats(Mage *m, Warrior *w)
{
    printf("  %-19.19s (Mage)    Health: %-4d Mana: %d\n",
           m->mName, m->mHealth, m->mMana);
    printf("  %-19.19s (Warrior) Health: %d\n",
           w->wName, w->wHealth);
}

void printWinner(Mage *m, Warrior *w)
{
    if (w->wHealth < RESIGN_HEALTH)
    {
        printf("\n%s wins! %s resigns.\n", m->mName, w->wName);
    }
    else if (m->mHealth < RESIGN_HEALTH)
    {
        printf("\n%s wins! %s resigns.\n", w->wName, m->mName);
    }
    else
    {
        printf("\nThe battle is a draw.\n\n");
    }
}

void printBattleReport(BattleRound *logs, Mage *m, Warrior *w, int roundNum)
{
    printWinner(m, w);
    printf("\n================== Battle Report ==================\n");
    printf("+--------------+--------------------+--------------------+\n");
    printf("| %-12s | %-18.18s | %-18.18s |\n", "Round", m->mName, w->wName);
    printf("+--------------+--------------------+--------------------+\n");

    for (int i = 0; i < roundNum; i++)
    {
        printf("| %-12d | %-18d | %-18d |\n",
               i + 1, logs[i].mageDamage, logs[i].warriorDamage);
    }

    printf("+--------------+--------------------+--------------------+\n");
    printf("| %-12s | %-18d | %-18d |\n",
           "Total damage",
           totalOf(logs, 'm'),
           totalOf(logs, 'w'));

    // stores largest hit from battlerounds log for mage & warrrior
    biggestOf(logs, &(m)->largestHit, &(w)->largestHit);

    printf("| %-12s | %-18d | %-18d |\n",
           "Biggest hit",
           m->largestHit,
           w->largestHit);
    printf("+--------------+--------------------+--------------------+\n");
}

//---------- Iteration Helper Methods ----------
int initializeStat(const char *statPrompt)
{
    int input = 0;
    do
    {
        printf("%s", statPrompt);
        scanf("%i", &input);
    } while (input < 0 || input > INT_MAX);
    return input;
}

// Setter Method - for characterName
void setName(char characterName[], char *message)
{
    int valid_input = 0;
    do
    {
        printf("%s", message);
        valid_input = scanf("%19s", characterName);
    } while (valid_input != 1);
} // end setName
