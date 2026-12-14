#ifndef SCREEN_BATTLE_H
#define SCREEN_BATTLE_H
#include "scene.h"
#include "skills.h"
#include "gear.h"
int step_one_round(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                          char playerSide, int playerMove, int offers[MAX_OFFERS], int *offerCount,
                          int gearOffers[MAX_GEAR_OFFERS], int *gearOfferCount, int *restPending);
int player_can_pick(const Mage *m, const Warrior *w, char playerSide);
int build_textbox(const Mage *m, const Warrior *w, char playerSide, int over, int roundNum,
                         const BattleRound *logs, const int offers[], int offerCount,
                         const int gearOffers[], int gearOfferCount, int restPending,
                         char buf[SCENE_TEXT_LINES][48], const char *lines[]);
#endif
