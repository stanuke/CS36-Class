#include "ui.h"
#include "asset_reader.h"
#include "font.h"
#include <string.h>
#include <stdlib.h>

static const int widths[] = {5, 6, 12}, heights[] = {7, 10, 12};
typedef struct
{
    uint16_t rows[95][12];
} GlyphSet;
static GlyphSet fonts[FONT_COUNT];
int font_load(Font f, const char *path)
{
    Reader r;
    if (!reader_open(&r, path))
        return 0;
    GlyphSet set = {0};
    int seen[95] = {0}, rc;
    while ((rc = reader_next(&r, 0)) == 1)
    {
        if (!strcmp(r.text, "char SPACE"))
            strcpy(r.text, "char  ");
        if (strncmp(r.text, "char ", 5) || strlen(r.text) != 6)
            return reader_close(&r, 0);
        int ch = r.text[5] - 32;
        if (ch < 0 || ch >= 95 || seen[ch]++)
            return reader_close(&r, 0);
        for (int y = 0; y < heights[f]; y++)
        {
            if (reader_next(&r, 1) != 1 || strlen(r.text) != (size_t)widths[f] ||
                strspn(r.text, ".#") != strlen(r.text))
                return reader_close(&r, 0);
            for (int x = 0; x < widths[f]; x++)
                if (r.text[x] == '#')
                    set.rows[ch][y] |= 1 << x;
        }
    }
    for (int i = 0; i < 95; i++)
        if (!seen[i])
        {
            fprintf(stderr, "%s: missing glyph %d\n", path, 32 + i);
            return reader_close(&r, 0);
        }
    if (!reader_close(&r, rc == 0))
        return 0;
    fonts[f] = set;
    return 1;
}

// A compact built-in typeface keeps menus legible before the art pack arrives.
static void fallback(Font f)
{
    static const char *letters[] = {
        "0e11111f111111", "1e11111e11111e", "0f10101010100f", "1e11111111111e", "1f10101e10101f",
        "1f10101e101010", "0f10101311110e", "1111111f111111", "0e04040404040e", "0702020212120c",
        "11121418141211", "1010101010101f", "111b1515111111", "11191513111111", "0e11111111110e",
        "1e11111e101010", "0e11111115120d", "1e11111e141211", "0f10100e01011e", "1f040404040404",
        "1111111111110e", "11111111110a04", "11111115151b11", "11110a040a1111", "11110a04040404",
        "1f01020408101f", "0e11131519110e", "040c040404040e", "0e11010204081f", "1e01010e01011e",
        "02060a121f0202", "1f10101e01011e", "0e10101e11110e", "1f010204080808", "0e11110e11110e",
        "0e11110f01010e", "00000e010f110f", "10101e1111111e", "00000f1010100f", "01010f1111110f",
        "00000e111f100e", "0609081c080808", "0f11110f01010e", "10101e11111111", "04000c0404040e",
        "0200060202020c", "10101214181412", "0c04040404040e", "00001a15151515", "00001e11111111",
        "00000e1111110e", "1e11111e101010", "0f11110f010101", "00001619101010", "00000f100e011e",
        "08081c08080906", "0000111111130d", "00001111110a04", "0000111115150a", "0000110a040a11",
        "1111110f01010e", "00001f0204081f"};
    const char *keys = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789abcdefghijklmnopqrstuvwxyz";
    for (int c = 32; c <= 126; c++)
    {
        const char *key = strchr(keys, c);
        uint8_t tiny[5];
        if (!key && !font_glyph(c, tiny) && c != ' ')
            font_glyph('?', tiny);
        int shift = f == BODY && strchr("gjpqy", c) ? 2 : 0;
        for (int y = 0; y < (f == TITLE ? 12 : 7); y++)
        {
            int row = y * 7 / (f == TITLE ? 12 : 7);
            const char *hex = key ? letters[key - keys] + 2 * row : NULL;
            int bits = key ? strtol((char[]){hex[0], hex[1], 0}, NULL, 16) : tiny[row * 5 / 7] << 1;
            for (int x = 0; x < (f == TITLE ? 10 : 5); x++)
                if (bits & (16 >> (f == TITLE ? x / 2 : x)))
                    fonts[f].rows[c - 32][y + shift] |= 1 << x;
        }
    }
}
void fonts_init(void)
{
    const char *paths[] = {"fonts/small5x7.txt", "fonts/body6x10.txt", "fonts/title12x12.txt"};
    for (int f = 0; f < FONT_COUNT; f++)
        if (!font_load(f, paths[f]))
        {
            memset(&fonts[f], 0, sizeof fonts[f]);
            fallback(f);
        }
}
int ui_width(Font f, const char *str) { return *str ? (int)strlen(str) * (widths[f] + 1) - 1 : 0; }
int ui_wrap(Font f, const char *str, int width)
{
    int max = (width + 1) / (widths[f] + 1);
    if (max < 1)
        max = 1;
    int n = 0, space = 0;
    while (str[n] && str[n] != '\n' && n < max)
    {
        if (str[n] == ' ')
            space = n;
        n++;
    }
    return n == max && str[n] && str[n] != ' ' && str[n] != '\n' && space ? space : n;
}
static void draw(Framebuffer *fb, Font f, int x, int y, const char *str, int n, int color,
                 int scale)
{
    for (int i = 0; i < n; i++)
    {
        int c = (unsigned char)str[i];
        if (c < 32 || c > 126)
            c = '?';
        for (int j = 0; j < heights[f]; j++)
        {
            unsigned bits = fonts[f].rows[c - 32][j];
            for (int k = 0; bits; k++, bits >>= 1)
                if (bits & 1)
                    gfx_fill_rect(fb, x + scale * k, y + scale * j, scale, scale, palette[color]);
        }
        x += (widths[f] + 1) * scale;
    }
}
void ui_paragraph(Framebuffer *fb, Font f, int x, int y, const char *str, int color, int flags,
                  int width)
{
    int scale = flags & TRIPLE ? 3 : flags & DOUBLE ? 2 : 1;
    while (*str && y < fb->height)
    {
        int n = ui_wrap(f, str, width / scale);
        int left = x - (flags & CENTER ? ((widths[f] + 1) * n - 1) * scale / 2 : 0);
        if (flags & SHADOW)
            draw(fb, f, left + 1, y + 1, str, n, INK, scale);
        if (flags & OUTLINE)
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++)
                    if (dx || dy)
                        draw(fb, f, left + dx, y + dy, str, n, INK, scale);
        draw(fb, f, left, y, str, n, color, scale);
        str += n;
        if (*str == ' ' || *str == '\n')
            str++;
        y += scale * (heights[f] + 3);
    }
}
void ui_text(Framebuffer *fb, Font f, int x, int y, const char *str, int color, int flags)
{
    ui_paragraph(fb, f, x, y, str, color, flags, 65535);
}
