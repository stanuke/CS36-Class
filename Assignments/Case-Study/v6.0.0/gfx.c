// Arena Battle: 2D software framebuffer and clipped raster primitives

#include <stdlib.h>

#include "gfx.h"

uint32_t gfx_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

uint8_t gfx_r(uint32_t color) { return (uint8_t)((color >> 16) & 0xFFu); }
uint8_t gfx_g(uint32_t color) { return (uint8_t)((color >> 8) & 0xFFu); }
uint8_t gfx_b(uint32_t color) { return (uint8_t)(color & 0xFFu); }

uint32_t gfx_lerp_color(uint32_t a, uint32_t b, double t)
{
    if (t < 0.0)
    {
        t = 0.0;
    }
    if (t > 1.0)
    {
        t = 1.0;
    }
    uint8_t r = (uint8_t)(gfx_r(a) + (gfx_r(b) - gfx_r(a)) * t + 0.5);
    uint8_t g = (uint8_t)(gfx_g(a) + (gfx_g(b) - gfx_g(a)) * t + 0.5);
    uint8_t bl = (uint8_t)(gfx_b(a) + (gfx_b(b) - gfx_b(a)) * t + 0.5);
    return gfx_rgb(r, g, bl);
}

Framebuffer *fb_create(int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        return NULL;
    }
    size_t count = (size_t)width * (size_t)height;
    if (count / (size_t)width != (size_t)height)
    {
        return NULL;
    }

    Framebuffer *fb = malloc(sizeof(Framebuffer));
    if (fb == NULL)
    {
        return NULL;
    }
    fb->pixels = calloc(count, sizeof(uint32_t));
    if (fb->pixels == NULL)
    {
        free(fb);
        return NULL;
    }
    fb->width = width;
    fb->height = height;
    return fb;
}

void fb_destroy(Framebuffer *fb)
{
    if (fb == NULL)
    {
        return;
    }
    free(fb->pixels);
    free(fb);
}

void fb_clear(Framebuffer *fb, uint32_t color)
{
    if (fb == NULL || fb->pixels == NULL)
    {
        return;
    }
    size_t count = (size_t)fb->width * (size_t)fb->height;
    for (size_t i = 0; i < count; i++)
    {
        fb->pixels[i] = color;
    }
}

void gfx_put_pixel(Framebuffer *fb, int x, int y, uint32_t color)
{
    if (fb == NULL || fb->pixels == NULL)
    {
        return;
    }
    if (x < 0 || y < 0 || x >= fb->width || y >= fb->height)
    {
        return;
    }
    fb->pixels[(size_t)y * (size_t)fb->width + (size_t)x] = color;
}

uint32_t gfx_get_pixel(const Framebuffer *fb, int x, int y)
{
    if (fb == NULL || fb->pixels == NULL)
    {
        return 0;
    }
    if (x < 0 || y < 0 || x >= fb->width || y >= fb->height)
    {
        return 0;
    }
    return fb->pixels[(size_t)y * (size_t)fb->width + (size_t)x];
}

// Clips [start, start + len) against [0, limit); returns 0 if empty.
static int clip_span(int start, int len, int limit, int *out_start, int *out_end)
{
    if (len <= 0 || limit <= 0)
    {
        return 0;
    }
    int end = (start > limit - len) ? limit : start + len;
    if (start < 0)
    {
        start = 0;
    }
    if (start >= end)
    {
        return 0;
    }
    *out_start = start;
    *out_end = end;
    return 1;
}

void gfx_fill_rect(Framebuffer *fb, int x, int y, int w, int h, uint32_t color)
{
    if (fb == NULL || fb->pixels == NULL)
    {
        return;
    }
    int x0, x1, y0, y1;
    if (!clip_span(x, w, fb->width, &x0, &x1) ||
        !clip_span(y, h, fb->height, &y0, &y1))
    {
        return;
    }
    for (int py = y0; py < y1; py++)
    {
        size_t row = (size_t)py * (size_t)fb->width;
        for (int px = x0; px < x1; px++)
        {
            fb->pixels[row + (size_t)px] = color;
        }
    }
}

