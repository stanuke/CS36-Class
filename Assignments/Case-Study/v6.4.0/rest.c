#include "events.h"
// Arena Battle: the rest stop every few rounds (issue #34)
//
// sideBattle() takes its rolls as an array (like attackCrit's hitRoll and
// critRoll), so tests can script a whole fight; doRestStop() fills the
// array from randomRoll().

#include <stdio.h>

#include "combat.h"
#include "moves.h"
#include "rest.h"
#include "xp.h"

static const Monster MONSTERS[] = {
    {"Slime", {"  ___ ", " (o o)", " (___)"}, 0, 0, 0, 0},
    {"Goblin", {" ,   ,", " (o_o)", " /| |\\"}, 0, 0, 0, 0},
    {"Dire Wolf", {" /\\_/\\", "( o o )", " > ^ <"}, 0, 0, 0, 0},
    {"Ogre", {" .---.", " (O_O)", " /|=|\\"}, 0, 0, 0, 0},
    {"Wyvern", {"  /\\_/\\", "<(o o)>", "  \\/\\/"}, 0, 0, 0, 0},
};
#define MONSTER_KINDS ((int)(sizeof(MONSTERS) / sizeof(MONSTERS[0])))

int isRestStop(int roundsPlayed)
{
    return roundsPlayed > 0 && roundsPlayed % REST_EVERY == 0;
}

int restHeal(int health, int maxHealth)
{
    if (health >= maxHealth)
    {
        return health; // already full (or over, from lifesteal with no cap)
    }
    int healed = health + maxHealth * REST_HEAL_PCT / 100;
    return healed > maxHealth ? maxHealth : healed;
}

int aiRestChoice(int health, int maxHealth)
{
    // health * 100 < 40 * max, in integers: no rounding surprises
    return health * 100 < AI_REST_BELOW_PCT * maxHealth ? REST_CHOICE_REST : REST_CHOICE_SIDE;
}

int sideBattleXp(int level)
{
    return SIDE_XP_PER_LEVEL * (level < 1 ? 1 : level);
}

Monster monsterForLevel(int level)
{
    if (level < 1)
    {
        level = 1;
    }
    Monster mon = MONSTERS[(level - 1) % MONSTER_KINDS];
    mon.level = level;
    mon.health = 30 + 15 * level;
    mon.attack = 8 + 4 * level;
    mon.defence = level;
    return mon;
}

static RestTrace *trace;
void rest_set_trace(RestTrace *t) { trace = t; }

// One swing into the trace, if there is one.
static void traceHit(int byMonster, int hit, int base, int amount)
{
    if (trace && trace->hitCount < REST_TRACE_HITS)
        trace->hits[trace->hitCount++] = (SideHit){byMonster, hit == MISSED,
                                                   hit != MISSED && hit != base, amount};
}

int sideBattle(int *health, int retreatAt, int power, int defence, double accuracy,
               double dodge, const Monster *mon, int *monsterHealth, const double rolls[],
               int rollCount, int *exchanges)
{
    int used = 0;
    *exchanges = 0;
    while (*exchanges < MAX_SIDE_EXCHANGES && used + 4 <= rollCount)
    {
        (*exchanges)++;
        // fighter hits first
        int hit = attackCrit(power, accuracy - MONSTER_DODGE, BASE_CRIT_CHANCE,
                             BASE_CRIT_DAMAGE, rolls[used], rolls[used + 1]);
        used += 2;
        int taken = 0;
        if (hit != MISSED)
        {
            taken = mageTakeDamage(monsterHealth, mon->defence, hit);
        }
        traceHit(0, hit, power, taken);
        if (*monsterHealth <= 0)
        {
            return 1;
        }

        // then the monster; the fighter retreats instead of going under retreatAt
        hit = attackCrit(mon->attack, MONSTER_ACCURACY - dodge, 0.0, 0.0, rolls[used],
                         rolls[used + 1]);
        used += 2;
        if (hit != MISSED)
        {
            int dmg = hit - defence;
            if (dmg > 0 && *health - dmg < retreatAt)
            {
                int before = *health;
                if (*health > retreatAt)
                {
                    *health = retreatAt; // takes what it can, then runs
                }
                traceHit(1, hit, mon->attack, before - *health);
                return 0;
            }
            taken = mageTakeDamage(health, defence, hit);
        }
        traceHit(1, hit, mon->attack, hit == MISSED ? 0 : taken);
    }
    return 0; // out of time (or rolls): a draw counts as a loss
}

