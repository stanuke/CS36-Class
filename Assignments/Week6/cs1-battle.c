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
void mageInit(char name[], int *health, int *mana, int *spellPower, int *defense);
void warriorInit(char name[], int *health, int *attackPower, int *defense);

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

   // TODO Part 1: Create the Mage
   //                For name, use scanf("%19s", ...), then call the mageInit functions)
   mageInit(mageName, mHealth, mMana, mSpellPower, mDefense);

   // TODO Part 2: Create the Warrior - same as creating a Mage
   warriorInit(warriorName, wHealth, wAttack, wDefense);

   // TODO Part 3: Display the starting stats
   while ((wHealth && mHealth >= RESIGN_HEALTH) && roundNum < MAX_ROUNDS)
   {
   }
   //              Loop...while BOTH fighters are >= RESIGN_HEALTH and roundNum < MAX_ROUNDS
   //              Each round: the Mage attacks, then the Warrior (if still standing)
   //              Record the damage in the log arrays
   //              Print what happened, increase roundNum, and call displayStats

   // TODO Part 4: Announce the winner (or a draw), then call printBattleReport()

   return 0;
} // end main()

// ---------- Mage creation: full function call ----------
void mageInit(char name[], int *health, int *mana, int *spellPower, int *defense)
{
   setName(name, "Enter the mage's name (one word): ");
   health = mageInitHealth();
   mana = mageInitMana();
   spellPower = mageInitSpellPower();
   defense = mageInitDefense();
} // end of mage initlization

void warriorInit(char name[], int *health, int *attackPower, int *defense)
{
   setName(name, "Enter the warrior's name (one word): ");
   health = warriorInitHealth();
   attackPower = warriorInitAttack();
   defense = warriorInitDefense();
} // end of warrior initlization

// ---------- Mage creation: stat initilization ----------
int mageInitHealth()
{
   int stat = initializeStat("Enter the mage's health: ");
   return stat;
} // end mageInitHealth()

int mageInitMana()
{
   int stat = initializeStat("Enter the mage's mana: ");
   return stat;
} // end mageInitMana()

int mageInitSpellPower()
{
   int stat = initializeStat("Enter the mage's spell power: ");
   return stat;
} // end mageInitSpellPower()

int mageInitDefense()
{
   int stat = initializeStat("Enter the mage's defense: ");
   return stat;
} // end mageInitDefense()

// ---------- Warrior creation: stat initilization ----------
int warriorInitHealth()
{
   int stat = initializeStat("Enter the warrior's health: ");
   return stat;
} // end warriorInitHealth()

int warriorInitAttack()
{
   int stat = initializeStat("Enter the warrior's attack: ");
   return stat;
} // end warriorInitAttack()

int warriorInitDefense()
{
   int stat = initializeStat("Enter the warrior's defense: ");
   return stat;
} // end warriorInitDefense()

// ---------- Actions ----------
int mageCastSpell(int *mana, int spellPower)
{
   // TODO: if *mana >= SPELL_COST, subtract SPELL_COST from *mana and return spellPower.
   //         Otherwise print that the mage is out of mana and return 0
   if (mana >= SPELL_COST)
   {
      mana -= SPELL_COST;
      return spellPower;
   }
   return 0;
} // end mageCastSpell()

int mageTakeDamage(int *health, int defense, int damage)
{
   // TODO: reduce damage by defense (don't go below 0), subtract it from *health (don't go below 0),
   //         and return the damage that was actually taken
   return 0;
} // end mageTakeDamage()

int warriorTakeDamage(int *health, int defense, int damage)
{
   // TODO: same as the mage above

   return 0;
} // end warriorTakeDamage()

// ---------- Arrays and reports ----------
int totalOf(int values[], int count)
{
   // TODO: return the sum of the elements in values from element 0 to count

   return 0;
} // end totalOf()

int biggestOf(int values[], int count)
{
   // TODO: return the largest element in values from element 0 to count

   return 0;
} // end biggestOf()

void displayStats(char mageName[], char warriorName[], int wHealth, int mHealth, int mMana)
{
   // TODO: print both fighters' current stats (those given as function arguments)

} // end displayStats()

void printBattleReport(char mageName[], char warriorName[], int mageLog[], int warriorLog[], int rounds)
{
   // TODO: print a table with one row per round
   //       then the totals, using totalOf()
   //       and biggest hits, using biggestOf()

} // end printBattleReport()

//---------- Iteration helper ----------
int initializeStat(const char *statPrompt)
{
   int input = 0;
   do
   {
      printf("%s", statPrompt);
      scanf("%i", &input);
      printf("\n");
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