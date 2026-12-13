// Tests for issue #31: the move table, the AI's move choice, stamina,
// the stalemate rule with moves, and the window's text box font.

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "battle.h"
#include "combat.h"
#include "font.h"
#include "moves.h"
#include "scene.h"
#include "turn.h"

// ---------- move table ----------
static void test_move_table(void)
{
    assert(getMove(-1) == NULL);
    assert(getMove(MOVE_COUNT) == NULL);
    for (int id = 0; id < MOVE_COUNT; id++)
    {
        const Move *mv = getMove(id);
        assert(mv != NULL && mv->name != NULL);
        assert(mv->cls == CLASS_MAGE || mv->cls == CLASS_WARRIOR);
        assert(mv->cost >= 0 && mv->powerPct > 0);
    }
    // the basic moves keep the old game's rules: a 10-mana spell, a free swing
    assert(getMove(basicMove(CLASS_MAGE))->cost == SPELL_COST);
    assert(getMove(basicMove(CLASS_WARRIOR))->cost == 0);
    assert(moveDamage(MOVE_ARCANE_BOLT, 30) == 30);
    assert(moveDamage(MOVE_FIREBALL, 30) == 54); // 30 * 180 / 100
    assert(moveDamage(NO_MOVE, 30) == 0);
}

// ---------- known moves ----------
static void test_learn_and_known(void)
{
    int moves[MAX_KNOWN_MOVES];
    int count = 0;
    assert(learnMove(moves, &count, MOVE_SWING) == 1);
    assert(learnMove(moves, &count, MOVE_SWING) == 0); // no duplicates
    assert(learnMove(moves, &count, 999) == 0);         // no bad ids
    assert(count == 1);

    // a list that's full refuses more
    count = MAX_KNOWN_MOVES;
    assert(learnMove(moves, &count, MOVE_FIREBALL) == 0);
    assert(count == MAX_KNOWN_MOVES);

    // empty list (a struct made with {0}) still knows the basic move
    int out[MAX_KNOWN_MOVES];
    assert(knownMoves(CLASS_MAGE, moves, 0, out) == 1 && out[0] == MOVE_ARCANE_BOLT);
    assert(knownMoves(CLASS_WARRIOR, moves, 0, out) == 1 && out[0] == MOVE_SWING);
}

static void test_starter_moves(void)
{
    Mage m = {0};
    Warrior w = {0};
    giveStarterMoves(&m, &w);
    assert(m.moveCount == 2 && m.moves[0] == MOVE_ARCANE_BOLT && m.moves[1] == MOVE_FIREBALL);
    assert(w.moveCount == 2 && w.moves[0] == MOVE_SWING && w.moves[1] == MOVE_HEAVY_STRIKE);
    assert(w.stamina == WARRIOR_MAX_STAMINA && w.maxStamina == WARRIOR_MAX_STAMINA);
}

// ---------- AI choice ----------
static void test_ai_choice(void)
{
    int mage[] = {MOVE_ARCANE_BOLT, MOVE_FIREBALL};
    assert(aiChooseMove(mage, 2, 100, 30) == MOVE_FIREBALL);   // strongest it can pay for
    assert(aiChooseMove(mage, 2, 24, 30) == MOVE_ARCANE_BOLT); // can't afford Fireball
    assert(aiChooseMove(mage, 2, SPELL_COST - 1, 30) == NO_MOVE);
    assert(aiChooseMove(mage, 0, 100, 30) == NO_MOVE);

    int warrior[] = {MOVE_SWING, MOVE_HEAVY_STRIKE};
    assert(aiChooseMove(warrior, 2, 20, 25) == MOVE_HEAVY_STRIKE);
    assert(aiChooseMove(warrior, 2, 19, 25) == MOVE_SWING); // swing is always free

    // with 0 power every move does 0: a tie goes to the earlier move
    assert(aiChooseMove(warrior, 2, 50, 0) == MOVE_SWING);

    // aiMoveFor reads the fighter's own resource and power
    Mage m = {.mMana = 30, .spellPower = 10};
    Warrior w = {.attack = 10};
    giveStarterMoves(&m, &w);
    assert(aiMoveFor(CLASS_MAGE, &m, &w) == MOVE_FIREBALL);
    w.stamina = 5;
    assert(aiMoveFor(CLASS_WARRIOR, &m, &w) == MOVE_SWING);
}

