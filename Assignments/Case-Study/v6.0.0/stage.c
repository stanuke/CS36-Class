#include "stage.h"
#include "layout.h"
#include <stdio.h>
void stage_init(Stage *s, const char *root, const Mage *m, const Warrior *w)
{
    *s = (Stage){0};
    for (int i = 0; i < 2; i++)
    {
        s->legacy[i] = sprite2b_load_class(root, i ? "warrior" : "mage", "idle");
        s->shown[i] = meters(i ? 'W' : 'M', m, w);
    }
}
void stage_close(Stage *s)
{
    for (int i = 0; i < 2; i++)
        sprite2b_destroy(s->legacy[i]);
}
static void backdrop(Framebuffer *fb)
{
    gfx_fill_gradient_v(fb, 0, 0, CANVAS_W, 144, palette[SKY], palette[ICE]);
    gfx_fill_rect(fb, 0, 144, CANVAS_W, 120, palette[BUTTER]);
    for (int i = 0; i < 21; i++)
    {
        int x = i * 32;
        gfx_fill_rect(fb, x, 86, 31, 58, palette[WOOD]);
        gfx_fill_rect(fb, x, 88, 30, 54, palette[PARCHMENT]);
        gfx_fill_ellipse(fb, x + 15, 110, 10, 11, palette[LEATHER]);
        gfx_fill_rect(fb, x + 5, 110, 21, 26, palette[LEATHER]);
        if (i % 4 == 0)
            gfx_fill_rect(fb, x + 4, 81, 22, 34, palette[CRIMSON]);
    }
}
void stage_draw(Framebuffer *fb, Stage *s, const Mage *m, const Warrior *w, char side, int tick)
{
    backdrop(fb);
    for (int back = 0; back <= 1; back++)
    {
        int i = back ? (side == 'W') : (side != 'W');
        int x = back ? PLAYER_X : FOE_X, y = back ? PLAYER_Y : FOE_Y, r = back ? 112 : 88;
        gfx_fill_ellipse(fb, x, y, r, 17, palette[WOOD]);
        gfx_fill_ellipse(fb, x, y - 4, r, 15, palette[PARCHMENT]);
        char path[128];
        snprintf(path, sizeof path, "sprites/%s/%s/idle_0.txt", i ? "warrior" : "mage",
                 back ? "back" : "front");
        Sprite4 *sprite = art(path);
        if (sprite || !s->legacy[i])
            sprite4_draw(fb, sprite, x, y, 0, -1, NULL);
        else
        {
            uint32_t colors[] = {0, palette[INK], palette[i ? CRIMSON : ROYAL],
                                 palette[i ? BUTTER : ICE]};
            int size = back ? 128 : 96;
            gfx_blit_sprite2b(fb, s->legacy[i], colors, x - size / 2,
                              y - size - (tick / 20) % 2 * 2, size / 16, !back);
        }
        hud(fb, m, w, i ? 'W' : 'M', back, s->shown[i]);
    }
}
