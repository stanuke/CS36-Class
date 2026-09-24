// Case Study 1
// Arena Battle: Characters (Mage vs Warrior)

#include <limits.h>
#include <stddef.h>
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

//---------- Full Character creations: calls every function ----------
void mageInit(char name[], int health, int mana, int spellPower, int defense);
void warriorInit(char name[], int health, int attackPower, int defense);

//---------- Mage creation: ask the user, return the value ----------
int mageInitHealth();
int mageInitMana();
int mageInitSpellPower();
int mageInitDefense();

//---------- Warrior creation ----------
int warriorInitHealth();
int warriorInitAttack();
int warriorInitDefense();

//---------- Actions (pointer parameters change the caller's variables) ----------
int mageCastSpell(int *mana, int spellPower);
int mageTakeDamage(int *health, int defense, int damage);
int warriorTakeDamage(int *health, int defense, int damage);

//---------- Battle report (arrays) ----------
int totalOf(int values[], int count);
int biggestOf(int values[], int count);
void displayStats(char mageName[], char warriorName[], int wHealth, int mHealth, int mMana);
void printBattleReport(char mageName[], char warriorName[], int mageLog[], int warriorLog[], int rounds);

//---------- Setter method: returns integer stat after valid user input ----------
int initializeStat(const char statPrompt[]);
void setName(char characterName[], char *message);

//---------- Resets the rounds of each character ----------
void resetRounds();

//---------- Sorting Algorithms ----------
void bubbleSort(int values[]);
void mergeSort(int values[]);

int main()
{
   // Mage stats
   char mageName[20] = {' '};
   int mHealth = 0;
   int mMana = 0;
   int mSpellPower = 0;
   int mDefense = 0;

   // Warrior stats
   char warriorName[20] = {' '};
   int wHealth = 0;
   int wAttack = 0;
   int wDefense = 0;

   // Damage dealt in each round (index 0 = round 1)
   int mageLog[MAX_ROUNDS] = {0};    // damage dealt by the mage
   int warriorLog[MAX_ROUNDS] = {0}; // damage dealt by the warrior
   int roundNum = 0;

   //                For name, use scanf("%19s", ...), then call the mageInit functions)
   mageInit(mageName, mHealth, mMana, mSpellPower, mDefense);

   warriorInit(warriorName, wHealth, wAttack, wDefense);

   do
   {
      if (roundNum == 0)
      {
         printf("=== %-20s the Mage vs %-20s the Warrior ===\n", mageName, warriorName);
      }
      else
      {
         printf("--- Round %-2d ---\n", roundNum);
         // TODO: Simulate attack damage and damage taken, mage attacks first and then warrior
         int mageAttackDmg = mageCastSpell(mMana, mSpellPower);
         int warriorDmgTaken = warriorTakeDamage(wHealth, wDefense, mageAttackDmg);
      }
      displayStats(mageName, warriorName, wHealth, mHealth, mMana);
      roundNum++;
   } while ((mHealth >= RESIGN_HEALTH && wHealth >= RESIGN_HEALTH) && roundNum < MAX_ROUNDS);

   // TODO Part 4: Announce the winner (or a draw), then call printBattleReport()

   return 0;
}

// ---------- Mage creation: full function call ----------
void mageInit(char name[], int health, int mana, int spellPower, int defense)
{
   printf("\n=== Create your Mage ===\n");
   setName(name, "Enter the mage's name (one word): ");
   health = mageInitHealth();
   mana = mageInitMana();
   spellPower = mageInitSpellPower();
   defense = mageInitDefense();
   printf("\n");
}

void warriorInit(char name[], int health, int attackPower, int defense)
{
   printf("\n ===Create your Warrior ===\n");
   setName(name, "Enter the warrior's name (one word): ");
   health = warriorInitHealth();
   attackPower = warriorInitAttack();
   defense = warriorInitDefense();
   printf("\n");
}

// ---------- Mage creation: stat initilization ----------
int mageInitHealth()
{
   int stat = initializeStat("Enter the mage's health: ");
   return stat;
}

int mageInitMana()
{
   int stat = initializeStat("Enter the mage's mana: ");
   return stat;
}

int mageInitSpellPower()
{
   int stat = initializeStat("Enter the mage's spell power: ");
   return stat;
}

int mageInitDefense()
{
   int stat = initializeStat("Enter the mage's defense: ");
   return stat;
}

// ---------- Warrior creation: stat initilization ----------
int warriorInitHealth()
{
   int stat = initializeStat("Enter the warrior's health: ");
   return stat;
}

int warriorInitAttack()
{
   int stat = initializeStat("Enter the warrior's attack: ");
   return stat;
}

int warriorInitDefense()
{
   int stat = initializeStat("Enter the warrior's defense: ");
   return stat;
}

// ---------- Actions ----------
int mageCastSpell(int *mana, int spellPower)
{
   //         Otherwise print that the mage is out of mana and return 0
   if (*mana >= SPELL_COST)
   {
      mana -= SPELL_COST;
      return spellPower;
   }
   return 0;
}

int mageTakeDamage(int *health, int defense, int damage)
{
   int damageTaken = damage - defense;
   if (damageTaken > 0)
   {
      if (health - damage > 0)
      {
         health -= damageTaken;
         return damageTaken;
      }
   }
   return 0;
}

int warriorTakeDamage(int *health, int defense, int damage)
{
   int damageTaken = damage - defense;
   if (damageTaken > 0)
   {
      if (health - damage > 0)
      {
         health -= damageTaken;
         return damageTaken;
      }
   }
   return 0;
}

// ---------- Arrays and reports ----------
int totalOf(int values[], int count)
{
   int sum = 0;
   for (int i = 0; i < count; i++)
   {
      sum += values[i];
   }
   return sum;
}

int biggestOf(int values[], int count)
{
   int largest = 0;
   for (int i = 0; i < count; i++)
   {
      if (values[i] > largest)
      {
         largest = values[i];
      }
   }
   return largest;
}

void displayStats(char mageName[], char warriorName[], int wHealth, int mHealth, int mMana)
{
   printf("|-------------------------------------|\n");
   printf("|           Character Stats           |\n");
   printf("|-------------------------------------|\n");

   // Sub-headers separating the character classes
   printf("|    %-20s Stats    |  %-20s Stats    |\n", mageName, warriorName);
   printf("|--------------------+----------------|\n");

   // Data row placeholders
   printf("| HP: %-14d         | HP: %-5d        |\n", mHealth, wHealth);
   printf("| Mana: %-14d       | Attack: %-4s    |\n", mMana, "N/A");

   // Bottom border
   printf("|--------------------+----------------|\n");
}

void printBattleReport(char mageName[], char warriorName[], int mageLog[], int warriorLog[], int rounds)
{
   // TODO: print a table with one row per round
   //       then the totals, using totalOf()
   //       and biggest hits, using biggestOf()
}

//---------- Iteration helper ----------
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
}