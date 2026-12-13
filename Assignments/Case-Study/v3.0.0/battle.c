// Arena Battle: character creation, combat and reports

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "battle.h"
#include "combat.h"

// ---------- Mage creation: full function call ----------
void mageInit(Mage *m)
{
    printf("\n=== Create your Mage ===\n");
    setName(m->mName, "Enter the mage's name (one word): ");
    m->weight = MAGE_WEIGHT;
    setAccuracy(&m->accuracy, m->weight);
    setDodgeChance(&m->dodgeChance, m->weight);
    setCritChance(&m->critChance, BASE_CRIT_CHANCE);
    setCritDamage(&m->critDamage, BASE_CRIT_DAMAGE);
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
    w->weight = WARRIOR_WEIGHT;
    setAccuracy(&w->accuracy, w->weight);
    setDodgeChance(&w->dodgeChance, w->weight);
    setCritChance(&w->critChance, BASE_CRIT_CHANCE);
    setCritDamage(&w->critDamage, BASE_CRIT_DAMAGE);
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

// Prints what one attack did and returns the damage actually taken.
static int resolveAttack(const char *attacker, const char *verb, const char *defender,
                         int hit, int baseDamage, int *health, int defence)
{
    if (hit == MISSED)
    {
        printf("%s %s... and %s dodges it!\n", attacker, verb, defender);
        return 0;
    }
    int taken = mageTakeDamage(health, defence, hit); // same rule for both sides
    printf("%s %s!%s %s blocks some of it and takes %d damage.\n",
           attacker, verb, hit > baseDamage ? " CRITICAL HIT!" : "", defender, taken);
    return taken;
}

// Round Simulation
int simulateRounds(int roundNum, BattleRound **logs, int *capacity, Mage *m, Warrior *w)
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
    printf("| Accuracy: %-17.2f | Accuracy: %-17.2f |\n", m->accuracy, w->accuracy);
    printf("| Dodge: %-20.2f | Dodge: %-20.2f |\n", m->dodgeChance, w->dodgeChance);
    printf("+-----------------------------+-----------------------------+\n");

    while (!dead(m->mHealth) && !dead(w->wHealth))
    {
        if (isStalemate(m, w))
        {
            teaParty(m, w);
            break;
        }
        if (randomRoll() < NUKE_CHANCE)
        {
            printf("\n*** A nuke drops on the arena. Nobody walks away. ***\n");
            nuke(m, w);
            break;
        }
        if (roundNum >= *capacity)
        {
            BattleRound *bigger = growLogs(*logs, capacity);
            if (bigger == NULL)
            {
                fprintf(stderr, "Round log is full (growLogs returned NULL); stopping.\n");
                break;
            }
            *logs = bigger;
        }

        BattleRound *round = &(*logs)[roundNum];
        round->round = roundNum + 1;
        printf("\n--- Round %d ---\n", roundNum + 1);

        // Mage attack
        if (m->mMana >= SPELL_COST)
        {
            int spell = mageCastSpell(&m->mMana, m->spellPower);
            // Roll into named variables: C doesn't fix the order function
            // arguments are evaluated in, so randomRoll(), randomRoll() as two
            // arguments could swap hit and crit between compilers and CPUs,
            // and the same ARENA_SEED would replay a different fight.
            double hitRoll = randomRoll();
            double critRoll = randomRoll();
            int hit = attackCrit(spell, m->accuracy - w->dodgeChance,
                                 m->critChance, m->critDamage, hitRoll, critRoll);
            round->mageDamage = resolveAttack(m->mName, "casts a spell", w->wName,
                                              hit, spell, &w->wHealth, w->defence);
        }
        else
        {
            printf("%s has run out of mana and cannot attack.\n", m->mName);
        }

        // Warrior attack (a warrior who just went down doesn't swing)
        if (!dead(w->wHealth))
        {
            double hitRoll = randomRoll();
            double critRoll = randomRoll();
            int hit = attackCrit(w->attack, w->accuracy - m->dodgeChance,
                                 w->critChance, w->critDamage, hitRoll, critRoll);
            round->warriorDamage = resolveAttack(w->wName, "swings a weapon", m->mName,
                                                 hit, w->attack, &m->mHealth, m->defence);
        }
        displayStats(m, w);
        roundNum++;
    }
    return roundNum;
}

void teaParty(Mage *m, Warrior *w)
{
    printf("\nNeither %s nor %s can hurt the other.\n", m->mName, w->wName);
    printf("They sit down, drink tea, and make peace...\n");

    if (askChoice("\n*** Psst! Poison the tea? (y/n): ", "YN") == 'N')
    {
        printf("The tea is just tea. %s and %s part as friends.\n", m->mName, w->wName);
        return;
    }

    char side = askChoice("Who are you? (m = mage, w = warrior): ", "MW");
    int cup = 0;
    do
    {
        cup = initializeStat("Pick a cup (1-3): ");
    } while (cup < 1 || cup > TEA_CUPS);

    int poisoned = rand() % TEA_CUPS + 1;
    char survivor = teaPartyWinner(side, cup, poisoned);
    printf("The poison was in cup %d.\n", poisoned);

    if (survivor == 'M')
    {
        w->wHealth = 0;
        printf("%s drinks the poison and collapses.\n", w->wName);
    }
    else if (survivor == 'W')
    {
        m->mHealth = 0;
        printf("%s drinks the poison and collapses.\n", m->mName);
    }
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
    int mageOut = dead(m->mHealth);
    int warriorOut = dead(w->wHealth);

    if (mageOut == warriorOut)
    {
        return 0; // nuke (both out) or peace (neither)
    }
    return warriorOut ? 'M' : 'W';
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

char askChoice(const char *prompt, const char *allowed)
{
    char buffer[64];
    char c = '\0';
    do
    {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
        {
            fprintf(stderr, "\nNo more input.\n");
            exit(EXIT_FAILURE);
        }
        c = (char)toupper((unsigned char)buffer[0]);
    } while (c == '\0' || c == '\n' || strchr(allowed, c) == NULL);
    return c;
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