int chooseRest(char cls, char playerSide, const Mage *m, const Warrior *w)
{
    int health = cls == CLASS_MAGE ? m->mHealth : w->wHealth;
    int maxHealth = cls == CLASS_MAGE ? m->maxHealth : w->maxHealth;
    if (!isHuman(cls, playerSide))
    {
        return aiRestChoice(health, maxHealth);
    }
    printf("\n=== Rest stop, %s (HP %d/%d) ===\n", cls == CLASS_MAGE ? m->mName : w->wName,
           health, maxHealth);
    printf("  1) Rest: heal %d%% and refill %s\n", REST_HEAL_PCT,
           cls == CLASS_MAGE ? "mana" : "stamina");
    printf("  2) Side battle: fight a monster for %d XP (damage carries over)\n",
           sideBattleXp(cls == CLASS_MAGE ? m->level : w->level));
    int pick;
    do
    {
        pick = initializeStat("Choose (1-2): ");
    } while (pick != REST_CHOICE_REST && pick != REST_CHOICE_SIDE);
    return pick;
}

void doRestStop(char cls, int choice, Mage *m, Warrior *w)
{
    int isMage = cls == CLASS_MAGE;
    const char *name = isMage ? m->mName : w->wName;
    int *health = isMage ? &m->mHealth : &w->wHealth;
    int maxHealth = isMage ? m->maxHealth : w->maxHealth;
    int level = isMage ? m->level : w->level;

    if (choice == REST_CHOICE_REST)
    {
        int before = *health;
        *health = restHeal(*health, maxHealth);
        if (isMage)
        {
            m->mMana = m->maxMana > m->mMana ? m->maxMana : m->mMana;
        }
        else
        {
            w->stamina = w->maxStamina;
        }
        events_emit((BattleEvent){EV_REST,cls,cls,*health-before,choice});
        if (trace)
        {
            *trace = (RestTrace){.cls = cls, .choice = choice, .healthBefore = before,
                                 .healthAfter = *health, .maxHealth = maxHealth};
        }
        printf("%s rests: +%d HP, %s refilled.\n", name, *health - before,
               isMage ? "mana" : "stamina");
        return;
    }

    Monster mon = monsterForLevel(level);
    int monsterHealth = mon.health;
    printf("%s takes a side battle: Lv %d %s (%d HP)\n", name, mon.level, mon.name, mon.health);
    for (int i = 0; i < 3; i++)
    {
        printf("    %s\n", mon.art[i]);
    }

    double rolls[MAX_SIDE_EXCHANGES * 4];
    for (int i = 0; i < MAX_SIDE_EXCHANGES * 4; i++)
    {
        rolls[i] = randomRoll();
    }
    int before = *health;
    int exchanges = 0;
    if (trace)
    {
        *trace = (RestTrace){.cls = cls, .choice = choice, .healthBefore = before,
                             .maxHealth = maxHealth, .mon = mon};
    }
    // never retreat at or below RESIGN_HEALTH: a side battle can't knock you out
    int retreatAt = maxHealth * RETREAT_PCT / 100;
    if (retreatAt <= RESIGN_HEALTH)
    {
        retreatAt = RESIGN_HEALTH + 1;
    }
    int won = sideBattle(health, retreatAt, isMage ? m->spellPower : w->attack,
                         isMage ? m->defence : w->defence,
                         isMage ? m->accuracy : w->accuracy,
                         isMage ? m->dodgeChance : w->dodgeChance, &mon, &monsterHealth, rolls,
                         MAX_SIDE_EXCHANGES * 4, &exchanges);
    if (trace)
    {
        trace->healthAfter = *health;
        trace->won = won;
        trace->xp = won ? sideBattleXp(level) : 0;
    }
    if (won)
    {
        int xp = sideBattleXp(level);
        printf("%s beats the %s in %d exchange(s), losing %d HP. +%d XP\n", name, mon.name,
               exchanges, before - *health, xp);
        if (isMage)
        {
            gainMageXp(m, xp);
        }
        else
        {
            gainWarriorXp(w, xp);
        }
    }
    else
    {
        printf("%s retreats from the %s after %d exchange(s), losing %d HP. No XP.\n", name,
               mon.name, exchanges, before - *health);
    }
}

void restStop(int roundsPlayed, char playerSide, Mage *m, Warrior *w)
{
    if (!isRestStop(roundsPlayed) || dead(m->mHealth) || dead(w->wHealth))
    {
        return;
    }
    printf("\n~~~ Round %d: rest stop ~~~\n", roundsPlayed);
    doRestStop(CLASS_MAGE, chooseRest(CLASS_MAGE, playerSide, m, w), m, w);
    doRestStop(CLASS_WARRIOR, chooseRest(CLASS_WARRIOR, playerSide, m, w), m, w);
}
