#include "sprite4b.h"
#include "asset_reader.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static int colors(const char *line, uint8_t *out)
{
    if (strncmp(line, "pal ", 4))
        return 0;
    const char *p = line + 4;
    for (int i = 0; i < 16; i++)
    {
        while (isspace((unsigned char)*p))
            p++;
        if (!isdigit((unsigned char)*p))
            return 0;
        char *end;
        long n = strtol(p, &end, 10);
        if (n >= COLOR_COUNT || (*end && !isspace((unsigned char)*end)))
            return 0;
        out[i] = (uint8_t)n;
        p = end;
    }
    return !p[strspn(p, " \t")];
}

Sprite4 *sprite4_load(const char *path)
{
    Reader r;
    if (!reader_open(&r, path))
        return NULL;
    int w, h;
    char extra;
    Sprite4 *s = NULL;
    if (reader_next(&r, 0) != 1 || sscanf(r.text, "size%*[ \t]%5d%*[ \t]%5d %c", &w, &h, &extra) != 2 ||
        w < 1 || w > 256 || h < 1 || h > 256)
        goto fail;
    s = calloc(1, sizeof *s + (w * h + 1) / 2);
    if (!s)
        goto fail;
    s->w = w;
    s->h = h;
    if (reader_next(&r, 0) != 1 || !colors(r.text, s->pal) || reader_next(&r, 0) != 1)
        goto fail;
    if (!strncmp(r.text, "anchor ", 7))
    {
        if (sscanf(r.text, "anchor%*[ \t]%5d%*[ \t]%5d %c", &s->ax, &s->ay, &extra) != 2 || s->ax < 0 ||
            s->ax >= w || s->ay < 0 || s->ay >= h || reader_next(&r, 0) != 1)
            goto fail;
    }
    for (int y = 0; y < h; y++)
    {
        if (y && reader_next(&r, 0) != 1)
            goto fail;
        if (strlen(r.text) != (size_t)w)
            goto fail;
        for (int x = 0; x < w; x++)
        {
            const char *digits = "0123456789ABCDEF";
            const char *p = strchr(digits, r.text[x]);
            if (!p)
                goto fail;
            int i = y * w + x;
            s->pixels[i / 2] |= (p - digits) << (4 * (i % 2));
        }
    }
    if (reader_next(&r, 0) != 0)
        goto fail;
    reader_close(&r, 1);
    return s;
fail:
    reader_close(&r, 0);
    free(s);
    return NULL;
}
void sprite4_draw(Framebuffer *fb, const Sprite4 *s, int x, int y, int flip, int tint,
                  const uint8_t *remap)
{
    if (!s)
    {
        gfx_fill_rect(fb, x - 8, y - 16, 16, 16, 0xffff00ff);
        return;
    }
    for (int j = 0; j < s->h; j++)
        for (int k = 0; k < s->w; k++)
        {
            int i = j * s->w + k, local = (s->pixels[i / 2] >> (4 * (i % 2))) & 15;
            if (!local)
                continue;
            int color = s->pal[local];
            if (remap)
                color = remap[color];
            if (tint >= 0)
                color = tint;
            gfx_put_pixel(fb, x + (flip ? s->ax - k : k - s->ax), y + j - s->ay, palette[color]);
        }
}
int manifest_load(Manifest *m, const char *path)
{
    Reader r;
    if (!reader_open(&r, path))
        return 0;
    m->count = 0;
    int rc;
    while ((rc = reader_next(&r, 0)) == 1)
    {
        char mode[10], extra;
        Clip c = {0};
        if (m->count >= 32 ||
            sscanf(r.text, "%31[a-zA-Z0-9_]%*[ \t]%5d%*[ \t]%5d%*[ \t]%9s %c", c.name, &c.count, &c.ticks, mode,
                   &extra) != 4 ||
            c.count < 1 || c.count > 256 || c.ticks < 1)
            return reader_close(&r, 0);
        for (int i = 0; i < m->count; i++)
            if (!strcmp(c.name, m->clips[i].name))
                return reader_close(&r, 0);
        if (!strcmp(mode, "loop"))
            c.mode = LOOP;
        else if (!strcmp(mode, "once"))
            c.mode = ONCE;
        else if (!strcmp(mode, "hold"))
            c.mode = HOLD;
        else
            return reader_close(&r, 0);
        m->clips[m->count++] = c;
    }
    return reader_close(&r, rc == 0 && m->count);
}