void gfx_fill_gradient_v(Framebuffer *fb, int x, int y, int w, int h,
                         uint32_t top, uint32_t bottom)
{
    if (fb == NULL || fb->pixels == NULL || h <= 0)
    {
        return;
    }
    int x0, x1, y0, y1;
    if (!clip_span(x, w, fb->width, &x0, &x1) ||
        !clip_span(y, h, fb->height, &y0, &y1))
    {
        return;
    }
    double denom = (h > 1) ? (double)(h - 1) : 1.0;
    for (int py = y0; py < y1; py++)
    {
        double t = (double)(py - y) / denom;
        uint32_t c = gfx_lerp_color(top, bottom, t);
        size_t row = (size_t)py * (size_t)fb->width;
        for (int px = x0; px < x1; px++)
        {
            fb->pixels[row + (size_t)px] = c;
        }
    }
}

void gfx_fill_ellipse(Framebuffer *fb, int cx, int cy, int rx, int ry, uint32_t color)
{
    if (fb == NULL || fb->pixels == NULL || rx <= 0 || ry <= 0)
    {
        return;
    }
    int x0 = cx - rx < 0 ? 0 : cx - rx;
    int x1 = cx + rx >= fb->width ? fb->width - 1 : cx + rx;
    int y0 = cy - ry < 0 ? 0 : cy - ry;
    int y1 = cy + ry >= fb->height ? fb->height - 1 : cy + ry;

    int64_t rx2 = (int64_t)rx * (int64_t)rx;
    int64_t ry2 = (int64_t)ry * (int64_t)ry;
    int64_t limit = rx2 * ry2;

    for (int py = y0; py <= y1; py++)
    {
        int64_t dy = (int64_t)(py - cy);
        int64_t dy2_rx2 = dy * dy * rx2;
        for (int px = x0; px <= x1; px++)
        {
            int64_t dx = (int64_t)(px - cx);
            if (dx * dx * ry2 + dy2_rx2 <= limit)
            {
                fb->pixels[(size_t)py * (size_t)fb->width + (size_t)px] = color;
            }
        }
    }
}

void gfx_draw_line(Framebuffer *fb, int x0, int y0, int x1, int y1, uint32_t color)
{
    int dx = abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    for (;;)
    {
        gfx_put_pixel(fb, x0, y0, color);
        if (x0 == x1 && y0 == y1)
        {
            break;
        }
        int e2 = 2 * err;
        if (e2 >= dy)
        {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx)
        {
            err += dx;
            y0 += sy;
        }
    }
}

static int64_t edge_fn(int ax, int ay, int bx, int by, int cx, int cy)
{
    return (int64_t)(bx - ax) * (int64_t)(cy - ay) -
           (int64_t)(by - ay) * (int64_t)(cx - ax);
}

static int min3(int a, int b, int c)
{
    int m = a < b ? a : b;
    return m < c ? m : c;
}

static int max3(int a, int b, int c)
{
    int m = a > b ? a : b;
    return m > c ? m : c;
}

void gfx_fill_triangle(Framebuffer *fb, int x0, int y0, int x1, int y1,
                       int x2, int y2, uint32_t color)
{
    if (fb == NULL || fb->pixels == NULL)
    {
        return;
    }
    int64_t area = edge_fn(x0, y0, x1, y1, x2, y2);
    if (area == 0)
    {
        return;
    }
    if (area < 0)
    {
        int tx = x1, ty = y1;
        x1 = x2;
        y1 = y2;
        x2 = tx;
        y2 = ty;
    }

    int min_x = min3(x0, x1, x2);
    int max_x = max3(x0, x1, x2);
    int min_y = min3(y0, y1, y2);
    int max_y = max3(y0, y1, y2);

    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= fb->width) max_x = fb->width - 1;
    if (max_y >= fb->height) max_y = fb->height - 1;

    for (int py = min_y; py <= max_y; py++)
    {
        for (int px = min_x; px <= max_x; px++)
        {
            if (edge_fn(x0, y0, x1, y1, px, py) >= 0 &&
                edge_fn(x1, y1, x2, y2, px, py) >= 0 &&
                edge_fn(x2, y2, x0, y0, px, py) >= 0)
            {
                fb->pixels[(size_t)py * (size_t)fb->width + (size_t)px] = color;
            }
        }
    }
}
