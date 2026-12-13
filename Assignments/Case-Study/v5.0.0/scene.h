// Arena Battle: Pokemon-style battle environment and vertical bobbing scene

#ifndef SCENE_H
#define SCENE_H

#include "battle.h"
#include "gfx.h"
#include "sprite2b.h"

#define SCENE_WIDTH 160
#define SCENE_HEIGHT 96
#define SCENE_SPRITE_SCALE 2

/**
 * @brief Holds loaded 2-bit class sprites, palettes, max stats, and animation frame.
 */
typedef struct
{
    Sprite2B *mage_sprite;
    Sprite2B *warrior_sprite;
    uint32_t mage_palette[4];
    uint32_t warrior_palette[4];
    int frame;
    int mage_max_hp;
    int mage_max_mana;
    int warrior_max_hp;
} BattleScene;

/**
 * @brief Loads class sprites from "<sprite_dir>/mage/idle.txt" and
 *        "<sprite_dir>/warrior/idle.txt" and captures starting max stats.
 * @return Newly allocated BattleScene, or NULL if sprites fail to load or OOM.
 */
BattleScene *scene_create(const char *sprite_dir, const Mage *m, const Warrior *w);

/** @brief Frees scene sprites and state (safe on NULL). */
void scene_destroy(BattleScene *scene);

/** @brief Advances the animation frame counter by one step. */
void scene_step(BattleScene *scene);

/** @brief Returns the periodic vertical bob offset in logical pixels. */
int scene_bob_offset(int frame, int phase_offset);

/**
 * @brief Renders the full battle environment, stationary shadows/platforms,
 *        vertically bobbing hero sprites, and HP/Mana/Stamina HUD bars into fb
 *        (the stamina bar only when w->maxStamina > 0).
 */
void scene_render(Framebuffer *fb, const Mage *m, const Warrior *w,
                  const BattleScene *scene);

// Most lines the bottom text box holds (each line fits 38 characters)
#define SCENE_TEXT_LINES 4

/**
 * @brief Draws a Pokemon-style text box along the bottom of fb with up to
 *        SCENE_TEXT_LINES lines (menus, prompts, the battle result).
 *        Lines past the limit are dropped; NULL lines are left blank.
 */
void scene_draw_textbox(Framebuffer *fb, const char *lines[], int count);

#endif // SCENE_H
