#ifndef HUD_H
#define HUD_H
#include "battle.h"
#include "ui.h"
typedef struct
{
    int hp, resource, lag;
} Meters;
Meters meters(char side, const Mage *m, const Warrior *w);
// Bar animation (plan 2.4), one call per 60 Hz tick: HP and the resource
// slide toward target; after a hit the white lag segment stays at the old HP
// until LAG_HOLD ticks after the HP bar stops, then drains down to it.
// *hold counts that wait.
enum
{
    LAG_HOLD = 20
};
void meters_step(Meters *shown, Meters target, int *hold);
void hud(Framebuffer *fb, const Mage *m, const Warrior *w, char side, int player, Meters shown);
#endif
