// Arena Battle: tiny 3x5 pixel font for the SDL2 window (issue #31)
//
// Each glyph is drawn as 5 strings of 3 characters: 'X' is a lit pixel.
// Strings make the letters visible right here in the source; font_glyph()
// turns them into bits.

#include <ctype.h>
#include <string.h>

#include "font.h"

typedef struct
{
    char c;
    const char *rows[GLYPH_H];
} Glyph;

static const Glyph GLYPHS[] = {
    {'A', {".X.", "X.X", "XXX", "X.X", "X.X"}},
    {'B', {"XX.", "X.X", "XX.", "X.X", "XX."}},
    {'C', {".XX", "X..", "X..", "X..", ".XX"}},
    {'D', {"XX.", "X.X", "X.X", "X.X", "XX."}},
    {'E', {"XXX", "X..", "XX.", "X..", "XXX"}},
    {'F', {"XXX", "X..", "XX.", "X..", "X.."}},
    {'G', {".XX", "X..", "X.X", "X.X", ".XX"}},
    {'H', {"X.X", "X.X", "XXX", "X.X", "X.X"}},
    {'I', {"XXX", ".X.", ".X.", ".X.", "XXX"}},
    {'J', {"..X", "..X", "..X", "X.X", ".X."}},
    {'K', {"X.X", "X.X", "XX.", "X.X", "X.X"}},
    {'L', {"X..", "X..", "X..", "X..", "XXX"}},
    {'M', {"X.X", "XXX", "XXX", "X.X", "X.X"}},
    {'N', {"XX.", "X.X", "X.X", "X.X", "X.X"}},
    {'O', {".X.", "X.X", "X.X", "X.X", ".X."}},
    {'P', {"XX.", "X.X", "XX.", "X..", "X.."}},
    {'Q', {".X.", "X.X", "X.X", "XX.", ".XX"}},
    {'R', {"XX.", "X.X", "XX.", "X.X", "X.X"}},
    {'S', {".XX", "X..", ".X.", "..X", "XX."}},
    {'T', {"XXX", ".X.", ".X.", ".X.", ".X."}},
    {'U', {"X.X", "X.X", "X.X", "X.X", "XXX"}},
    {'V', {"X.X", "X.X", "X.X", "X.X", ".X."}},
    {'W', {"X.X", "X.X", "XXX", "XXX", "X.X"}},
    {'X', {"X.X", "X.X", ".X.", "X.X", "X.X"}},
    {'Y', {"X.X", "X.X", ".X.", ".X.", ".X."}},
    {'Z', {"XXX", "..X", ".X.", "X..", "XXX"}},
    {'0', {"XXX", "X.X", "X.X", "X.X", "XXX"}},
    {'1', {".X.", "XX.", ".X.", ".X.", "XXX"}},
    {'2', {"XX.", "..X", ".X.", "X..", "XXX"}},
    {'3', {"XX.", "..X", ".X.", "..X", "XX."}},
    {'4', {"X.X", "X.X", "XXX", "..X", "..X"}},
    {'5', {"XXX", "X..", "XX.", "..X", "XX."}},
    {'6', {".XX", "X..", "XXX", "X.X", "XXX"}},
    {'7', {"XXX", "..X", ".X.", ".X.", ".X."}},
    {'8', {"XXX", "X.X", "XXX", "X.X", "XXX"}},
    {'9', {"XXX", "X.X", "XXX", "..X", "XX."}},
    {'-', {"...", "...", "XXX", "...", "..."}},
    {'+', {"...", ".X.", "XXX", ".X.", "..."}},
    {':', {"...", ".X.", "...", ".X.", "..."}},
    {'.', {"...", "...", "...", "...", ".X."}},
    {'!', {".X.", ".X.", ".X.", "...", ".X."}},
    {'?', {"XX.", "..X", ".X.", "...", ".X."}},
    {'/', {"..X", "..X", ".X.", "X..", "X.."}},
    {'(', {".X.", "X..", "X..", "X..", ".X."}},
    {')', {".X.", "..X", "..X", "..X", ".X."}},
    {'[', {"XX.", "X..", "X..", "X..", "XX."}},
    {']', {".XX", "..X", "..X", "..X", ".XX"}},
    {'>', {"X..", ".X.", "..X", ".X.", "X.."}},
    {'%', {"X.X", "..X", ".X.", "X..", "X.X"}},
    {'#', {"X.X", "XXX", "X.X", "XXX", "X.X"}},
    {'~', {"...", ".X.", "X.X", "...", "..."}},
};

int font_glyph(char c, uint8_t rows[GLYPH_H])
{
    memset(rows, 0, GLYPH_H);
    char up = (char)toupper((unsigned char)c);
    for (size_t i = 0; i < sizeof(GLYPHS) / sizeof(GLYPHS[0]); i++)
    {
        if (GLYPHS[i].c != up)
        {
            continue;
        }
        for (int r = 0; r < GLYPH_H; r++)
        {
            for (int col = 0; col < GLYPH_W; col++)
            {
                if (GLYPHS[i].rows[r][col] == 'X')
                {
                    rows[r] |= (uint8_t)(1u << (GLYPH_W - 1 - col));
                }
            }
        }
        return 1;
    }
    return 0;
}

int font_text_width(const char *text, int scale)
{
    if (text == NULL || text[0] == '\0' || scale < 1)
    {
        return 0;
    }
    return ((int)strlen(text) * FONT_ADVANCE - 1) * scale;
}

void font_draw_text(Framebuffer *fb, int x, int y, const char *text,
                    uint32_t color, int scale)
{
    if (fb == NULL || text == NULL || scale < 1)
    {
        return;
    }
    for (const char *p = text; *p != '\0'; p++, x += FONT_ADVANCE * scale)
    {
        uint8_t rows[GLYPH_H];
        font_glyph(*p, rows);
        for (int r = 0; r < GLYPH_H; r++)
        {
            for (int col = 0; col < GLYPH_W; col++)
            {
                if (rows[r] & (1u << (GLYPH_W - 1 - col)))
                {
                    gfx_fill_rect(fb, x + col * scale, y + r * scale, scale, scale, color);
                }
            }
        }
    }
}
