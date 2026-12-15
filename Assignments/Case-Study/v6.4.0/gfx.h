// Arena Battle: 2D software framebuffer and clipped raster primitives

#ifndef GFX_H
#define GFX_H

#include <stdint.h>

/**
 * @brief In-memory 32-bit ARGB framebuffer (0xAARRGGBB).
 */
typedef struct
{
    int width;
    int height;
    uint32_t *pixels;
} Framebuffer;

/** @brief Packs 8-bit RGB channels into opaque 0xFFRRGGBB. */
uint32_t gfx_rgb(uint8_t r, uint8_t g, uint8_t b);

/** @brief Extracts the red, green, or blue channel from 0xAARRGGBB. */
uint8_t gfx_r(uint32_t color);
uint8_t gfx_g(uint32_t color);
uint8_t gfx_b(uint32_t color);

/** @brief Linearly interpolates between colors a and b (t clamped to [0, 1]). */
uint32_t gfx_lerp_color(uint32_t a, uint32_t b, double t);

/** @brief Allocates a zeroed framebuffer, or returns NULL on invalid size / OOM. */
Framebuffer *fb_create(int width, int height);

/** @brief Frees a framebuffer and its pixel buffer (safe on NULL). */
void fb_destroy(Framebuffer *fb);

/** @brief Fills every pixel in fb with color. */
void fb_clear(Framebuffer *fb, uint32_t color);

/** @brief Plots a single pixel; out-of-bounds coordinates are safely ignored. */
void gfx_put_pixel(Framebuffer *fb, int x, int y, uint32_t color);

/** @brief Reads a pixel, returning 0 if fb is NULL or (x, y) is out of bounds. */
uint32_t gfx_get_pixel(const Framebuffer *fb, int x, int y);

/** @brief Draws a filled, clipped axis-aligned rectangle. */
void gfx_fill_rect(Framebuffer *fb, int x, int y, int w, int h, uint32_t color);

/** @brief Draws a clipped vertical gradient rectangle from top to bottom. */
void gfx_fill_gradient_v(Framebuffer *fb, int x, int y, int w, int h,
                         uint32_t top, uint32_t bottom);

/** @brief Draws a filled, clipped ellipse centered at (cx, cy). */
void gfx_fill_ellipse(Framebuffer *fb, int cx, int cy, int rx, int ry, uint32_t color);

/** @brief Draws a clipped line segment using Bresenham's algorithm. */
void gfx_draw_line(Framebuffer *fb, int x0, int y0, int x1, int y1, uint32_t color);

/** @brief Draws a filled, clipped triangle. */
void gfx_fill_triangle(Framebuffer *fb, int x0, int y0, int x1, int y1,
                       int x2, int y2, uint32_t color);

#endif // GFX_H
