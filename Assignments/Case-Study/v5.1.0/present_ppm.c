// Arena Battle: headless PPM image presenter for tests and snapshots

#include <stdio.h>

#include "present_ppm.h"

int present_save_ppm(const Framebuffer *fb, const char *path)
{
    if (fb == NULL || fb->pixels == NULL || path == NULL ||
        fb->width <= 0 || fb->height <= 0)
    {
        return -1;
    }

    FILE *fp = fopen(path, "wb");
    if (fp == NULL)
    {
        return -1;
    }

    if (fprintf(fp, "P6\n%d %d\n255\n", fb->width, fb->height) < 0)
    {
        fclose(fp);
        return -1;
    }

    size_t count = (size_t)fb->width * (size_t)fb->height;
    for (size_t i = 0; i < count; i++)
    {
        uint32_t c = fb->pixels[i];
        uint8_t rgb[3] = {gfx_r(c), gfx_g(c), gfx_b(c)};
        if (fwrite(rgb, 1, 3, fp) != 3)
        {
            fclose(fp);
            return -1;
        }
    }

    return fclose(fp) == 0 ? 0 : -1;
}
