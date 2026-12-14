#ifndef STAGE_H
#define STAGE_H
#include "anim.h"
#include "events.h"
#include "hud.h"
#include "sprite2b.h"
typedef struct
{
    Sprite2B *legacy[2];
    Meters shown[2]; // what the bars show now; game_tick slides them (plan 2.4)
    int hold[2];      // ticks the HP lag segment still waits
    // Per fighter (0 mage, 1 warrior): its state machine and the clips of
    // each view (0 front, 1 back) from <class>/<view>/anim.txt.
    Animator anim[2];
    int flash[2]; // tick the white hit flash ends (plan 2.5)
    Manifest clips[2][2];
} Stage;
void stage_init(Stage *s, const char *root, const Mage *m, const Warrior *w);
void stage_close(Stage *s);
void stage_draw(Framebuffer *fb, Stage *s, const Mage *m, const Warrior *w, char side, int tick);
// 0 for the mage, 1 for the warrior (events name sides 'M' / 'W').
static inline int stage_slot(char side) { return side == 'W'; }
// Where fighter (0 mage, 1 warrior) stands: feet at (*x, *y), sprite *size
// pixels tall. The player's fighter is the back view on the left.
void stage_spot(char side, int fighter, int *x, int *y, int *size);
// Starts the animation an event calls for: attack, hit or faint.
void stage_react(Stage *s, const BattleEvent *e, int tick);
// Ticks the white hit flash lasts: two presented frames at ARENA_FPS.
int flash_ticks(void);
// Shifts the arena (everything above the message panel) by dx, dy for a
// screen shake; the edge it uncovers is filled with ink.
void stage_shake(Framebuffer *fb, int dx, int dy);
#endif
