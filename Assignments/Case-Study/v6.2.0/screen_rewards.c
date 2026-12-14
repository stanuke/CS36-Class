// Arena Battle: the reward screen (plan 4.1, 4.3)
//
// After a round the player may be offered a skill and then gear; the battle
// hands the screen over until both are taken or skipped.

#include "screen_battle.h"

void rewards_key(Game *g, int key) { battle_key(g, key); }
void rewards_tick(Game *g) { battle_tick(g); }
void rewards_draw(Game *g, Framebuffer *fb) { battle_draw(g, fb); }
