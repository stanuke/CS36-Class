// Arena Battle: saved character profiles (issue #33)
// profile.h: one CSV row per fighter (name + class) with level, XP, learned
//            skills, and equipped gear, loaded before a battle and saved after.

#ifndef PROFILE_H
#define PROFILE_H

#include <stddef.h>

#include "battle.h"

#define PROFILES_FILE "profiles.csv"
#define PROFILES_HEADER "name,class,level,xp,skills,gear\n"
// Skill names in the skills column are joined with this character
#define SKILL_SEPARATOR '|'

typedef struct
{
    char name[MAX_LENGTH];
    char cls; // 'M' or 'W'
    int level;
    int xp;
    int skills[MAX_KNOWN_MOVES]; // move ids
    int skillCount;
    int gear[GEAR_SLOTS]; // equipped gear ids by slot, 0 = empty (issue #35)
} Profile;

/**
 * @brief Reads one CSV row into p. Skill and gear names that no longer
 *        exist are skipped, and rows from before v5.4.0 (no gear column)
 *        still load.
 * @return 1 if the line is a valid row, 0 if not (header, blank, malformed).
 */
int parseProfileLine(const char *line, Profile *p);
// Writes p as one CSV row (with the trailing newline) into out.
void formatProfileLine(const Profile *p, char *out, size_t size);

/**
 * @brief Finds name + cls in the file at path.
 * @return 1 and fills out if found; 0 if the file or the row is missing.
 */
int loadProfile(const char *path, const char *name, char cls, Profile *out);
/**
 * @brief Replaces the row for p's name + class, or appends it. Every other
 *        line is kept as it was. Writes a temp file and renames it over path.
 * @return 0 on success, -1 if the file couldn't be written.
 */
int saveProfile(const char *path, const Profile *p);

//---------- Fighters <-> profiles ----------
// Copies level, XP, learned skills (every move but the two starters) and gear.
void profileFromMage(const Mage *m, Profile *p);
void profileFromWarrior(const Warrior *w, Profile *p);
// Applies a loaded profile: level bonuses on top of the typed stats, XP,
// the saved skills after the starters, and equips the saved gear.
void applyProfileToMage(Mage *m, const Profile *p);
void applyProfileToWarrior(Warrior *w, const Profile *p);
// Loads both fighters' profiles from path, says who's back, applies them.
void loadFighters(const char *path, Mage *m, Warrior *w);
// Saves both fighters; prints a warning if it fails.
void saveFighters(const char *path, const Mage *m, const Warrior *w);

#endif // PROFILE_H
