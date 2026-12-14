#include "ui.h"
#include "layout.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct
{
    char path[256];
    Sprite4 *s;
} cache[512];
static int used;
Sprite4 *art(const char *path)
{
    for (int i = 0; i < used; i++)
        if (!strcmp(cache[i].path, path))
            return cache[i].s;
    if (used >= 512 || strlen(path) >= sizeof cache[0].path)
        return NULL;
    strcpy(cache[used].path, path);
    return cache[used++].s = sprite4_load(path);
}
void ui_init(void)
{
    palette_load("sprites/palette.txt");
    fonts_init();
}
void ui_close(void)
{
    while (used)
        free(cache[--used].s);
}
static void box(Framebuffer *fb, int x, int y, int w, int h, int c)
{
    gfx_fill_rect(fb, x, y, w, h, palette[c]);
}
static int slice(int i, int dst, int src)
{
    int edge = src / 3;
    if (edge > dst / 2)
        edge = dst / 2;
    return i < edge ? i : i >= dst - edge ? src - dst + i : edge + (i - edge) % (src - 2 * edge);
}
static void frame(Framebuffer *fb, Sprite4 *s, int x, int y, int w, int h)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
        {
            int k = slice(j, h, s->h) * s->w + slice(i, w, s->w);
            int local = (s->pixels[k / 2] >> (4 * (k % 2))) & 15;
            if (local)
                gfx_put_pixel(fb, x + i, y + j, palette[s->pal[local]]);
        }
}
void ui_window(Framebuffer *fb, int x, int y, int w, int h, Style style)
{
    static const char *paths[] = {"sprites/ui/window_normal.txt",
                                  "sprites/ui/window_highlighted.txt",
                                  "sprites/ui/window_disabled.txt", "sprites/ui/window_pause.txt"};
    Sprite4 *s = art(paths[style]);
    if (s)
    {
        frame(fb, s, x, y, w, h);
        return;
    }
    box(fb, x, y, w, h, INK);
    box(fb, x + 2, y + 2, w - 4, h - 4, style == HIGHLIGHT ? GOLD : PARCHMENT);
    box(fb, x + 4, y + 4, w - 8, h - 9, style == DISABLED ? SILVER : CREAM);
    for (int i = 0; i < 4; i++)
        box(fb, x + ((i & 1) ? w - 6 : 3), y + ((i & 2) ? h - 6 : 3), 3, 3, GOLD);
}
int bar_width(int w, int v, int total)
{
    return total <= 0 || v <= 0 ? 0 : v >= total ? w : (int)((long long)w * v / total);
}
void ui_bar(Framebuffer *fb, int x, int y, int w, int h, int value, int total, int lag, int color)
{
    box(fb, x - 1, y - 1, w + 2, h + 2, INK);
    box(fb, x, y, w, h, SLATE);
    box(fb, x, y, bar_width(w, lag, total), h, WHITE);
    box(fb, x, y, bar_width(w, value, total), h, color);
    for (int i = 1; i < 10; i++)
        box(fb, x + i * w / 10, y, 1, h, CHARCOAL);
}
void ui_icon(Framebuffer *fb, IconId id, int x, int y)
{
    static const char *names[] = {"mage",        "warrior", "hp",      "mp",        "st",
                                  "xp",          "burn",    "stun",    "lifesteal", "none",
                                  "weapon",      "armor",   "trinket", "lock",      "arrow_left",
                                  "arrow_right", "star"};
    static const int colors[] = {ROYAL,   CRIMSON, GREEN,  ROYAL, DARK_GOLD, DARK_GOLD,
                                 CRIMSON, VIOLET,  FOREST, SLATE, CRIMSON,   STEEL,
                                 VIOLET,  SLATE,   ROYAL,  ROYAL, DARK_GOLD};
    char path[96];
    snprintf(path, sizeof path, "sprites/%s/%s.txt", id == LEFT || id == RIGHT ? "ui" : "icons",
             names[id]);
    Sprite4 *s = art(path);
    if (s)
        sprite4_draw(fb, s, x + s->ax, y + s->ay, 0, -1, NULL);
    else
    {
        gfx_fill_ellipse(fb, x + 8, y + 8, 7, 7, palette[colors[id]]);
        ui_text(fb, SMALL, x + 8, y + 5, (char[]){"MWHMSXFS+*WAT!<>*"[id], 0}, WHITE, CENTER);
    }
}
void ui_card(Framebuffer *fb, int x, int y, int w, int h, int rarity, Style style)
{
    const int colors[] = {SILVER, LEAF, SKY, VIOLET, GOLD};
    const char *names[] = {"common", "uncommon", "rare", "epic", "legendary"};
    char path[96];
    snprintf(path, sizeof path, "sprites/ui/card_%s.txt", names[rarity]);
    Sprite4 *s = art(path);
    ui_window(fb, x, y, w, h, style);
    if (s && style != DISABLED)
        frame(fb, s, x, y, w, h);
    else
    {
        box(fb, x + 3, y + 3, w - 6, 3, style == DISABLED ? STEEL : colors[rarity]);
        box(fb, x + 3, y + h - 6, w - 6, 3, style == DISABLED ? STEEL : colors[rarity]);
    }
}
void ui_cursor(Framebuffer *fb, int x, int y, int tick)
{
    int f = (tick / 16) % 2;
    Sprite4 *s = art(f ? "sprites/ui/cursor_1.txt" : "sprites/ui/cursor_0.txt");
    if (s)
        sprite4_draw(fb, s, x, y, 0, -1, NULL);
    else
    {
        x += f * 2;
        gfx_fill_triangle(fb, x - 5, y - 6, x + 4, y, x - 5, y + 6, palette[CRIMSON]);
    }
}
int ui_visible(int x, int y, int level)
{
    static const int b[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    return b[y & 3][x & 3] < 2 * level;
}
void ui_dim(Framebuffer *fb, int level)
{
    for (int y = 0; y < fb->height; y++)
        for (int x = 0; x < fb->width; x++)
            if (ui_visible(x, y, level))
                gfx_put_pixel(fb, x, y, palette[INK]);
}
void ui_banner(Framebuffer *fb, int y, int h, int color, const char *text, int level)
{
    if (level <= 0)
        return;
    static uint32_t pixels[CANVAS_W * BANNER_H];
    if (h > BANNER_H)
        h = BANNER_H;
    Framebuffer strip = {CANVAS_W, h, pixels};
    fb_clear(&strip, palette[color]);
    box(&strip, 0, 2, CANVAS_W, 2, BUTTER);
    box(&strip, 0, h - 4, CANVAS_W, 2, BUTTER);
    const char *theme = color == GOLD      ? "gold"
                        : color == CRIMSON ? "crimson"
                        : color == ROYAL   ? "mage"
                        : color == RED     ? "warrior"
                                           : "slate";
    for (int i = 0; i < 20; i++)
    {
        char path[96];
        snprintf(path, sizeof path, "sprites/ui/banner_%s_%s.txt", theme,
                 i == 0    ? "left"
                 : i == 19 ? "right"
                           : "mid");
        Sprite4 *s = art(path);
        if (s)
            sprite4_draw(&strip, s, i * 32, 0, 0, -1, NULL);
    }
    int scale = ui_width(TITLE, text) * 3 <= CANVAS_W - 12   ? 3
                : ui_width(TITLE, text) * 2 <= CANVAS_W - 12 ? 2
                                                             : 1;
    ui_text(&strip, TITLE, CANVAS_W / 2, (h - 12 * scale) / 2, text, CREAM,
            CENTER | OUTLINE |
                (scale == 3   ? TRIPLE
                 : scale == 2 ? DOUBLE
                              : 0));
    for (int j = 0; j < h; j++)
        for (int i = 0; i < CANVAS_W; i++)
            if (ui_visible(i, j, level))
                gfx_put_pixel(fb, i, y + j, pixels[j * CANVAS_W + i]);
}
void ui_text_fade(Framebuffer *fb, Font font, int x, int y, const char *str, int color, int flags,
                  int level)
{
    enum
    {
        PAD = 4,
        ROWS = 12 * 3 + 2 * PAD
    };
    if (level >= 8)
    {
        ui_text(fb, font, x, y, str, color, flags);
        return;
    }
    if (level <= 0)
        return;
    // Draw into a clear strip, then copy the lit pixels the dither keeps.
    // Palette colours are opaque, so 0 marks an empty pixel.
    static uint32_t pixels[CANVAS_W * ROWS];
    Framebuffer strip = {CANVAS_W, ROWS, pixels};
    fb_clear(&strip, 0);
    ui_text(&strip, font, x, PAD, str, color, flags);
    for (int j = 0; j < ROWS; j++)
        for (int i = 0; i < CANVAS_W; i++)
            if (pixels[j * CANVAS_W + i] && ui_visible(i, y - PAD + j, level))
                gfx_put_pixel(fb, i, y - PAD + j, pixels[j * CANVAS_W + i]);
}
void ui_scroll_text(Framebuffer *fb, const LogLine *lines, int count, int offset)
{
    int last = count > LOG_ROWS ? count - LOG_ROWS : 0;
    if (offset < 0)
        offset = 0;
    if (offset > last)
        offset = last;
    for (int i = 0; i < LOG_ROWS && offset + i < count; i++)
    {
        const LogLine *l = lines + offset + i;
        ui_text(fb, l->font, 24, LOG_TOP + i * LOG_STEP, l->text, l->color, 0);
    }
    int h = LOG_ROWS * LOG_STEP, thumb = last ? h * LOG_ROWS / count : h;
    if (thumb < 8)
        thumb = 8;
    box(fb, 610, LOG_TOP, 6, h, PARCHMENT);
    box(fb, 610, LOG_TOP + (last ? (h - thumb) * offset / last : 0), 6, thumb, DARK_GOLD);
}
