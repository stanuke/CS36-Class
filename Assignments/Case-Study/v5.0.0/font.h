// Arena Battle: tiny 3x5 pixel font for the SDL2 window (issue #31)

#ifndef FONT_H
#define FONT_H

#include <stdint.h>

#include "gfx.h"

#define GLYPH_W 3       // glyph width in pixels
#define GLYPH_H 5       // glyph height in pixels
#define FONT_ADVANCE 4 // glyph width + 1 pixel gap

/**
 * @brief The 5 rows of a glyph, 3 bits each (bit 2 = left pixel).
 *        Lowercase is drawn as uppercase.
 * @return 1 if c has a glyph (rows filled in), 0 if not (rows all 0,
 *         drawn as a blank, like a space).
 */
int font_glyph(char c, uint8_t rows[GLYPH_H]);

/** @brief Width in pixels of text drawn at scale (no trailing gap). */
int font_text_width(const char *text, int scale);

/** @brief Draws text with its top-left corner at (x, y); clipped like every gfx call. */
void font_draw_text(Framebuffer *fb, int x, int y, const char *text,
                    uint32_t color, int scale);

#endif // FONT_H
