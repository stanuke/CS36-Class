#ifndef SPRITE4B_H
#define SPRITE4B_H
#include "gfx.h"
#include "palette.h"
typedef struct
{
    int w, h, ax, ay;
    uint8_t pal[16];
    uint8_t pixels[];
} Sprite4;
typedef enum
{
    LOOP,
    ONCE,
    HOLD
} LoopMode;
typedef struct
{
    char name[32];
    int count, ticks;
    LoopMode mode;
} Clip;
typedef struct
{
    int count;
    Clip clips[32];
} Manifest;
Sprite4 *sprite4_load(const char *path);
// A nonnegative tint replaces every opaque pixel (flash or silhouette).
void sprite4_draw(Framebuffer *fb, const Sprite4 *s, int x, int y, int flip, int tint,
                  const uint8_t *remap);
int manifest_load(Manifest *m, const char *path);
#endif
