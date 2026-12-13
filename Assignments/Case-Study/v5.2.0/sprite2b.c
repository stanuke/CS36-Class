// Arena Battle: 2-bit (4-color) retro sprite loader and blitter

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#include "sprite2b.h"

static void sprite2b_set(Sprite2B *s, int x, int y, uint8_t val)
{
    size_t idx = (size_t)y * (size_t)s->width + (size_t)x;
    size_t byte_i = idx >> 2;
    unsigned shift = (unsigned)((idx & 3u) * 2u);
    s->packed[byte_i] = (uint8_t)((s->packed[byte_i] & ~(0x3u << shift)) | ((val & 0x3u) << shift));
}

uint8_t sprite2b_get(const Sprite2B *s, int x, int y)
{
    if (s == NULL || s->packed == NULL || x < 0 || y < 0 || x >= s->width || y >= s->height)
    {
        return 0;
    }
    size_t idx = (size_t)y * (size_t)s->width + (size_t)x;
    return (uint8_t)((s->packed[idx >> 2] >> ((idx & 3u) * 2u)) & 0x3u);
}

// Parses one non-empty, non-comment line into raw indices; returns row length or -1 on error.
static int parse_row(const char *line, uint8_t *out, int max_cols)
{
    int col = 0;
    for (int i = 0; line[i] != '\0'; i++)
    {
        unsigned char ch = (unsigned char)line[i];
        if (isspace(ch))
        {
            continue;
        }
        if (ch < '0' || ch > '3' || col >= max_cols)
        {
            return -1;
        }
        out[col++] = (uint8_t)(ch - '0');
    }
    return col;
}

static int is_comment_or_blank(const char *line)
{
    for (int i = 0; line[i] != '\0'; i++)
    {
        unsigned char ch = (unsigned char)line[i];
        if (isspace(ch))
        {
            continue;
        }
        return ch == '#';
    }
    return 1;
}

Sprite2B *sprite2b_load(const char *path)
{
    if (path == NULL)
    {
        return NULL;
    }
    FILE *fp = fopen(path, "r");
    if (fp == NULL)
    {
        return NULL;
    }

    char line[512];
    int width = 0;
    int height = 0;
    int cap_rows = 32;
    uint8_t *raw = NULL;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (is_comment_or_blank(line))
        {
            continue;
        }
        uint8_t row_buf[256];
        int cols = parse_row(line, row_buf, (int)sizeof(row_buf));
        if (cols <= 0)
        {
            free(raw);
            fclose(fp);
            return NULL;
        }
        if (width == 0)
        {
            width = cols;
            raw = malloc((size_t)cap_rows * (size_t)width);
            if (raw == NULL)
            {
                fclose(fp);
                return NULL;
            }
        }
        else if (cols != width)
        {
            free(raw);
            fclose(fp);
            return NULL;
        }

        if (height >= cap_rows)
        {
            cap_rows *= 2;
            uint8_t *bigger = realloc(raw, (size_t)cap_rows * (size_t)width);
            if (bigger == NULL)
            {
                free(raw);
                fclose(fp);
                return NULL;
            }
            raw = bigger;
        }
        for (int c = 0; c < width; c++)
        {
            raw[(size_t)height * (size_t)width + (size_t)c] = row_buf[c];
        }
        height++;
    }
    fclose(fp);

    if (width <= 0 || height <= 0)
    {
        free(raw);
        return NULL;
    }

    Sprite2B *s = malloc(sizeof(Sprite2B));
    if (s == NULL)
    {
        free(raw);
        return NULL;
    }
    size_t num_pixels = (size_t)width * (size_t)height;
    size_t num_bytes = (num_pixels + 3u) / 4u;
    s->packed = calloc(num_bytes, 1);
    if (s->packed == NULL)
    {
        free(s);
        free(raw);
        return NULL;
    }
    s->width = width;
    s->height = height;

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            sprite2b_set(s, x, y, raw[(size_t)y * (size_t)width + (size_t)x]);
        }
    }
    free(raw);
    return s;
}

Sprite2B *sprite2b_load_class(const char *base_dir, const char *class_name, const char *pose)
{
    if (base_dir == NULL || class_name == NULL || pose == NULL)
    {
        return NULL;
    }
    char path[256];
    int n = snprintf(path, sizeof(path), "%s/%s/%s.txt", base_dir, class_name, pose);
    if (n < 0 || (size_t)n >= sizeof(path))
    {
        return NULL;
    }
    return sprite2b_load(path);
}

void sprite2b_destroy(Sprite2B *s)
{
    if (s == NULL)
    {
        return;
    }
    free(s->packed);
    free(s);
}

void gfx_blit_sprite2b(Framebuffer *fb, const Sprite2B *s, const uint32_t palette[4],
                       int x, int y, int scale, int flip_x)
{
    if (fb == NULL || s == NULL || palette == NULL || scale < 1)
    {
        return;
    }
    for (int py = 0; py < s->height; py++)
    {
        for (int px = 0; px < s->width; px++)
        {
            int sx = flip_x ? (s->width - 1 - px) : px;
            uint8_t idx = sprite2b_get(s, sx, py);
            if (idx == 0)
            {
                continue; // color 0 is transparent
            }
            gfx_fill_rect(fb, x + px * scale, y + py * scale, scale, scale, palette[idx]);
        }
    }
}
