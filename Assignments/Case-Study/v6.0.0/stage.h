#ifndef STAGE_H
#define STAGE_H
#include "hud.h"
#include "sprite2b.h"
typedef struct
{
    Sprite2B *legacy[2];
    Meters shown[2];
} Stage;
void stage_init(Stage *s, const char *root, const Mage *m, const Warrior *w);
void stage_close(Stage *s);
void stage_draw(Framebuffer *fb, Stage *s, const Mage *m, const Warrior *w, char side, int tick);
#endif
