#include "events.h"
// Arena Battle: XP, levels and the XP bar (issue #33)
//
// The rules (xpForNextLevel, addXp, xpBar) don't print, so tests can check
// them directly; the gain/award functions apply them to fighters and talk.

#include <stdio.h>

#include "xp.h"

int xpForNextLevel(int level)
{
    return XP_PER_LEVEL * (level < 1 ? 1 : level);
}

int winBonusXp(int level)
{
    return WIN_XP_PER_LEVEL * (level < 1 ? 1 : level);
}

int addXp(int *level, int *xp, int gained)
{
    if (*level < 1)
    {
        *level = 1;
    }
    if (gained > 0)
    {
        *xp += gained;
    }
    int levels = 0;
    while (*xp >= xpForNextLevel(*level)) // loop: one gain can cross several levels
    {
        *xp -= xpForNextLevel(*level);
        (*level)++;
        levels++;
    }
    return levels;
}

void xpBar(char *out, size_t size, int level, int xp)
{
    if (out == NULL || size == 0)
    {
        return;
    }
    if (level < 1)
    {
        level = 1;
    }
    int need = xpForNextLevel(level);
    int shown = xp < 0 ? 0 : (xp > need ? need : xp);
    int filled = shown * XP_BAR_WIDTH / need;

    char bar[XP_BAR_WIDTH + 1];
    for (int i = 0; i < XP_BAR_WIDTH; i++)
    {
        bar[i] = i < filled ? '#' : '-';
    }
    bar[XP_BAR_WIDTH] = '\0';
    snprintf(out, size, "Lv %d [%s] %d/%d XP", level, bar, xp, need);
}

void levelUpMage(Mage *m, int levels)
{
    if (levels <= 0)
    {
        return;
    }
    m->mHealth += MAGE_LEVEL_HP * levels;
    m->maxHealth += MAGE_LEVEL_HP * levels;
    m->mMana += MAGE_LEVEL_MANA * levels;
    m->maxMana += MAGE_LEVEL_MANA * levels;
    m->spellPower += MAGE_LEVEL_POWER * levels;
    m->defence += LEVEL_DEFENCE * levels;
}

void levelUpWarrior(Warrior *w, int levels)
{
    if (levels <= 0)
    {
        return;
    }
    w->wHealth += WARRIOR_LEVEL_HP * levels;
    w->maxHealth += WARRIOR_LEVEL_HP * levels;
    w->attack += WARRIOR_LEVEL_ATTACK * levels;
    w->defence += LEVEL_DEFENCE * levels;
}

void gainMageXp(Mage *m, int gained)
{
    if (gained <= 0)
    {
        return;
    }
    events_emit((BattleEvent){EV_XP,'M','M',gained,-1});
    int levels = addXp(&m->level, &m->exp_point, gained);
    if (levels > 0)
    {
        levelUpMage(m, levels);
        events_emit((BattleEvent){EV_LEVEL_UP,'M','M',levels,m->level});
        printf("*** %s reached level %d! (+%d HP, +%d mana, +%d spell power, +%d defence) ***\n",
               m->mName, m->level, MAGE_LEVEL_HP * levels, MAGE_LEVEL_MANA * levels,
               MAGE_LEVEL_POWER * levels, LEVEL_DEFENCE * levels);
    }
}

void gainWarriorXp(Warrior *w, int gained)
{
    if (gained <= 0)
    {
        return;
    }
    events_emit((BattleEvent){EV_XP,'W','W',gained,-1});
    int levels = addXp(&w->level, &w->exp_point, gained);
    if (levels > 0)
    {
        levelUpWarrior(w, levels);
        events_emit((BattleEvent){EV_LEVEL_UP,'W','W',levels,w->level});
        printf("*** %s reached level %d! (+%d HP, +%d attack, +%d defence) ***\n", w->wName,
               w->level, WARRIOR_LEVEL_HP * levels, WARRIOR_LEVEL_ATTACK * levels,
               LEVEL_DEFENCE * levels);
    }
}

void awardRoundXp(Mage *m, Warrior *w, const BattleRound *round)
{
    gainMageXp(m, round->mageDamage);
    gainWarriorXp(w, round->warriorDamage);
}

void awardWinXp(Mage *m, Warrior *w)
{
    char winner = battleWinner(m, w);
    if (winner == 'M')
    {
        int bonus = winBonusXp(m->level);
        printf("%s earns %d XP for the win.\n", m->mName, bonus);
        gainMageXp(m, bonus);
    }
    else if (winner == 'W')
    {
        int bonus = winBonusXp(w->level);
        printf("%s earns %d XP for the win.\n", w->wName, bonus);
        gainWarriorXp(w, bonus);
    }
}

void printXpBars(const Mage *m, const Warrior *w)
{
    char bar[64];
    xpBar(bar, sizeof(bar), m->level, m->exp_point);
    printf("  %-19.19s %s\n", m->mName, bar);
    xpBar(bar, sizeof(bar), w->level, w->exp_point);
    printf("  %-19.19s %s\n", w->wName, bar);
}
