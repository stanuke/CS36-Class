// Arena Battle: the move table (issue #31)
//
// One table holds every move. A fighter only stores move ids (indexes into
// it), so adding a move later means adding one row here.

#include <stddef.h>

#include "moves.h"

static const Move MOVES[MOVE_COUNT] = {
    //  name            class          cost         power%
    [MOVE_ARCANE_BOLT] = {"Arcane Bolt", CLASS_MAGE, SPELL_COST, 100},
    [MOVE_FIREBALL] = {"Fireball", CLASS_MAGE, 25, 180},
    [MOVE_SWING] = {"Swing", CLASS_WARRIOR, 0, 100},
    [MOVE_HEAVY_STRIKE] = {"Heavy Strike", CLASS_WARRIOR, 20, 160},
};

const Move *getMove(int id)
{
    if (id < 0 || id >= MOVE_COUNT)
    {
        return NULL;
    }
    return &MOVES[id];
}

int basicMove(char cls)
{
    return cls == CLASS_MAGE ? MOVE_ARCANE_BOLT : MOVE_SWING;
}

int moveDamage(int id, int basePower)
{
    const Move *mv = getMove(id);
    if (mv == NULL)
    {
        return 0;
    }
    return basePower * mv->powerPct / 100;
}

int learnMove(int moves[], int *count, int id)
{
    if (getMove(id) == NULL || *count >= MAX_KNOWN_MOVES)
    {
        return 0;
    }
    for (int i = 0; i < *count; i++)
    {
        if (moves[i] == id)
        {
            return 0; // already known
        }
    }
    moves[(*count)++] = id;
    return 1;
}

void giveStarterMoves(Mage *m, Warrior *w)
{
    learnMove(m->moves, &m->moveCount, MOVE_ARCANE_BOLT);
    learnMove(m->moves, &m->moveCount, MOVE_FIREBALL);
    learnMove(w->moves, &w->moveCount, MOVE_SWING);
    learnMove(w->moves, &w->moveCount, MOVE_HEAVY_STRIKE);
    w->maxStamina = WARRIOR_MAX_STAMINA;
    w->stamina = WARRIOR_MAX_STAMINA;
}

int knownMoves(char cls, const int moves[], int count, int out[MAX_KNOWN_MOVES])
{
    if (count <= 0)
    {
        out[0] = basicMove(cls);
        return 1;
    }
    if (count > MAX_KNOWN_MOVES)
    {
        count = MAX_KNOWN_MOVES;
    }
    for (int i = 0; i < count; i++)
    {
        out[i] = moves[i];
    }
    return count;
}

int aiChooseMove(const int moves[], int count, int resource, int basePower)
{
    int best = NO_MOVE;
    int bestDamage = -1;
    for (int i = 0; i < count; i++)
    {
        const Move *mv = getMove(moves[i]);
        if (mv == NULL || mv->cost > resource)
        {
            continue;
        }
        int dmg = moveDamage(moves[i], basePower);
        if (dmg > bestDamage) // strictly greater: ties keep the earlier move
        {
            best = moves[i];
            bestDamage = dmg;
        }
    }
    return best;
}
