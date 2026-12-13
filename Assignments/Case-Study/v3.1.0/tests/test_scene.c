// Unit tests for scene.c: environment, bobbing motion, and HUD bars (issue #26)

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "battle.h"
#include "present_ppm.h"
#include "scene.h"

static int region_differs(const Framebuffer *a, const Framebuffer *b,
                          int x0, int y0, int w, int h)
{
    for (int y = y0; y < y0 + h; y++)
    {
        for (int x = x0; x < x0 + w; x++)
        {
            if (gfx_get_pixel(a, x, y) != gfx_get_pixel(b, x, y))
            {
                return 1;
            }
        }
    }
    return 0;
}

static void test_bob_offset_periodic(void)
{
    assert(scene_bob_offset(0, 0) == 0);
    assert(scene_bob_offset(3, 0) == -2);
    assert(scene_bob_offset(7, 0) == 1);
    assert(scene_bob_offset(8, 0) == scene_bob_offset(0, 0));
    assert(scene_bob_offset(0, 4) == -2);
}

static void test_scene_renders_and_bobs(void)
{
    Mage m = {.mName = "Merlin", .mHealth = 120, .mMana = 60};
    Warrior w = {.wName = "Conan", .wHealth = 150};

    BattleScene *scene = scene_create("sprites", &m, &w);
    assert(scene != NULL);

    Framebuffer *fb0 = fb_create(SCENE_WIDTH, SCENE_HEIGHT);
    Framebuffer *fb3 = fb_create(SCENE_WIDTH, SCENE_HEIGHT);
    assert(fb0 != NULL && fb3 != NULL);

    scene_render(fb0, &m, &w, scene); // frame 0: mage dy=0, warrior dy=-2

    for (int i = 0; i < 3; i++)
    {
        scene_step(scene);
    }
    assert(scene->frame == 3);
    scene_render(fb3, &m, &w, scene); // frame 3: mage dy=-2, warrior dy=1

    // Sky and static arena corner pixels must remain identical across frames
    assert(!region_differs(fb0, fb3, 72, 0, 20, 14));
    assert(!region_differs(fb0, fb3, 0, 84, 16, 12));

    // Mage and Warrior sprite regions must shift vertically between frame 0 and 3
    assert(region_differs(fb0, fb3, 22, 42, 32, 34));
    assert(region_differs(fb0, fb3, 106, 20, 32, 35));

    // Damaged state shrinks HUD bars without crashing at 0 HP
    Framebuffer *fb_low = fb_create(SCENE_WIDTH, SCENE_HEIGHT);
    assert(fb_low != NULL);
    m.mHealth = 0;
    w.wHealth = 30;
    scene_render(fb_low, &m, &w, scene);
    assert(region_differs(fb3, fb_low, 95, 75, 56, 5));
    assert(region_differs(fb3, fb_low, 9, 9, 56, 6));

    // Export sample frame to PPM and clean up
    assert(present_save_ppm(fb0, "tests/tmp_scene.ppm") == 0);
    FILE *fp = fopen("tests/tmp_scene.ppm", "rb");
    assert(fp != NULL);
    char hdr[32] = {0};
    assert(fgets(hdr, sizeof(hdr), fp) != NULL && strcmp(hdr, "P6\n") == 0);
    assert(fgets(hdr, sizeof(hdr), fp) != NULL && strcmp(hdr, "160 96\n") == 0);
    fclose(fp);
    remove("tests/tmp_scene.ppm");

    fb_destroy(fb0);
    fb_destroy(fb3);
    fb_destroy(fb_low);
    scene_destroy(scene);
}

int main(void)
{
    test_bob_offset_periodic();
    test_scene_renders_and_bobs();
    puts("test_scene: all passed");
    return 0;
}
