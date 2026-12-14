// Arena Battle: the rest stop screen (plan 4.1, 4.4)
//
// Every REST_EVERY rounds the player picks rest or a side battle; the battle
// hands the screen over until the choice is made.

#include "screen_battle.h"

void rest_key(Game *g, int key) { battle_key(g, key); }
void rest_tick(Game *g) { battle_tick(g); }
void rest_draw(Game *g, Framebuffer *fb) { battle_draw(g, fb); }
