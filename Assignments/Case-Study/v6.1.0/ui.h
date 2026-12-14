#ifndef UI_H
#define UI_H
#include "sprite4b.h"
typedef enum
{
    SMALL,
    BODY,
    TITLE,
    FONT_COUNT
} Font;
enum
{
    SHADOW = 1,
    OUTLINE = 2,
    CENTER = 4,
    TRIPLE = 8,
    DOUBLE = 16
};
int font_load(Font font, const char *path);
void fonts_init(void);
int ui_width(Font font, const char *text);
int ui_wrap(Font font, const char *text, int width);
void ui_text(Framebuffer *fb, Font font, int x, int y, const char *str, int color, int flags);
// ui_text faded in with the Bayer dither: level 8 is solid, 0 draws nothing.
void ui_text_fade(Framebuffer *fb, Font font, int x, int y, const char *str, int color, int flags,
                  int level);
void ui_paragraph(Framebuffer *fb, Font font, int x, int y, const char *str, int color, int flags,
                  int width);
typedef enum
{
    NORMAL,
    HIGHLIGHT,
    DISABLED,
    PAUSE
} Style;
typedef enum
{
    ICON_MAGE,
    ICON_WARRIOR,
    HP,
    MP,
    ST,
    XP,
    BURN,
    STUN,
    DRAIN,
    NONE,
    WEAPON,
    ARMOR,
    TRINKET,
    LOCK,
    LEFT,
    RIGHT,
    STAR
} IconId;
typedef struct
{
    char text[128];
    int color;
    Font font;
} LogLine;
void ui_init(void);
void ui_close(void);
Sprite4 *art(const char *path);
void ui_window(Framebuffer *fb, int x, int y, int w, int h, Style style);
int bar_width(int w, int value, int total);
void ui_bar(Framebuffer *fb, int x, int y, int w, int h, int value, int total, int lag, int color);
void ui_icon(Framebuffer *fb, IconId id, int x, int y);
void ui_card(Framebuffer *fb, int x, int y, int w, int h, int rarity, Style style);
void ui_cursor(Framebuffer *fb, int x, int y, int tick);
void ui_dim(Framebuffer *fb, int level);
void ui_banner(Framebuffer *fb, int y, int h, int color, const char *text, int level);
void ui_scroll_text(Framebuffer *fb, const LogLine *lines, int count, int offset);
int ui_visible(int x, int y, int level);
#endif
