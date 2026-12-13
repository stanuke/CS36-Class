// Arena Battle: turn-based rounds (issue #31)
//
// The player picks one side; each round that side's moves come from a
// numbered menu and the other side's from aiChooseMove(). Both the terminal
// game (battle.c) and the SDL2 window (present_sdl.c) play moves through
// mageTurn() / warriorTurn(), so the two modes can't drift apart.

#include <stdio.h>

#include "combat.h"
#include "turn.h"

char askPlayerSide(void)
{
    char side = askChoice("Play as (m)age, (w)arrior, or (a)uto-battle? ", "MWA");
    printf("\n");
    return side == 'A' ? 0 : side;
}

int resourceOf(char cls, const Mage *m, const Warrior *w)
{
    return cls == CLASS_MAGE ? m->mMana : w->stamina;
}

int basePowerOf(char cls, const Mage *m, const Warrior *w)
{
    return cls == CLASS_MAGE ? m->spellPower : w->attack;
}

const char *resourceName(char cls)
{
    return cls == CLASS_MAGE ? "mana" : "stamina";
}

// The fighter's known moves (the basic move if the list is empty).
static int movesFor(char cls, const Mage *m, const Warrior *w, int out[MAX_KNOWN_MOVES])
{
    if (cls == CLASS_MAGE)
    {
        return knownMoves(cls, m->moves, m->moveCount, out);
    }
    return knownMoves(cls, w->moves, w->moveCount, out);
}

int aiMoveFor(char cls, const Mage *m, const Warrior *w)
{
    int moves[MAX_KNOWN_MOVES];
    int count = movesFor(cls, m, w, moves);
    return aiChooseMove(moves, count, resourceOf(cls, m, w), basePowerOf(cls, m, w));
}

int askPlayerMove(char cls, const Mage *m, const Warrior *w)
{
    // Nothing affordable: there is no choice to make, so don't ask.
    if (aiMoveFor(cls, m, w) == NO_MOVE)
    {
        return NO_MOVE;
    }

    int moves[MAX_KNOWN_MOVES];
    int count = movesFor(cls, m, w, moves);
    int resource = resourceOf(cls, m, w);
    int power = basePowerOf(cls, m, w);
    const char *unit = resourceName(cls);

    printf("\nYour move, %s (%s %d):\n", cls == CLASS_MAGE ? m->mName : w->wName,
           unit, resource);
    for (int i = 0; i < count; i++)
    {
        const Move *mv = getMove(moves[i]);
        printf("  %d) %-14s %3d %-8s ~%d dmg%s\n", i + 1, mv->name, mv->cost, unit,
               moveDamage(moves[i], power),
               mv->cost > resource ? "  (not enough)" : "");
    }

    char prompt[32];
    snprintf(prompt, sizeof(prompt), "Pick a move (1-%d): ", count);
    while (1)
    {
        int pick = initializeStat(prompt); // re-prompts on non-numbers
        if (pick < 1 || pick > count)
        {
            continue;
        }
        const Move *mv = getMove(moves[pick - 1]);
        if (mv->cost > resource)
        {
            printf("Not enough %s for %s.\n", unit, mv->name);
            continue;
        }
        return moves[pick - 1];
    }
}

int chooseMove(char cls, char playerSide, const Mage *m, const Warrior *w)
{
    if (cls == playerSide)
    {
        return askPlayerMove(cls, m, w);
    }
    return aiMoveFor(cls, m, w);
}

// Prints what one attack did and returns the damage actually taken.
static int resolveAttack(const char *attacker, const char *verb, const char *moveName,
                         const char *defender, int hit, int baseDamage, int *health,
                         int defence)
{
    if (hit == MISSED)
    {
        printf("%s %s %s... and %s dodges it!\n", attacker, verb, moveName, defender);
        return 0;
    }
    int taken = mageTakeDamage(health, defence, hit); // same rule for both sides
    printf("%s %s %s!%s %s blocks some of it and takes %d damage.\n", attacker, verb,
           moveName, hit > baseDamage ? " CRITICAL HIT!" : "", defender, taken);
    return taken;
}

int mageTurn(Mage *m, Warrior *w, int move)
{
    const Move *mv = getMove(move);
    if (mv == NULL || mv->cost > m->mMana)
    {
        printf("%s has run out of mana and cannot attack.\n", m->mName);
        return 0;
    }
    m->mMana -= mv->cost;
    int damage = moveDamage(move, m->spellPower);

    // Roll into named variables: C doesn't fix the order function arguments
    // are evaluated in, so two randomRoll() arguments could swap hit and crit
    // between compilers and the same ARENA_SEED would replay a different fight.
    double hitRoll = randomRoll();
    double critRoll = randomRoll();
    int hit = attackCrit(damage, m->accuracy - w->dodgeChance, m->critChance,
                         m->critDamage, hitRoll, critRoll);
    return resolveAttack(m->mName, "casts", mv->name, w->wName, hit, damage,
                         &w->wHealth, w->defence);
}

int warriorTurn(Mage *m, Warrior *w, int move)
{
    const Move *mv = getMove(move);
    if (mv == NULL || mv->cost > w->stamina)
    {
        printf("%s is too tired to attack.\n", w->wName);
        return 0;
    }
    w->stamina -= mv->cost;
    int damage = moveDamage(move, w->attack);

    double hitRoll = randomRoll();
    double critRoll = randomRoll();
    int hit = attackCrit(damage, w->accuracy - m->dodgeChance, w->critChance,
                         w->critDamage, hitRoll, critRoll);
    return resolveAttack(w->wName, "uses", mv->name, m->mName, hit, damage,
                         &m->mHealth, m->defence);
}

void regenStamina(Warrior *w)
{
    w->stamina += STAMINA_REGEN;
    if (w->stamina > w->maxStamina)
    {
        w->stamina = w->maxStamina;
    }
}
