// Arena Battle: fighter setup in the window (plan 4.2)
// setup.h: the setup screen's state and rules, without drawing, so tests can
// fill it in and apply it exactly like the terminal prompts would.

#ifndef SETUP_H
#define SETUP_H

#include "battle.h"

// Steps in order; ESC goes back one, ENTER on the side picker starts the fight.
typedef enum
{
    SETUP_MAGE_NAME,
    SETUP_MAGE_STATS,
    SETUP_WARRIOR_NAME,
    SETUP_WARRIOR_STATS,
    SETUP_SIDE,
    SETUP_STEPS
} SetupStep;

enum
{
    SETUP_STATS = 4,     // the mage has four stats, the warrior three
    SIDE_PICKS = 4,      // side picker cards: mage, warrior, auto, two players
    STAT_STEP_MAX = 99999 // the stepper shows at most five digits
};

typedef struct
{
    SetupStep step;
    char name[2][MAX_LENGTH];  // 0 mage, 1 warrior
    int stats[2][SETUP_STATS]; // mage: health, mana, spell power, defence; warrior: health, attack, defence
    int row;                   // highlighted stepper
    int typed;                 // digits typed into it since it was highlighted
    int pick;                  // side picker: 0 mage, 1 warrior, 2 auto-battle, 3 two players
    int saved_level[2];        // level in profiles.csv for the typed names (0: new fighter)
} Setup;

// The defaults (the same answers as tests/ui/input1.txt): Merlin 100/100/30/5, Conan 120/25/5.
void setup_defaults(Setup *s);
// How many stats fighter 0 (mage) or 1 (warrior) has, and their labels.
int setup_stat_count(int fighter);
const char *setup_stat_name(int fighter, int row);
// Keeps a stat inside STAT_MIN (battle.c's limit) .. STAT_STEP_MAX.
int setup_clamp(int value);
// Adds typed text to a name like setName() reads it: no spaces or commas, 19 chars at most.
void setup_type(char name[MAX_LENGTH], const char *text);
// 'M', 'W', SIDE_BOTH (two players), or 0 for auto-battle.
char setup_side(const Setup *s);
/**
 * @brief Builds both fighters the way main() does for the terminal: create
 *        them from the typed stats, give the starter moves, then load their
 *        saved profiles from profiles_path by name.
 */
void setup_apply(const Setup *s, Mage *m, Warrior *w, const char *profiles_path);

#endif // SETUP_H
