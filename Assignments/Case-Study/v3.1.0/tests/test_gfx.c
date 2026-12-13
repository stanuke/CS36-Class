// Unit tests for gfx.c, sprite2b.c, and present_ppm.c (issue #25)

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "present_ppm.h"
#include "sprite2b.h"

static void test_fb_lifecycle_and_clipping(void)
{
    assert(fb_create(0, 10) == NULL);
    assert(fb_create(10, -5) == NULL);

    Framebuffer *fb = fb_create(16, 12);
    assert(fb != NULL);
    assert(fb->width == 16 && fb->height == 12);

    uint32_t bg = gfx_rgb(10, 20, 30);
    fb_clear(fb, bg);
    assert(gfx_get_pixel(fb, 0, 0) == bg);
    assert(gfx_get_pixel(fb, 15, 11) == bg);
    assert(gfx_get_pixel(fb, -1, 0) == 0);
    assert(gfx_get_pixel(fb, 16, 0) == 0);

    // Out-of-bounds plots must be ignored without touching valid pixels
    uint32_t red = gfx_rgb(255, 0, 0);
    gfx_put_pixel(fb, -5, 5, red);
    gfx_put_pixel(fb, 16, 5, red);
    gfx_put_pixel(fb, 3, -1, red);
    gfx_put_pixel(fb, 3, 12, red);
    gfx_put_pixel(fb, 3, 4, red);
    assert(gfx_get_pixel(fb, 3, 4) == red);
    assert(gfx_get_pixel(fb, 0, 0) == bg);

    fb_destroy(fb);
    fb_destroy(NULL);
}

static void test_primitives(void)
{
    Framebuffer *fb = fb_create(32, 32);
    assert(fb != NULL);
    uint32_t black = gfx_rgb(0, 0, 0);
    uint32_t cyan = gfx_rgb(0, 200, 255);
    uint32_t green = gfx_rgb(40, 180, 60);
    uint32_t white = gfx_rgb(255, 255, 255);

    fb_clear(fb, black);

    // Clipped rect overlapping negative edge
    gfx_fill_rect(fb, -2, 2, 5, 4, cyan);
    assert(gfx_get_pixel(fb, 0, 2) == cyan);
    assert(gfx_get_pixel(fb, 2, 5) == cyan);
    assert(gfx_get_pixel(fb, 3, 2) == black);

    // Vertical gradient
    gfx_fill_gradient_v(fb, 10, 0, 4, 10, gfx_rgb(0, 0, 0), gfx_rgb(0, 0, 200));
    assert(gfx_b(gfx_get_pixel(fb, 10, 0)) == 0);
    assert(gfx_b(gfx_get_pixel(fb, 10, 9)) == 200);
    assert(gfx_b(gfx_get_pixel(fb, 10, 4)) > 70 && gfx_b(gfx_get_pixel(fb, 10, 4)) < 110);

    // Ellipse centered at (20, 20) with rx=5, ry=3
    gfx_fill_ellipse(fb, 20, 20, 5, 3, green);
    assert(gfx_get_pixel(fb, 20, 20) == green);
    assert(gfx_get_pixel(fb, 25, 20) == green);
    assert(gfx_get_pixel(fb, 20, 23) == green);
    assert(gfx_get_pixel(fb, 25, 23) == black); // outside corner

    // Line & triangle
    gfx_draw_line(fb, 0, 30, 5, 30, white);
    assert(gfx_get_pixel(fb, 3, 30) == white);

    gfx_fill_triangle(fb, 6, 20, 12, 20, 9, 26, cyan);
    assert(gfx_get_pixel(fb, 9, 22) == cyan);

    fb_destroy(fb);
}

static void test_sprite2b_load_and_blit(void)
{
    Sprite2B *mage = sprite2b_load_class("sprites", "mage", "idle");
    Sprite2B *warrior = sprite2b_load_class("sprites", "warrior", "idle");
    assert(mage != NULL);
    assert(warrior != NULL);
    assert(mage->width == 16 && mage->height == 16);
    assert(warrior->width == 16 && warrior->height == 16);
    assert(sprite2b_load_class("sprites", "missing", "idle") == NULL);

    // Top-left pixel (0, 0) in mage idle is transparent (0); hat tip (7, 0) is outline (1)
    assert(sprite2b_get(mage, 0, 0) == 0);
    assert(sprite2b_get(mage, 7, 0) == 1);

    Framebuffer *fb = fb_create(40, 40);
    assert(fb != NULL);
    uint32_t bg = gfx_rgb(30, 30, 50);
    fb_clear(fb, bg);

    uint32_t mage_pal[4] = {
        0,
        gfx_rgb(15, 15, 25),
        gfx_rgb(60, 110, 220),
        gfx_rgb(255, 230, 120)
    };

    // Scale 2x at (4, 4): (0,0) stays bg; (7,0) fills 2x2 block at (4+14, 4) = (18, 4)
    gfx_blit_sprite2b(fb, mage, mage_pal, 4, 4, 2, 0);
    assert(gfx_get_pixel(fb, 4, 4) == bg);
    assert(gfx_get_pixel(fb, 18, 4) == mage_pal[1]);
    assert(gfx_get_pixel(fb, 19, 5) == mage_pal[1]);

    // Horizontal flip check at (0, 0), scale 1: original (14, 4) is outline (1) -> flipped x = 1
    fb_clear(fb, bg);
    gfx_blit_sprite2b(fb, mage, mage_pal, 0, 0, 1, 1);
    assert(gfx_get_pixel(fb, 1, 4) == mage_pal[1]);

    // Out-of-bounds blit clips cleanly
    gfx_blit_sprite2b(fb, warrior, mage_pal, -8, -8, 2, 0);

    fb_destroy(fb);
    sprite2b_destroy(mage);
    sprite2b_destroy(warrior);
}

static void test_present_ppm(void)
{
    const char *path = "tests/tmp_gfx_test.ppm";
    remove(path);

    Framebuffer *fb = fb_create(8, 6);
    assert(fb != NULL);
    fb_clear(fb, gfx_rgb(12, 34, 56));
    assert(present_save_ppm(fb, path) == 0);

    FILE *fp = fopen(path, "rb");
    assert(fp != NULL);
    char header[32] = {0};
    assert(fgets(header, sizeof(header), fp) != NULL);
    assert(strcmp(header, "P6\n") == 0);
    assert(fgets(header, sizeof(header), fp) != NULL);
    assert(strcmp(header, "8 6\n") == 0);
    assert(fgets(header, sizeof(header), fp) != NULL);
    assert(strcmp(header, "255\n") == 0);

    uint8_t first_px[3] = {0};
    assert(fread(first_px, 1, 3, fp) == 3);
    assert(first_px[0] == 12 && first_px[1] == 34 && first_px[2] == 56);
    fclose(fp);

    remove(path);
    fb_destroy(fb);
}

int main(void)
{
    test_fb_lifecycle_and_clipping();
    test_primitives();
    test_sprite2b_load_and_blit();
    test_present_ppm();
    puts("test_gfx: all passed");
    return 0;
}
