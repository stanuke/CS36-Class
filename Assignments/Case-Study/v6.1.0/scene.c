// Arena Battle: Pokemon-style battle environment and vertical bobbing scene

#include <stdio.h>
#include <stdlib.h>

#include "font.h"
#include "scene.h"

static const int BOB_TABLE[8] = {0, 0, -1, -2, -2, -1, 0, 1};

int scene_bob_offset(int frame, int phase_offset)
{
    int idx = (frame + phase_offset) % 8;
    if (idx < 0)
    {
        idx += 8;
    }
    return BOB_TABLE[idx];
}

BattleScene *scene_create(const char *sprite_dir, const Mage *m, const Warrior *w)
{
    if (sprite_dir == NULL || m == NULL || w == NULL)
    {
        return NULL;
    }

    Sprite2B *mage = sprite2b_load_class(sprite_dir, "mage", "idle");
    Sprite2B *warrior = sprite2b_load_class(sprite_dir, "warrior", "idle");
    if (mage == NULL || warrior == NULL)
    {
        sprite2b_destroy(mage);
        sprite2b_destroy(warrior);
        return NULL;
    }

    BattleScene *scene = calloc(1, sizeof(BattleScene));
    if (scene == NULL)
    {
        sprite2b_destroy(mage);
        sprite2b_destroy(warrior);
        return NULL;
    }

    scene->mage_sprite = mage;
    scene->warrior_sprite = warrior;
    scene->frame = 0;

    scene->mage_palette[0] = 0;
    scene->mage_palette[1] = gfx_rgb(16, 18, 36);
    scene->mage_palette[2] = gfx_rgb(64, 118, 224);
    scene->mage_palette[3] = gfx_rgb(252, 224, 112);

    scene->warrior_palette[0] = 0;
    scene->warrior_palette[1] = gfx_rgb(24, 16, 18);
    scene->warrior_palette[2] = gfx_rgb(204, 68, 68);
    scene->warrior_palette[3] = gfx_rgb(232, 236, 244);

    scene->mage_max_hp = m->mHealth > 0 ? m->mHealth : 1;
    scene->mage_max_mana = m->mMana > 0 ? m->mMana : 1;
    scene->warrior_max_hp = w->wHealth > 0 ? w->wHealth : 1;
    return scene;
}

void scene_destroy(BattleScene *scene)
{
    if (scene == NULL)
    {
        return;
    }
    sprite2b_destroy(scene->mage_sprite);
    sprite2b_destroy(scene->warrior_sprite);
    free(scene);
}

void scene_step(BattleScene *scene)
{
    if (scene != NULL)
    {
        scene->frame++;
    }
}

static void draw_bar(Framebuffer *fb, int x, int y, int w, int h,
                     int value, int max_val, uint32_t fill)
{
    uint32_t border = gfx_rgb(24, 28, 38);
    uint32_t empty = gfx_rgb(52, 58, 72);
    gfx_fill_rect(fb, x, y, w, h, border);
    gfx_fill_rect(fb, x + 1, y + 1, w - 2, h - 2, empty);

    if (value <= 0 || max_val <= 0)
    {
        return;
    }
    if (value > max_val)
    {
        value = max_val;
    }
    int inner_w = ((w - 2) * value) / max_val;
    if (inner_w > 0)
    {
        gfx_fill_rect(fb, x + 1, y + 1, inner_w, h - 2, fill);
    }
}

static void draw_environment(Framebuffer *fb)
{
    // Sky gradient + distant retro mountains + arena floor
    gfx_fill_gradient_v(fb, 0, 0, fb->width, 52,
                        gfx_rgb(44, 78, 146), gfx_rgb(138, 186, 228));
    gfx_fill_triangle(fb, 6, 50, 44, 22, 82, 50, gfx_rgb(76, 98, 134));
    gfx_fill_triangle(fb, 64, 50, 108, 16, 152, 50, gfx_rgb(64, 84, 120));

    // Distant arena battlements
    gfx_fill_rect(fb, 0, 46, fb->width, 6, gfx_rgb(86, 82, 94));
    for (int px = 4; px < fb->width; px += 16)
    {
        gfx_fill_rect(fb, px, 42, 8, 4, gfx_rgb(106, 100, 114));
    }

    // Ground field
    gfx_fill_gradient_v(fb, 0, 52, fb->width, fb->height - 52,
                        gfx_rgb(94, 154, 78), gfx_rgb(64, 114, 58));
}

