#include "events.h"
#include "screen_battle.h"
#include <stdio.h>
#include <stdlib.h>
#include "layout.h"
#include <string.h>

#include "combat.h"
#include "gfx.h"
#include "present_sdl.h"
#include "scene.h"
#include "skills.h"
#include "gear.h"
#include "rest.h"
#include "turn.h"
#include "xp.h"

// One round in the window: the player's side uses playerMove (picked with
// a number key), the other side the AI's move. Same order as the terminal
// game: nuke roll, then mage, then warrior if still standing.
// After the round the AI learns its skill right away; the player's offers
// go to offers[] / *offerCount for the window to show (issue #32).
// Returns 1 if the nuke dropped.
int step_one_round(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                          char playerSide, int playerMove, int offers[MAX_OFFERS], int *offerCount,
                          int gearOffers[MAX_GEAR_OFFERS], int *gearOfferCount, int *restPending)
{
    events_emit((BattleEvent){EV_ROUND,0,0,*roundNum+1,NO_MOVE});
    if (randomRoll() < NUKE_CHANCE)
    {
        printf("\n*** A nuke drops on the arena. Nobody walks away. ***\n");
        nuke(m, w);
        return 1;
    }
    if (*roundNum >= *capacity)
    {
        BattleRound *bigger = growLogs(*logs, capacity);
        if (bigger == NULL)
        {
            return 0;
        }
        *logs = bigger;
    }

    BattleRound *r = &(*logs)[*roundNum];
    r->round = *roundNum + 1;
    printf("\n--- Round %d ---\n", r->round);

    int mageMove = playerSide == CLASS_MAGE ? playerMove : aiMoveFor(CLASS_MAGE, m, w);
    r->mageDamage = mageTurn(m, w, mageMove);
    if (!dead(w->wHealth))
    {
        int warriorMove = playerSide == CLASS_WARRIOR ? playerMove : aiMoveFor(CLASS_WARRIOR, m, w);
        r->warriorDamage = warriorTurn(m, w, warriorMove);
    }
    endRound(m, w, r);
    awardRoundXp(m, w, r);
    displayStats(m, w);
    printXpBars(m, w);
    (*roundNum)++;

    // Same order as the terminal game: mage's offers, then the warrior's
    if (!dead(m->mHealth) && !dead(w->wHealth))
    {
        const char sides[2] = {CLASS_MAGE, CLASS_WARRIOR};
        for (int i = 0; i < 2; i++)
        {
            if (sides[i] == playerSide)
            {
                *offerCount = rollSkillOffers(sides[i], m, w, offers);
            }
            else
            {
                offerSkills(sides[i], playerSide, m, w);
            }
        }
        // then gear (issue #35), same order as the terminal game
        for (int i = 0; i < 2; i++)
        {
            if (sides[i] == playerSide)
            {
                *gearOfferCount = rollGearFor(sides[i], m, w, gearOffers);
            }
            else
            {
                offerGear(sides[i], playerSide, m, w);
            }
        }
    }

    // Rest stop (issue #34): the AI chooses now, the player with keys 1/2
    if (isRestStop(*roundNum) && !dead(m->mHealth) && !dead(w->wHealth))
    {
        printf("\n~~~ Round %d: rest stop ~~~\n", *roundNum);
        const char sides[2] = {CLASS_MAGE, CLASS_WARRIOR};
        for (int i = 0; i < 2; i++)
        {
            if (sides[i] == playerSide)
            {
                *restPending = 1;
            }
            else
            {
                doRestStop(sides[i], chooseRest(sides[i], playerSide, m, w), m, w);
            }
        }
    }
    return 0;
}

// The player's move this frame comes from a number key: not while stunned
// or when nothing is affordable (then SPACE plays the round).
int player_can_pick(const Mage *m, const Warrior *w, char playerSide)
{
    return playerSide != 0 && !statusOf(playerSide, m, w)->stunned &&
           aiMoveFor(playerSide, m, w) != NO_MOVE;
}

