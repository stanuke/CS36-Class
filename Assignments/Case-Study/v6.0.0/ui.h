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
void ui_paragraph(Framebuffer *fb, Font font, int x, int y, const char *str, int color, int flags,
                  int width);
#endif
