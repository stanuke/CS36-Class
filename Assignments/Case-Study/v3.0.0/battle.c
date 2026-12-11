// Arena Battle: character creation, combat and reports

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "battle.h"

// ---------- Mage creation: full function call ----------
void mageInit(Mage *m)
{
    printf("\n=== Create your Mage ===\n");
    setName(m->mName, "Enter the mage's name (one word): ");
    m->critChance = 0.05;
    m->critDamage = 100.00;
    m->mHealth = mageInitHealth();
    m->mMana = mageInitMana();
    m->spellPower = mageInitSpellPower();
    m->defence = mageInitDefense();
    printf("\n");
}

void warriorInit(Warrior *w)
{
    printf("\n=== Create your Warrior ===\n");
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
int simulateRounds(int roundNum, BattleRound *logs, Mage *m, Warrior *w)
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
            logs[roundNum].mageDamage = damageTaken;
        }
        else
        {
            printf("%s has run out of mana and cannot attack.\n", m->mName);
        }

        // Simulate Warrior Damage (a warrior who just resigned doesn't swing)
        if (w->wHealth > RESIGN_HEALTH)
        {
            int weaponDamage = mageTakeDamage(&m->mHealth, m->defence, w->attack);
            printf("%s swings a weapon! %s blocks some of it and takes %d damage.\n",
                   w->wName, m->mName, weaponDamage);
            logs[roundNum].warriorDamage = weaponDamage;
        }
        displayStats(m, w);
        roundNum++;
    }
    return roundNum;
}

// ---------- Arrays and reports ----------
int totalOf(BattleRound *logs, int rounds, char c)
{
    int sum = 0;
    if (toupper(c) == 'M')
    {
        for (int i = 0; i < rounds; i++)
        {
            sum += logs[i].mageDamage;
        }
    }
    else if (toupper(c) == 'W')
    {
        for (int i = 0; i < rounds; i++)
        {
            sum += logs[i].warriorDamage;
        }
    }
    return sum;
}

void biggestOf(BattleRound *logs, int rounds, int *mLargest, int *wLargest)
{
    for (int i = 0; i < rounds; i++)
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

char battleWinner(Mage *m, Warrior *w)
{
    // same test as the simulateRounds loop: fighting stops at <= RESIGN_HEALTH
    if (w->wHealth <= RESIGN_HEALTH)
    {
        return 'M';
    }
    if (m->mHealth <= RESIGN_HEALTH)
    {
        return 'W';
    }
    return 0;
}

void printWinner(Mage *m, Warrior *w)
{
    char winner = battleWinner(m, w);
    if (winner == 'M')
    {
        printf("\n%s wins! %s resigns.\n", m->mName, w->wName);
    }
    else if (winner == 'W')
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
           totalOf(logs, roundNum, 'm'),
           totalOf(logs, roundNum, 'w'));

    // stores largest hit from battlerounds log for mage & warrrior
    biggestOf(logs, roundNum, &m->largestHit, &w->largestHit);

    printf("| %-12s | %-18d | %-18d |\n",
           "Biggest hit",
           m->largestHit,
           w->largestHit);
    printf("+--------------+--------------------+--------------------+\n");
}

//---------- Iteration Helper Methods ----------
int initializeStat(const char *statPrompt)
{
    char buffer[64];
    int input = -1;
    do
    {
        printf("%s", statPrompt);
        // read the whole line so bad input (e.g. "abc") isn't left in stdin
        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
        {
            fprintf(stderr, "\nNo more input.\n");
            exit(EXIT_FAILURE);
        }
        if (sscanf(buffer, "%d", &input) != 1)
        {
            input = -1;
        }
    } while (input < 0);
    return input;
}

// Setter Method - for characterName
void setName(char characterName[], char *message)
{
    char buffer[64];
    int valid_input = 0;
    do
    {
        printf("%s", message);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
        {
            fprintf(stderr, "\nNo more input.\n");
            exit(EXIT_FAILURE);
        }
        // a comma would break the CSV columns in results.csv
        valid_input = sscanf(buffer, "%19[^, \t\n]", characterName);
    } while (valid_input != 1);
} // end setName