void scene_render(Framebuffer *fb, const Mage *m, const Warrior *w,
                  const BattleScene *scene)
{
    if (fb == NULL || fb->pixels == NULL || m == NULL || w == NULL || scene == NULL)
    {
        return;
    }

    draw_environment(fb);

    // Stationary Pokemon-style battle platforms and drop shadows
    uint32_t plat_rim = gfx_rgb(176, 168, 124);
    uint32_t plat_top = gfx_rgb(212, 204, 156);
    uint32_t shadow = gfx_rgb(122, 118, 88);

    // Mage platform (foreground-left)
    gfx_fill_ellipse(fb, 38, 79, 28, 8, plat_rim);
    gfx_fill_ellipse(fb, 38, 77, 26, 7, plat_top);
    gfx_fill_ellipse(fb, 38, 76, 14, 3, shadow);

    // Warrior platform (background-right)
    gfx_fill_ellipse(fb, 122, 57, 26, 7, plat_rim);
    gfx_fill_ellipse(fb, 122, 55, 24, 6, plat_top);
    gfx_fill_ellipse(fb, 122, 54, 13, 3, shadow);

    // Bobbing static hero sprites (phase-shifted by half a cycle)
    int mage_y = 44 + scene_bob_offset(scene->frame, 0);
    int warrior_y = 22 + scene_bob_offset(scene->frame, 4);

    gfx_blit_sprite2b(fb, scene->mage_sprite, scene->mage_palette,
                      22, mage_y, SCENE_SPRITE_SCALE, 0);
    gfx_blit_sprite2b(fb, scene->warrior_sprite, scene->warrior_palette,
                      106, warrior_y, SCENE_SPRITE_SCALE, 1);

    // Levels above each HUD panel (issue #33)
    char lv[16];
    snprintf(lv, sizeof(lv), "LV%d", w->level < 1 ? 1 : w->level);
    font_draw_text(fb, 7, 0, lv, gfx_rgb(255, 255, 255), 1);
    snprintf(lv, sizeof(lv), "LV%d", m->level < 1 ? 1 : m->level);
    font_draw_text(fb, 93, 66, lv, gfx_rgb(255, 255, 255), 1);

    // HUD panels (Warrior top-left, Mage bottom-right)
    gfx_fill_rect(fb, 6, 6, 62, w->maxStamina > 0 ? 16 : 12, gfx_rgb(236, 232, 214));
    draw_bar(fb, 9, 9, 56, 6, w->wHealth, scene->warrior_max_hp, gfx_rgb(70, 200, 96));
    if (w->maxStamina > 0) // stamina (issue #31) under the warrior's HP
    {
        draw_bar(fb, 9, 16, 56, 4, w->stamina, w->maxStamina, gfx_rgb(236, 156, 48));
    }

    gfx_fill_rect(fb, 92, 72, 62, 18, gfx_rgb(236, 232, 214));
    draw_bar(fb, 95, 75, 56, 5, m->mHealth, scene->mage_max_hp, gfx_rgb(70, 200, 96));
    draw_bar(fb, 95, 82, 56, 5, m->mMana, scene->mage_max_mana, gfx_rgb(64, 148, 240));
}

void scene_draw_textbox(Framebuffer *fb, const char *lines[], int count)
{
    if (fb == NULL || lines == NULL || count <= 0)
    {
        return;
    }
    if (count > SCENE_TEXT_LINES)
    {
        count = SCENE_TEXT_LINES;
    }
    // Pokemon-style dialog box along the bottom edge: dark rim, light inside.
    int h = count * 7 + 5;
    int y = fb->height - 2 - h;
    gfx_fill_rect(fb, 2, y, fb->width - 4, h, gfx_rgb(24, 28, 38));
    gfx_fill_rect(fb, 3, y + 1, fb->width - 6, h - 2, gfx_rgb(236, 232, 214));
    for (int i = 0; i < count; i++)
    {
        if (lines[i] != NULL)
        {
            font_draw_text(fb, 6, y + 3 + i * 7, lines[i], gfx_rgb(24, 28, 38), 1);
        }
    }
}
