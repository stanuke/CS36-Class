// Arena Battle: 2-bit (4-color) retro sprite loader and blitter

#ifndef SPRITE2B_H
#define SPRITE2B_H

#include <stdint.h>

#include "gfx.h"

/**
 * @brief Retro 2-bit-per-pixel sprite (indices 0..3, packed 4 pixels per byte).
 *        Index 0 is treated as transparent during blitting.
 */
typedef struct
{
    int width;
    int height;
    uint8_t *packed;
} Sprite2B;

/**
 * @brief Loads a 2-bit text grid sprite file (digits 0..3, '#' comments ignored).
 * @return Newly allocated Sprite2B, or NULL on invalid format or I/O failure.
 */
Sprite2B *sprite2b_load(const char *path);

/**
 * @brief Loads "<base_dir>/<class_name>/<pose>.txt" (e.g. "sprites/mage/idle.txt").
 */
Sprite2B *sprite2b_load_class(const char *base_dir, const char *class_name, const char *pose);

/** @brief Frees a Sprite2B (safe on NULL). */
void sprite2b_destroy(Sprite2B *s);

/** @brief Returns the 2-bit palette index (0..3) at (x, y), or 0 if out of bounds. */
uint8_t sprite2b_get(const Sprite2B *s, int x, int y);

/**
 * @brief Blits a 2-bit sprite into fb using palette[1..3] (palette[0] is transparent).
 * @param scale  Integer pixel scale (>= 1).
 * @param flip_x Non-zero mirrors the sprite horizontally.
 */
void gfx_blit_sprite2b(Framebuffer *fb, const Sprite2B *s, const uint32_t palette[4],
                       int x, int y, int scale, int flip_x);

#endif // SPRITE2B_H
