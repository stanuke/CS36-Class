// Arena Battle: saved character profiles (issue #33)
//
// profiles.csv: name,class,level,xp,skills
//               Merlin,M,3,140,Frost Lance|Soul Drain
// Skills are saved by name, not id, so reordering the move table later
// doesn't scramble old saves.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "moves.h"
#include "profile.h"
#include "xp.h"

#define LINE_MAX_LEN 512
#define STARTER_MOVES 2 // giveStarterMoves() gives each class two

int parseProfileLine(const char *line, Profile *p)
{
    Profile tmp = {0};
    char cls = 0;
    char skills[LINE_MAX_LEN] = "";
    int used = 0;
    // %n stores how many characters were read so far; skills may be empty
    if (sscanf(line, "%19[^,],%c,%d,%d%n", tmp.name, &cls, &tmp.level, &tmp.xp, &used) != 4)
    {
        return 0;
    }
    if ((cls != 'M' && cls != 'W') || tmp.level < 1 || tmp.xp < 0)
    {
        return 0;
    }
    tmp.cls = cls;
    if (line[used] == ',')
    {
        sscanf(line + used + 1, "%511[^\r\n]", skills);
    }

    // split "Frost Lance|Soul Drain" on the separator
    char *start = skills;
    while (*start != '\0' && tmp.skillCount < MAX_KNOWN_MOVES)
    {
        char *end = strchr(start, SKILL_SEPARATOR);
        if (end != NULL)
        {
            *end = '\0';
        }
        int id = findMoveByName(start);
        if (id != NO_MOVE)
        {
            learnMove(tmp.skills, &tmp.skillCount, id);
        }
        if (end == NULL)
        {
            break;
        }
        start = end + 1;
    }
    *p = tmp;
    return 1;
}

void formatProfileLine(const Profile *p, char *out, size_t size)
{
    int len = snprintf(out, size, "%s,%c,%d,%d,", p->name, p->cls, p->level, p->xp);
    for (int i = 0; i < p->skillCount && len > 0 && (size_t)len < size; i++)
    {
        len += snprintf(out + len, size - (size_t)len, "%s%s", i > 0 ? "|" : "",
                        getMove(p->skills[i])->name);
    }
    if (len > 0 && (size_t)len < size)
    {
        snprintf(out + len, size - (size_t)len, "\n");
    }
}

int loadProfile(const char *path, const char *name, char cls, Profile *out)
{
    FILE *fptr = fopen(path, "r");
    if (fptr == NULL)
    {
        return 0; // no profiles yet
    }
    char line[LINE_MAX_LEN];
    int found = 0;
    while (!found && fgets(line, sizeof(line), fptr) != NULL)
    {
        Profile p;
        if (parseProfileLine(line, &p) && p.cls == cls && strcmp(p.name, name) == 0)
        {
            *out = p;
            found = 1;
        }
    }
    fclose(fptr);
    return found;
}

int saveProfile(const char *path, const Profile *p)
{
    char tmpPath[256];
    snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);
    FILE *out = fopen(tmpPath, "w");
    if (out == NULL)
    {
        return -1;
    }
    fputs(PROFILES_HEADER, out);

    char row[LINE_MAX_LEN];
    formatProfileLine(p, row, sizeof(row));
    int written = 0;

    FILE *in = fopen(path, "r");
    if (in != NULL)
    {
        char line[LINE_MAX_LEN];
        int first = 1;
        while (fgets(line, sizeof(line), in) != NULL)
        {
            if (first && strcmp(line, PROFILES_HEADER) == 0)
            {
                first = 0;
                continue; // header already written
            }
            first = 0;
            Profile old;
            if (parseProfileLine(line, &old) && old.cls == p->cls &&
                strcmp(old.name, p->name) == 0)
            {
                if (!written) // replace the first match, drop any duplicates
                {
                    fputs(row, out);
                    written = 1;
                }
                continue;
            }
            fputs(line, out); // every other line as it was
            if (line[strlen(line) - 1] != '\n')
            {
                fputc('\n', out);
            }
        }
        fclose(in);
    }
    if (!written)
    {
        fputs(row, out);
    }
    if (fclose(out) != 0 || rename(tmpPath, path) != 0)
    {
        remove(tmpPath);
        return -1;
    }
    return 0;
}

// Skills = known moves after the starters.
static void copySkills(const int moves[], int count, Profile *p)
{
    p->skillCount = 0;
    for (int i = STARTER_MOVES; i < count; i++)
    {
        p->skills[p->skillCount++] = moves[i];
    }
}

void profileFromMage(const Mage *m, Profile *p)
{
    snprintf(p->name, sizeof(p->name), "%s", m->mName);
    p->cls = 'M';
    p->level = m->level < 1 ? 1 : m->level;
    p->xp = m->exp_point;
    copySkills(m->moves, m->moveCount, p);
}

void profileFromWarrior(const Warrior *w, Profile *p)
{
    snprintf(p->name, sizeof(p->name), "%s", w->wName);
    p->cls = 'W';
    p->level = w->level < 1 ? 1 : w->level;
    p->xp = w->exp_point;
    copySkills(w->moves, w->moveCount, p);
}

void applyProfileToMage(Mage *m, const Profile *p)
{
    levelUpMage(m, p->level - 1);
    m->level = p->level;
    m->exp_point = p->xp;
    for (int i = 0; i < p->skillCount; i++)
    {
        learnMove(m->moves, &m->moveCount, p->skills[i]);
    }
}

void applyProfileToWarrior(Warrior *w, const Profile *p)
{
    levelUpWarrior(w, p->level - 1);
    w->level = p->level;
    w->exp_point = p->xp;
    for (int i = 0; i < p->skillCount; i++)
    {
        learnMove(w->moves, &w->moveCount, p->skills[i]);
    }
}

void loadFighters(const char *path, Mage *m, Warrior *w)
{
    Profile p;
    if (loadProfile(path, m->mName, 'M', &p))
    {
        applyProfileToMage(m, &p);
        printf("Welcome back, %s: level %d, %d saved skill(s).\n", m->mName, p.level,
               p.skillCount);
    }
    if (loadProfile(path, w->wName, 'W', &p))
    {
        applyProfileToWarrior(w, &p);
        printf("Welcome back, %s: level %d, %d saved skill(s).\n", w->wName, p.level,
               p.skillCount);
    }
}

void saveFighters(const char *path, const Mage *m, const Warrior *w)
{
    Profile p;
    profileFromMage(m, &p);
    int bad = saveProfile(path, &p) != 0;
    profileFromWarrior(w, &p);
    bad |= saveProfile(path, &p) != 0;
    if (bad)
    {
        fprintf(stderr, "Could not save %s.\n", path);
    }
}
