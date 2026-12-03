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
int mageInitHealth(void);
int mageInitMana(void);
int mageInitSpellPower(void);
int mageInitDefense(void);

//---------- Warrior creation ----------
int warriorInitHealth(void);
int warriorInitAttack(void);
int warriorInitDefense(void);

//---------- Actions (pointer parameters change the caller's variables) ----------
int mageCastSpell(int *mana, int spellPower);
int mageTakeDamage(int *health, int defense, int damage);
int warriorTakeDamage(int *health, int defense, int damage);

//---------- Battle report (arrays) ----------
int totalOf(int values[], int count);
int biggestOf(int values[], int count);
void displayStats(char mageName[], char warriorName[], int wHealth, int mHealth, int mMana);
void printBattleReport(char mageName[], char warriorName[], int mageLog[], int warriorLog[], int rounds);

//---------- Getter methods: returns integer stat after valid user input ----------
/**
 * @brief Gets an integer value given a string prompt .
 * @param statPrompt[] Char array prompt, e.g. "Enter warrior's health:".
 * @return Returns integer only when value < INT_MAX.
 */
int initializeStat(const char statPrompt[]);

//---------- Setter methods: intialize variables/pointer values ----------
void setName(char characterName[], char *message);
void setLog(int arr[], int value, int index);

//---------- Round Functions of each character ----------
/**
 * @brief Simulates attack dmg from characters and damage taken
 *
 * @param roundNum number of rounds
 * @param mageLog[] tracks mage attack damage
 * @param warriorLog[] tracks warrior attack damage
 *
 * #### Mage Parameters (name + two stat parameters)
 * @param mName Mage name: char array, 20 chars MAX.
 * @param mMana Mage mana
 * @param mHealth Mage health
 * @param mageSP Mage spell power
 *
 * #### Warrior Parameters (name + one stat parameter)
 * @param wName Warrior name: char array, 20 chars MAX
 * @param wHealth Warrior health
 * @param wDefense Warrior defense
 * @return Returns winner of round.
 */
int simulateRounds(
    int roundNum,
    int mageLog[],
    int warriorLog[],
    char mName[],
    int mDefense,
    int *mHealth,
    int mageSP,
    int *mMana,
    char wName[],
    int *wHealth,
    int wAttack,
    int wDefense);
// end of simulate Rounds protoype

int main(void)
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

   // For name, use scanf("%19s", ...), then call the mageInit functions)
   mageInit(mageName, &mHealth, &mMana, &mSpellPower, &mDefense);

   warriorInit(warriorName, &wHealth, &wAttack, &wDefense);

   roundNum = simulateRounds(
       roundNum, mageLog, warriorLog,
       mageName, mDefense, &mHealth, mSpellPower, &mMana,
       warriorName, &wHealth, wAttack, wDefense);

   if (wHealth < RESIGN_HEALTH)
   {
      printf("\n%s wins! %s resigns.\n", mageName, warriorName);
   }
   else if (mHealth < RESIGN_HEALTH)
   {
      printf("\n%s wins! %s resigns.\n", warriorName, mageName);
   }
   else
   {
      printf("\nThe battle is a draw.\n");
   }

   printBattleReport(mageName, warriorName, mageLog, warriorLog, roundNum);

   return 0;
}

// ---------- Mage creation: full function call ----------
void mageInit(char name[], int *health, int *mana, int *spellPower, int *defense)
{
   printf("\n=== Create your Mage ===\n");
   setName(name, "Enter the mage's name (one word): ");
   *health = mageInitHealth();
   *mana = mageInitMana();
   *spellPower = mageInitSpellPower();
   *defense = mageInitDefense();
   printf("\n");
}

void warriorInit(char name[], int *health, int *attackPower, int *defense)
{
   printf("\n ===Create your Warrior ===\n");
   setName(name, "Enter the warrior's name (one word): ");
   *health = warriorInitHealth();
   *attackPower = warriorInitAttack();
   *defense = warriorInitDefense();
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
int simulateRounds(int roundNum, int mageLog[], int warriorLog[], char mName[], int mDefense, int *mHealth, int mageSP, int *mMana, char wName[], int *wHealth, int wAttack, int wDefense)
{
   printf("+-----------------------------+-----------------------------+\n");
   printf("|                      Character Stats                      |\n");
   printf("+-----------------------------+-----------------------------+\n");
   printf("| Mage: %-21.21s | Warrior: %-18.18s |\n", mName, wName);
   printf("+-----------------------------+-----------------------------+\n");
   printf("| HP: %-23d | HP: %-23d |\n", *mHealth, *wHealth);
   printf("| Mana: %-21d | Attack: %-19d |\n", *mMana, wAttack);
   printf("+-----------------------------+-----------------------------+\n");

   while (*mHealth >= RESIGN_HEALTH &&
          *wHealth >= RESIGN_HEALTH &&
          roundNum < MAX_ROUNDS)
   {
      printf("\n--- Round %d ---\n", roundNum + 1);

      int damageTaken = 0;

      if (*mMana >= SPELL_COST)
      {
         int spellDamage = mageCastSpell(mMana, mageSP);
         damageTaken = warriorTakeDamage(wHealth, wDefense, spellDamage);
         printf("%s casts a spell! %s blocks some of it and takes %d damage.\n",
                mName, wName, damageTaken);
      }
      else
      {
         printf("%s has run out of mana and cannot attack.\n", mName);
      }

      setLog(mageLog, damageTaken, roundNum);

      if (*wHealth >= RESIGN_HEALTH)
      {
         int weaponDamage = mageTakeDamage(mHealth, mDefense, wAttack);
         printf("%s swings a weapon! %s blocks some of it and takes %d damage.\n",
                wName, mName, weaponDamage);
         setLog(warriorLog, weaponDamage, roundNum);
      }

      displayStats(mName, wName, *wHealth, *mHealth, *mMana);
      roundNum++;
   }

   return roundNum;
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
} // end of biggestOf

void displayStats(char mageName[], char warriorName[], int wHealth, int mHealth, int mMana)
{
   printf("  %-19.19s (Mage)    Health: %-4d Mana: %d\n",
          mageName, mHealth, mMana);
   printf("  %-19.19s (Warrior) Health: %d\n",
          warriorName, wHealth);
}

void printBattleReport(char mageName[], char warriorName[], int mageLog[], int warriorLog[], int rounds)
{
   printf("\n================== Battle Report ==================\n");
   printf("+--------------+--------------------+--------------------+\n");
   printf("| %-12s | %-18.18s | %-18.18s |\n", "Round", mageName, warriorName);
   printf("+--------------+--------------------+--------------------+\n");

   for (int i = 0; i < rounds; i++)
   {
      printf("| %-12d | %-18d | %-18d |\n",
             i + 1, mageLog[i], warriorLog[i]);
   }

   printf("+--------------+--------------------+--------------------+\n");
   printf("| %-12s | %-18d | %-18d |\n",
          "Total damage",
          totalOf(mageLog, rounds),
          totalOf(warriorLog, rounds));

   printf("| %-12s | %-18d | %-18d |\n",
          "Biggest hit",
          biggestOf(mageLog, rounds),
          biggestOf(warriorLog, rounds));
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

// Setter Method for attack logs
void setLog(int arr[], int value, int index)
{
   arr[index] = value;
}