// Text box contents for this frame. buf holds the strings lines[] points at.
int build_textbox(const Mage *m, const Warrior *w, char playerSide, int over, int roundNum,
                         const BattleRound *logs, const int offers[], int offerCount,
                         const int gearOffers[], int gearOfferCount, int restPending,
                         char buf[SCENE_TEXT_LINES][48], const char *lines[])
{
    int n = 0;
    if (!over && offerCount == 0 && gearOfferCount > 0)
    {
        snprintf(buf[n++], sizeof(buf[0]), "NEW GEAR! PICK 1-%d, 0: SKIP", gearOfferCount);
        for (int i = 0; i < gearOfferCount && n < SCENE_TEXT_LINES; i++)
        {
            const Gear *g = getGear(gearOffers[i]);
            snprintf(buf[n++], sizeof(buf[0]), "%d %.7s %.16s %.4s", i + 1, slotName(g->slot),
                     g->name, rarityName(g->rarity));
        }
    }
    else if (!over && offerCount == 0 && restPending)
    {
        int isMage = playerSide == CLASS_MAGE;
        snprintf(buf[n++], sizeof(buf[0]), "REST STOP! HP %d/%d", isMage ? m->mHealth : w->wHealth,
                 isMage ? m->maxHealth : w->maxHealth);
        snprintf(buf[n++], sizeof(buf[0]), "1 REST: HEAL %d%%, REFILL %s", REST_HEAL_PCT,
                 isMage ? "MANA" : "STAMINA");
        snprintf(buf[n++], sizeof(buf[0]), "2 SIDE BATTLE: +%d XP",
                 sideBattleXp(isMage ? m->level : w->level));
    }
    else if (!over && offerCount > 0)
    {
        snprintf(buf[n++], sizeof(buf[0]), "NEW SKILL! PICK 1-%d, 0: SKIP", offerCount);
        for (int i = 0; i < offerCount && n < SCENE_TEXT_LINES; i++)
        {
            const Move *mv = getMove(offers[i]);
            snprintf(buf[n++], sizeof(buf[0]), "%d %.11s %.15s %d %.9s", i + 1,
                     rarityTag(mv->rarity), mv->name, mv->cost, effectName(mv->effect));
        }
    }
    else if (over)
    {
        char winner = battleWinner((Mage *)m, (Warrior *)w);
        if (winner != 0)
        {
            snprintf(buf[n], sizeof(buf[0]), "%.19s WINS!", winner == 'M' ? m->mName : w->wName);
        }
        else if (!dead(m->mHealth) && isStalemate((Mage *)m, (Warrior *)w))
        {
            snprintf(buf[n], sizeof(buf[0]), "STALEMATE: TEA IN THE TERMINAL");
        }
        else
        {
            snprintf(buf[n], sizeof(buf[0]), "THE BATTLE IS A DRAW.");
        }
        n++;
        snprintf(buf[n++], sizeof(buf[0]), "PRESS ESC FOR THE REPORT");
    }
    else if (player_can_pick(m, w, playerSide))
    {
        int moves[MAX_KNOWN_MOVES];
        int count = playerSide == CLASS_MAGE
                        ? knownMoves(CLASS_MAGE, m->moves, m->moveCount, moves)
                        : knownMoves(CLASS_WARRIOR, w->moves, w->moveCount, moves);
        int resource = resourceOf(playerSide, m, w);
        // the box covers the mage's HUD, so the title repeats the player's HP
        snprintf(buf[n++], sizeof(buf[0]), "%.8s HP %d %s %d: PICK A MOVE",
                 playerSide == CLASS_MAGE ? m->mName : w->wName,
                 playerSide == CLASS_MAGE ? m->mHealth : w->wHealth, resourceName(playerSide),
                 resource);
        // 2 moves: one per row with the cost; more: 3 rows x 3 columns, names
        // cut to fit, an X after the number marks a move it can't afford
        int rows = SCENE_TEXT_LINES - 1;
        for (int i = 0; i < count && i < MAX_KNOWN_MOVES; i++)
        {
            const Move *mv = getMove(moves[i]);
            char item[24];
            if (count <= rows)
            {
                snprintf(item, sizeof(item), "%d%s%.15s %d", i + 1, mv->cost > resource ? "X" : " ",
                         mv->name, mv->cost);
            }
            else
            {
                snprintf(item, sizeof(item), "%d%s%.9s", i + 1, mv->cost > resource ? "X" : " ",
                         mv->name);
            }
            int row = 1 + i % rows;
            size_t len = strlen(buf[row]);
            snprintf(buf[row] + len, sizeof(buf[0]) - len, "%-12s", item);
            n = row + 1 > n ? row + 1 : n;
        }
    }
    else
    {
        if (roundNum > 0)
        {
            const BattleRound *r = &logs[roundNum - 1];
            snprintf(buf[n++], sizeof(buf[0]), "ROUND %d: %.10s %d  %.10s %d", r->round, m->mName,
                     r->mageDamage, w->wName, r->warriorDamage);
        }
        if (playerSide != 0)
        {
            snprintf(buf[n++], sizeof(buf[0]), "%s",
                     statusOf(playerSide, m, w)->stunned ? "STUNNED!"
                     : playerSide == CLASS_MAGE          ? "OUT OF MANA!"
                                                         : "TOO TIRED!");
        }
        snprintf(buf[n++], sizeof(buf[0]), "SPACE: NEXT ROUND  ESC: FINISH");
    }
    for (int i = 0; i < n; i++)
    {
        lines[i] = buf[i];
    }
    return n;
}