// ---------- playing moves and stamina ----------
static void test_turns_pay_costs(void)
{
    Mage m = {.mName = "M", .mHealth = 100, .mMana = 30, .spellPower = 20};
    Warrior w = {.wName = "W", .wHealth = 100, .attack = 20};
    giveStarterMoves(&m, &w);

    mageTurn(&m, &w, MOVE_FIREBALL);
    assert(m.mMana == 5);
    mageTurn(&m, &w, MOVE_ARCANE_BOLT); // can't afford: nothing is paid or dealt
    assert(m.mMana == 5);
    int before = w.wHealth;
    assert(mageTurn(&m, &w, NO_MOVE) == 0 && w.wHealth == before);

    warriorTurn(&m, &w, MOVE_HEAVY_STRIKE);
    assert(w.stamina == WARRIOR_MAX_STAMINA - 20);
    warriorTurn(&m, &w, MOVE_SWING);
    assert(w.stamina == WARRIOR_MAX_STAMINA - 20); // swing is free
}

static void test_stamina_regen(void)
{
    Warrior w = {.stamina = 0, .maxStamina = WARRIOR_MAX_STAMINA};
    regenStamina(&w);
    assert(w.stamina == STAMINA_REGEN);
    w.stamina = WARRIOR_MAX_STAMINA - 1;
    regenStamina(&w);
    assert(w.stamina == WARRIOR_MAX_STAMINA); // capped at max
}

// ---------- stalemate with moves ----------
static void test_stalemate_with_moves(void)
{
    // Swing (12, crit 24) can't get through 30 defence, but Heavy Strike
    // (19, crit 38) can, and stamina refills: not a stalemate.
    Mage m = {.mHealth = 100, .mMana = 0, .defence = 30, .critChance = BASE_CRIT_CHANCE,
              .critDamage = BASE_CRIT_DAMAGE};
    Warrior w = {.wHealth = 100, .attack = 12, .critChance = BASE_CRIT_CHANCE,
                 .critDamage = BASE_CRIT_DAMAGE};
    giveStarterMoves(&m, &w);
    w.stamina = 0; // even while tired right now
    assert(isStalemate(&m, &w) == 0);

    // Without Heavy Strike it is one.
    w.moveCount = 1;
    assert(isStalemate(&m, &w) == 1);

    // Mana for Fireball (crit 2 * 18 = 36 > 30) breaks it again.
    m.mMana = 25;
    m.spellPower = 10;
    w.defence = 30;
    assert(isStalemate(&m, &w) == 0);
}

// ---------- font and text box ----------
static void test_font(void)
{
    uint8_t rows[GLYPH_H];
    assert(font_glyph('A', rows) == 1);
    assert(rows[0] == 2 && rows[2] == 7); // ".X." and "XXX"
    uint8_t lower[GLYPH_H];
    assert(font_glyph('a', lower) == 1 && memcmp(rows, lower, GLYPH_H) == 0);
    assert(font_glyph(' ', rows) == 0 && rows[0] == 0);

    assert(font_text_width("", 1) == 0);
    assert(font_text_width("AB", 1) == 7); // 3 + gap + 3
    assert(font_text_width("AB", 2) == 14);

    Framebuffer *fb = fb_create(20, 10);
    assert(fb != NULL);
    uint32_t ink = gfx_rgb(255, 0, 0);
    font_draw_text(fb, 0, 0, "I", ink, 1);
    assert(gfx_get_pixel(fb, 0, 0) == ink && gfx_get_pixel(fb, 1, 1) == ink);
    assert(gfx_get_pixel(fb, 0, 1) != ink);
    font_draw_text(fb, 18, 8, "WWW", ink, 1); // clipped, must not crash
    fb_destroy(fb);
}

static void test_textbox(void)
{
    Framebuffer *fb = fb_create(SCENE_WIDTH, SCENE_HEIGHT);
    assert(fb != NULL);
    fb_clear(fb, 0);
    const char *lines[] = {"1 FIREBALL 25", "2 ARCANE BOLT 10"};
    scene_draw_textbox(fb, lines, 2);
    assert(gfx_get_pixel(fb, 0, 0) == 0);                    // top untouched
    assert(gfx_get_pixel(fb, 2, SCENE_HEIGHT - 3) != 0);      // box rim at the bottom
    scene_draw_textbox(fb, lines, 0);                         // nothing to draw: no crash
    scene_draw_textbox(NULL, lines, 2);
    fb_destroy(fb);
}

int main(void)
{
    test_move_table();
    test_learn_and_known();
    test_starter_moves();
    test_ai_choice();
    test_turns_pay_costs();
    test_stamina_regen();
    test_stalemate_with_moves();
    test_font();
    test_textbox();
    puts("test_moves: all passed");
    return 0;
}
