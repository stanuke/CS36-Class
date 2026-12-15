// Arena Battle: fighter setup in the window (plan 4.2)

#include <stdio.h>
#include <string.h>

#include "events.h"
#include "moves.h"
#include "profile.h"
#include "setup.h"

void setup_defaults(Setup *s)
{
    *s = (Setup){.name = {"Merlin", "Conan"}, .stats = {{100, 100, 30, 5}, {120, 25, 5}}};
}

int setup_stat_count(int fighter) { return fighter ? 3 : 4; }

const char *setup_stat_name(int fighter, int row)
{
    static const char *const names[2][SETUP_STATS] = {
        {"Health", "Mana", "Spell power", "Defence"}, {"Health", "Attack", "Defence", ""}};
    return names[fighter != 0][row];
}

int setup_clamp(int value)
{
    return value < STAT_MIN ? STAT_MIN : value > STAT_STEP_MAX ? STAT_STEP_MAX : value;
}

void setup_type(char name[MAX_LENGTH], const char *text)
{
    size_t len = strlen(name);
    for (; *text && len < MAX_LENGTH - 1; text++)
    {
        unsigned char c = (unsigned char)*text;
        // setName() stops at a space, tab or comma (commas would break the CSV);
        // the fonts only have printable ASCII.
        if (c > ' ' && c < 127 && c != ',')
            name[len++] = (char)c;
    }
    name[len] = '\0';
}

char setup_side(const Setup *s)
{
    return s->pick == 0 ? 'M' : s->pick == 1 ? 'W' : s->pick == 3 ? SIDE_BOTH : 0;
}

void setup_apply(const Setup *s, Mage *m, Warrior *w, const char *profiles_path)
{
    const int *ms = s->stats[0], *ws = s->stats[1];
    mageCreate(m, s->name[0], ms[0], ms[1], ms[2], ms[3]);
    warriorCreate(w, s->name[1], ws[0], ws[1], ws[2]);
    giveStarterMoves(m, w);
    // The profile loader runs with no event sink, as in the terminal game.
    EventQueue *sink = events_get_sink();
    events_set_sink(NULL);
    loadFighters(profiles_path, m, w);
    events_set_sink(sink);
}
