// Arena Battle: the move table (issue #31)
//
// One table holds every move. A fighter only stores move ids (indexes into
// it), so adding a move later means adding one row here.

#include <stddef.h>
#include <string.h>

#include "moves.h"

#define M CLASS_MAGE
#define W CLASS_WARRIOR
#define C RARITY_COMMON
#define U RARITY_UNCOMMON
#define R RARITY_RARE
#define E RARITY_EPIC
#define L RARITY_LEGENDARY

static const Move MOVES[MOVE_COUNT] = {
    //                     name             class  cost power% rarity effect
    [MOVE_ARCANE_BOLT] = {"Arcane Bolt", M, SPELL_COST, 100, C, EFFECT_NONE},
    [MOVE_FIREBALL] = {"Fireball", M, 25, 180, C, EFFECT_NONE},
    [MOVE_FROST_SHARD] = {"Frost Shard", M, 12, 115, C, EFFECT_NONE},
    [MOVE_EMBER_LASH] = {"Ember Lash", M, 15, 130, U, EFFECT_BURN},
    [MOVE_STATIC_SPARK] = {"Static Spark", M, 18, 150, U, EFFECT_NONE},
    [MOVE_LEECH_RAY] = {"Leech Ray", M, 16, 120, U, EFFECT_LIFESTEAL},
    [MOVE_FROST_LANCE] = {"Frost Lance", M, 20, 170, R, EFFECT_STUN},
    [MOVE_LIGHTNING_ARC] = {"Lightning Arc", M, 22, 210, R, EFFECT_NONE},
    [MOVE_SOUL_DRAIN] = {"Soul Drain", M, 20, 160, R, EFFECT_LIFESTEAL},
    [MOVE_METEOR] = {"Meteor", M, 35, 260, E, EFFECT_BURN},
    [MOVE_VOID_BOLT] = {"Void Bolt", M, 30, 240, E, EFFECT_NONE},
    [MOVE_TIME_STOP] = {"Time Stop", M, 32, 200, E, EFFECT_STUN},
    [MOVE_STARFALL] = {"Starfall", M, 45, 340, L, EFFECT_BURN},
    [MOVE_OBLIVION] = {"Oblivion", M, 50, 380, L, EFFECT_NONE},
    [MOVE_PHOENIX_FLAME] = {"Phoenix Flame", M, 40, 300, L, EFFECT_LIFESTEAL},

    [MOVE_SWING] = {"Swing", W, 0, 100, C, EFFECT_NONE},
    [MOVE_HEAVY_STRIKE] = {"Heavy Strike", W, 20, 160, C, EFFECT_NONE},
    [MOVE_JAB] = {"Jab", W, 5, 110, C, EFFECT_NONE},
    [MOVE_RENDING_CUT] = {"Rending Cut", W, 10, 120, U, EFFECT_BURN},
    [MOVE_CLEAVE] = {"Cleave", W, 15, 140, U, EFFECT_NONE},
    [MOVE_BLOODTHIRST] = {"Bloodthirst", W, 12, 115, U, EFFECT_LIFESTEAL},
    [MOVE_SHIELD_BASH] = {"Shield Bash", W, 18, 140, R, EFFECT_STUN},
    [MOVE_WHIRLWIND] = {"Whirlwind", W, 20, 190, R, EFFECT_NONE},
    [MOVE_VAMPIRIC_STRIKE] = {"Vampiric Strike", W, 18, 150, R, EFFECT_LIFESTEAL},
    [MOVE_EARTHSHAKER] = {"Earthshaker", W, 30, 210, E, EFFECT_STUN},
    [MOVE_EXECUTIONER] = {"Executioner", W, 28, 250, E, EFFECT_NONE},
    [MOVE_SEARING_BLADE] = {"Searing Blade", W, 25, 220, E, EFFECT_BURN},
    [MOVE_TITAN_FALL] = {"Titan Fall", W, 40, 330, L, EFFECT_STUN},
    [MOVE_RAGNAROK] = {"Ragnarok", W, 45, 360, L, EFFECT_BURN},
    [MOVE_GODSLAYER] = {"Godslayer", W, 40, 340, L, EFFECT_LIFESTEAL},
};

#undef M
#undef W
#undef C
#undef U
#undef R
#undef E
#undef L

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

int findMoveByName(const char *name)
{
    for (int id = 0; name != NULL && id < MOVE_COUNT; id++)
    {
        if (strcmp(MOVES[id].name, name) == 0)
        {
            return id;
        }
    }
    return NO_MOVE;
}

const char *rarityName(Rarity r)
{
    static const char *NAMES[RARITY_COUNT] = {"COMMON", "UNCOMMON", "RARE", "EPIC",
                                              "LEGENDARY"};
    return (r >= 0 && r < RARITY_COUNT) ? NAMES[r] : "?";
}

const char *effectName(Effect e)
{
    switch (e)
    {
    case EFFECT_BURN:
        return "burn";
    case EFFECT_STUN:
        return "stun";
    case EFFECT_LIFESTEAL:
        return "lifesteal";
    default:
        return "";
    }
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
