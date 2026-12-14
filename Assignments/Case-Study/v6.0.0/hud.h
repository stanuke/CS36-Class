#ifndef HUD_H
#define HUD_H
#include "battle.h"
#include "ui.h"
typedef struct
{
    int hp, resource, lag;
} Meters;
Meters meters(char side, const Mage *m, const Warrior *w);
void hud(Framebuffer *fb, const Mage *m, const Warrior *w, char side, int player, Meters shown);
#endif
