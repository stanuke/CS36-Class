#include "events.h"
// Arena Battle: turn-based rounds (issue #31)
//
// The player picks one side; each round that side's moves come from a
// numbered menu and the other side's from aiChooseMove(). Both the terminal
// game (battle.c) and the SDL2 window (present_sdl.c) play moves through
// mageTurn() / warriorTurn(), so the two modes can't drift apart.

#include <stdio.h>

#include "combat.h"
#include "skills.h"
#include "turn.h"

char askPlayerSide(void)
{
    char side = askChoice("Play as (m)age, (w)arrior, (a)uto-battle, or (t)wo players? ",
                          "MWAT");
    printf("\n");
    return side == 'A' ? 0 : side == 'T' ? SIDE_BOTH : side;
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

const Status *statusOf(char cls, const Mage *m, const Warrior *w)
{
    return cls == CLASS_MAGE ? &m->status : &w->status;
}

const char *rarityTag(Rarity r)
{
    static const char *TAGS[RARITY_COUNT] = {"[COMMON]", "[UNCOMMON]", "[RARE]", "[EPIC]",
                                             "[LEGENDARY]"};
    return (r >= 0 && r < RARITY_COUNT) ? TAGS[r] : "[?]";
}

int aiMoveFor(char cls, const Mage *m, const Warrior *w)
{
    int moves[MAX_KNOWN_MOVES];
    int count = movesFor(cls, m, w, moves);
    return aiChooseMove(moves, count, resourceOf(cls, m, w), basePowerOf(cls, m, w));
}

int askPlayerMove(char cls, const Mage *m, const Warrior *w)
{
    // Stunned, or nothing affordable: there is no choice to make, so don't ask.
    if (statusOf(cls, m, w)->stunned || aiMoveFor(cls, m, w) == NO_MOVE)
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
        printf("  %d) %-11s %-15s %3d %-8s ~%-4d%s%s%s\n", i + 1, rarityTag(mv->rarity),
               mv->name, mv->cost, unit, moveDamage(moves[i], power),
               mv->effect != EFFECT_NONE ? " " : "", effectName(mv->effect),
               mv->cost > resource ? " (not enough)" : "");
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
    if (isHuman(cls, playerSide))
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

void applyEffect(Effect effect, int hit, int taken, const char *attackerName,
                 int *attackerHealth, int attackerMax, const char *defenderName,
                 Status *defender)
{
    if (hit == MISSED)
    {
        return; // a dodged move has no effect either
    }
    switch (effect)
    {
    case EFFECT_BURN:
    {
        int tick = hit * BURN_PCT / 100;
        defender->burnTurns = BURN_TURNS;
        defender->burnDamage = tick > 0 ? tick : 1;
        printf("%s is burning (%d a round for %d rounds).\n", defenderName,
               defender->burnDamage, BURN_TURNS);
        break;
    }
    case EFFECT_STUN:
        if (defender->stunCooldown > 0)
        {
            printf("%s shrugs off the stun.\n", defenderName);
            break;
        }
        defender->stunned = 1;
        printf("%s is stunned!\n", defenderName);
        break;
    case EFFECT_LIFESTEAL:
    {
        int heal = taken * LIFESTEAL_PCT / 100;
        if (attackerMax > 0 && *attackerHealth + heal > attackerMax)
        {
            heal = attackerMax - *attackerHealth;
        }
        if (heal > 0)
        {
            *attackerHealth += heal;
            printf("%s drains %d health.\n", attackerName, heal);
        }
        break;
    }
    default:
        break;
    }
}

// A stunned fighter loses this move (and the stun).
static int loseTurnToStun(const char *name, Status *status)
{
    if (!status->stunned)
    {
        return 0;
    }
    status->stunned = 0;
    status->stunCooldown = 2; // this round and the next: endRound counts it down
    printf("%s is stunned and loses the turn!\n", name);
    return 1;
}

static void report_effect(char actor,char target,int move,int hit,int healed,const Status *status,int hp)
{
 if(hit==MISSED)return;
 Effect effect=getMove(move)->effect;
 if(effect==EFFECT_BURN)events_emit((BattleEvent){EV_BURN_APPLIED,actor,target,BURN_TURNS,move});
 if(effect==EFFECT_STUN && !status->stunCooldown)events_emit((BattleEvent){EV_STUNNED,actor,target,1,move});
 if(healed>0)events_emit((BattleEvent){EV_LIFESTEAL,actor,actor,healed,move});
 if(dead(hp))events_emit((BattleEvent){EV_FAINT,actor,target,0,move});
}

int mageTurn(Mage *m, Warrior *w, int move)
{
    if (loseTurnToStun(m->mName, &m->status))
    {
        events_emit((BattleEvent){EV_STUN_SKIP,'M','M',0,NO_MOVE});
        return 0;
    }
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
    int taken = resolveAttack(m->mName, "casts", mv->name, w->wName, hit, damage,
                              &w->wHealth, w->defence);
    int before = m->mHealth;
    events_emit((BattleEvent){EV_MOVE_USED,'M','W',mv->cost,move});
    if(hit==MISSED)
        events_emit((BattleEvent){hitRoll >= m->accuracy ? EV_MISS : EV_DODGE,'M','W',0,move});
    else
        events_emit((BattleEvent){hit>damage ? EV_CRIT : EV_HIT,'M','W',taken,move});
    applyEffect(mv->effect, hit, taken, m->mName, &m->mHealth, m->maxHealth, w->wName,
                &w->status);
    report_effect('M','W',move,hit,m->mHealth-before,&w->status,w->wHealth);
    return taken;
}

int warriorTurn(Mage *m, Warrior *w, int move)
{
    if (loseTurnToStun(w->wName, &w->status))
    {
        events_emit((BattleEvent){EV_STUN_SKIP,'W','W',0,NO_MOVE});
        return 0;
    }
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
    int taken = resolveAttack(w->wName, "uses", mv->name, m->mName, hit, damage,
                              &m->mHealth, m->defence);
    int before = w->wHealth;
    events_emit((BattleEvent){EV_MOVE_USED,'W','M',mv->cost,move});
    if(hit==MISSED)
        events_emit((BattleEvent){hitRoll >= w->accuracy ? EV_MISS : EV_DODGE,'W','M',0,move});
    else
        events_emit((BattleEvent){hit>damage ? EV_CRIT : EV_HIT,'W','M',taken,move});
    applyEffect(mv->effect, hit, taken, w->wName, &w->wHealth, w->maxHealth, m->mName,
                &m->status);
    report_effect('W','M',move,hit,w->wHealth-before,&m->status,m->mHealth);
    return taken;
}

int burnTick(const char *name, int *health, Status *status)
{
    if (status->burnTurns <= 0)
    {
        return 0;
    }
    int dmg = status->burnDamage < *health ? status->burnDamage : *health;
    *health -= dmg;
    status->burnTurns--;
    printf("%s burns for %d damage.\n", name, dmg);
    return dmg;
}

void endRound(Mage *m, Warrior *w, BattleRound *round)
{
    // Burn damage counts for the side that set the fire
    int wBurn = burnTick(w->wName, &w->wHealth, &w->status);
    round->mageDamage += wBurn;
    if(wBurn)events_emit((BattleEvent){EV_BURN_TICK,'M','W',wBurn,NO_MOVE});
    if(dead(w->wHealth)&&!dead(w->wHealth+wBurn))events_emit((BattleEvent){EV_FAINT,'M','W',0,NO_MOVE});
    int mBurn = burnTick(m->mName, &m->mHealth, &m->status);
    round->warriorDamage += mBurn;
    if(mBurn)events_emit((BattleEvent){EV_BURN_TICK,'W','M',mBurn,NO_MOVE});
    if(dead(m->mHealth)&&!dead(m->mHealth+mBurn))events_emit((BattleEvent){EV_FAINT,'W','M',0,NO_MOVE});
    regenStamina(w);
    if (m->status.stunCooldown > 0)
    {
        m->status.stunCooldown--;
    }
    if (w->status.stunCooldown > 0)
    {
        w->status.stunCooldown--;
    }
}

//---------- Learning skills (issue #32) ----------
int rollSkillOffers(char cls, const Mage *m, const Warrior *w, int offers[MAX_OFFERS])
{
    const int *known = cls == CLASS_MAGE ? m->moves : w->moves;
    int count = cls == CLASS_MAGE ? m->moveCount : w->moveCount;
    if (count >= MAX_KNOWN_MOVES)
    {
        return 0; // no room: nothing to offer
    }
    return randomOffers(cls, known, count, offers);
}

void learnSkill(char cls, Mage *m, Warrior *w, int id)
{
    const Move *mv = getMove(id);
    int added = cls == CLASS_MAGE ? learnMove(m->moves, &m->moveCount, id)
                                  : learnMove(w->moves, &w->moveCount, id);
    if (mv != NULL && added)
    {
        events_emit((BattleEvent){EV_SKILL_LEARNED,cls,cls,0,id});
        printf("%s learns %s %s!\n", cls == CLASS_MAGE ? m->mName : w->wName,
               rarityTag(mv->rarity), mv->name);
    }
}

int offerSkills(char cls, char playerSide, Mage *m, Warrior *w)
{
    int offers[MAX_OFFERS];
    int n = rollSkillOffers(cls, m, w, offers);
    if (n == 0)
    {
        return NO_MOVE;
    }
    int power = basePowerOf(cls, m, w);

    if (!isHuman(cls, playerSide))
    {
        int pick = aiPickOffer(offers, n, power);
        learnSkill(cls, m, w, pick);
        return pick;
    }

    const char *unit = resourceName(cls);
    printf("\nNew skills for %s:\n", cls == CLASS_MAGE ? m->mName : w->wName);
    for (int i = 0; i < n; i++)
    {
        const Move *mv = getMove(offers[i]);
        printf("  %d) %-11s %-15s %3d %-8s ~%-4d%s%s\n", i + 1, rarityTag(mv->rarity),
               mv->name, mv->cost, unit, moveDamage(offers[i], power),
               mv->effect != EFFECT_NONE ? " " : "", effectName(mv->effect));
    }
    printf("  0) Skip\n");

    char prompt[32];
    snprintf(prompt, sizeof(prompt), "Learn which? (0-%d): ", n);
    int pick;
    do
    {
        pick = initializeStat(prompt);
    } while (pick > n);
    if (pick == 0)
    {
        return NO_MOVE;
    }
    learnSkill(cls, m, w, offers[pick - 1]);
    return offers[pick - 1];
}

void regenStamina(Warrior *w)
{
    w->stamina += STAMINA_REGEN;
    if (w->stamina > w->maxStamina)
    {
        w->stamina = w->maxStamina;
    }
}
