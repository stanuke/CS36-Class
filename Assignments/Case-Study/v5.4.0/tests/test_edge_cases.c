// Edge-case unit tests for Arena Battle modules (combat, battle, moves, turn, logs, gfx, font, sprite2b, scene, ppm)

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "battle.h"
#include "combat.h"
#include "font.h"
#include "gfx.h"
#include "logs.h"
#include "moves.h"
#include "present_ppm.h"
#include "present_sdl.h"
#include "scene.h"
#include "sprite2b.h"
#include "turn.h"

#define TMP_RESULTS "tests/tmp_edge_results.csv"
#define TMP_ROUNDS "tests/tmp_edge_rounds.csv"
#define TMP_SPRITE "tests/tmp_edge_sprite.txt"

// ---------- combat, moves, turn & battle edge cases ----------

static void test_combat_and_stats_edges(void)
{
    // hitChance >= 1.0 still hits at high roll; critChance == 0.0 never crits
    assert(attackCrit(20, 1.0, 0.0, 100.0, 0.9999, 0.0) == 20);
    assert(attackCrit(20, 1.0, 1.0, 100.0, 0.9999, 0.9999) == 40);
    assert(attackCrit(10, 1.0, 1.0, 15.0, 0.5, 0.0) == 11); // 11.5 truncated to 11

    // isStalemate boundary: exact SPELL_COST is not out of mana
    Mage m = {.mHealth = 100, .mMana = SPELL_COST, .spellPower = 11, .defence = 50,
              .critChance = 0.0, .critDamage = 100.0};
    Warrior w = {.wHealth = 100, .attack = 5, .defence = 10,
                 .critChance = 0.0, .critDamage = 100.0};
    assert(isStalemate(&m, &w) == 0);

    // Crit truncation boundary: 10 * 1.15 = 11 <= 11 defence -> stalemate
    m.spellPower = 10;
    m.critChance = 0.5;
    m.critDamage = 15.0;
    w.defence = 11;
    assert(isStalemate(&m, &w) == 1);
    w.defence = 10;
    assert(isStalemate(&m, &w) == 0);

    // totalOf / biggestOf with <= 0 rounds and pre-existing larger values
    BattleRound logs[2] = {{1, 5, 8}, {2, 12, 3}};
    assert(totalOf(logs, 0, 'm') == 0);
    assert(totalOf(logs, -1, 'w') == 0);
    int mBig = 50;
    int wBig = 4;
    biggestOf(logs, 0, &mBig, &wBig);
    assert(mBig == 50 && wBig == 4);
    biggestOf(logs, 2, &mBig, &wBig);
    assert(mBig == 50 && wBig == 8);

    // growLogs across multiple doublings: 0 -> MAX_ROUNDS -> 2x -> 4x
    int cap = 0;
    BattleRound *dyn = growLogs(NULL, &cap);
    assert(dyn != NULL && cap == MAX_ROUNDS);
    dyn[0].mageDamage = 11;
    dyn = growLogs(dyn, &cap);
    assert(dyn != NULL && cap == 2 * MAX_ROUNDS);
    dyn[2 * MAX_ROUNDS - 1].warriorDamage = 22;
    dyn = growLogs(dyn, &cap);
    assert(dyn != NULL && cap == 4 * MAX_ROUNDS);
    assert(dyn[0].mageDamage == 11);
    assert(dyn[2 * MAX_ROUNDS - 1].warriorDamage == 22);
    for (int i = 2 * MAX_ROUNDS; i < cap; i++)
    {
        assert(dyn[i].round == 0 && dyn[i].mageDamage == 0 && dyn[i].warriorDamage == 0);
    }
    free(dyn);
}

static void test_moves_and_turn_edges(void)
{
    int list[MAX_KNOWN_MOVES] = {0};
    int count = 0;
    assert(learnMove(list, &count, -1) == 0);
    assert(learnMove(list, &count, MOVE_COUNT) == 0);
    assert(count == 0);

    // knownMoves clamps count > MAX_KNOWN_MOVES and falls back on <= 0
    int out[MAX_KNOWN_MOVES];
    assert(knownMoves(CLASS_MAGE, list, -3, out) == 1 && out[0] == MOVE_ARCANE_BOLT);
    for (int i = 0; i < MAX_KNOWN_MOVES; i++)
    {
        list[i] = MOVE_SWING;
    }
    assert(knownMoves(CLASS_WARRIOR, list, MAX_KNOWN_MOVES + 5, out) == MAX_KNOWN_MOVES);

    // aiChooseMove skips invalid move ids safely
    int mixed[] = {-1, 999, MOVE_ARCANE_BOLT};
    assert(aiChooseMove(mixed, 3, SPELL_COST, 20) == MOVE_ARCANE_BOLT);
    assert(aiChooseMove(mixed, 2, 100, 20) == NO_MOVE);

    // warriorTurn rejects unaffordable move or NO_MOVE without draining stamina
    Mage m = {.mName = "M", .mHealth = 100};
    Warrior w = {.wName = "W", .wHealth = 100, .attack = 20, .stamina = 10,
                 .maxStamina = WARRIOR_MAX_STAMINA};
    assert(warriorTurn(&m, &w, MOVE_HEAVY_STRIKE) == 0);
    assert(w.stamina == 10 && m.mHealth == 100);
    assert(warriorTurn(&m, &w, NO_MOVE) == 0);
    assert(w.stamina == 10 && m.mHealth == 100);
}

static void test_simulateRounds_edges(void)
{
    // Already-dead fighter stops immediately with 0 new rounds
    int cap = MAX_ROUNDS;
    BattleRound *logs = calloc((size_t)cap, sizeof(BattleRound));
    assert(logs != NULL);
    Mage deadMage = {.mName = "M", .mHealth = RESIGN_HEALTH, .mMana = 50, .spellPower = 20,
                     .accuracy = 1.0, .dodgeChance = 0.0};
    Warrior w1 = {.wName = "W", .wHealth = 100, .attack = 20, .accuracy = 1.0, .dodgeChance = 0.0};
    giveStarterMoves(&deadMage, &w1);
    assert(simulateRounds(0, &logs, &cap, &deadMage, &w1, 0) == 0);
    free(logs);

    // Long auto-battle (> MAX_ROUNDS) triggers growLogs inside simulateRounds.
    // 3000 HP each: since v5.3.0 XP from side battles levels fighters up mid-fight
    // and ends 800-HP fights before round 21.
    srand(1);
    cap = MAX_ROUNDS;
    logs = calloc((size_t)cap, sizeof(BattleRound));
    assert(logs != NULL);
    Mage tankMage = {.mName = "TankM", .mHealth = 3000, .mMana = 2000, .spellPower = 15,
                     .defence = 0, .accuracy = 1.0, .dodgeChance = 0.0,
                     .critChance = 0.0, .critDamage = 100.0};
    Warrior tankWar = {.wName = "TankW", .wHealth = 3000, .attack = 15, .defence = 0,
                       .accuracy = 1.0, .dodgeChance = 0.0,
                       .critChance = 0.0, .critDamage = 100.0};
    giveStarterMoves(&tankMage, &tankWar);
    int played = simulateRounds(0, &logs, &cap, &tankMage, &tankWar, 0);
    assert(played > MAX_ROUNDS);
    assert(cap >= played);
    for (int i = 0; i < played; i++)
    {
        assert(logs[i].round == i + 1);
    }
    assert(tankWar.stamina >= 0 && tankWar.stamina <= tankWar.maxStamina);
    assert(battleWinner(&tankMage, &tankWar) != 0 || (tankMage.mHealth == 0 && tankWar.wHealth == 0));
    free(logs);

    // Mage runs out of mana after 1 cast, warrior finishes the fight
    srand(1);
    cap = MAX_ROUNDS;
    logs = calloc((size_t)cap, sizeof(BattleRound));
    assert(logs != NULL);
    Mage lowMana = {.mName = "LowM", .mHealth = 60, .mMana = SPELL_COST, .spellPower = 20,
                    .defence = 0, .accuracy = 1.0, .dodgeChance = 0.0};
    Warrior steady = {.wName = "Steady", .wHealth = 100, .attack = 20, .defence = 0,
                      .accuracy = 1.0, .dodgeChance = 0.0};
    giveStarterMoves(&lowMana, &steady);
    played = simulateRounds(0, &logs, &cap, &lowMana, &steady, 0);
    assert(played >= 2);
    assert(lowMana.mMana == 0);
    assert(logs[1].mageDamage == 0);
    assert(battleWinner(&lowMana, &steady) == 'W');
    free(logs);
}

// ---------- logs.c edge cases ----------

static void test_logs_edges(void)
{
    remove(TMP_RESULTS);
    remove(TMP_ROUNDS);

    // 0-byte existing file gets a header; reopening non-empty file does not duplicate it
    FILE *fp = fopen(TMP_RESULTS, "w");
    assert(fp != NULL);
    fclose(fp);

    fp = openLog(TMP_RESULTS, RESULTS_HEADER);
    assert(fp != NULL);
    fclose(fp);
    fp = openLog(TMP_RESULTS, RESULTS_HEADER);
    assert(fp != NULL);
    fclose(fp);

    // NULL / zero-round safety
    logBattle(NULL, NULL, 3);
    logResult(NULL, NULL, NULL, 1);
    BattleRound sample = {1, 5, 6};
    fp = openLog(TMP_ROUNDS, ROUNDS_HEADER);
    assert(fp != NULL);
    logBattle(fp, &sample, 0);
    fclose(fp);

    // Empty results file -> printHistory returns 0; readTally returns 0
    fp = fopen(TMP_RESULTS, "w");
    assert(fp != NULL);
    fclose(fp);
    assert(readTally(TMP_RESULTS, "Alice") == 0);
    fp = fopen(TMP_RESULTS, "r");
    assert(fp != NULL);
    assert(printHistory(fp, NULL) == 0);
    fclose(fp);

    // Malformed lines, partial name match ("Al" vs "Alice"), draws, and 0-round battles
    fp = fopen(TMP_RESULTS, "w");
    assert(fp != NULL);
    fputs(RESULTS_HEADER
          "bad,line\n"
          "Alice,Bob,50,10,0,80\n"
          "Al,Bob,30,10,2,40\n"
          "draw,Alice/Bob,50,50,0,0\n"
          "Alice,Bob,60,10,5,100\n",
          fp);
    fclose(fp);

    assert(readTally(TMP_RESULTS, "Alice") == 180);
    assert(readTally(TMP_RESULTS, "Al") == 40);
    assert(readTally(TMP_RESULTS, "draw") == 0);

    // Truncated rounds.csv (only 2 rows even though last battle claims 5)
    fp = fopen(TMP_ROUNDS, "w");
    assert(fp != NULL);
    fputs(ROUNDS_HEADER "1,3,4\n2,5,6\n", fp);
    fclose(fp);

    FILE *res = fopen(TMP_RESULTS, "r");
    FILE *rnd = fopen(TMP_ROUNDS, "r");
    assert(res != NULL && rnd != NULL);
    assert(printHistory(res, NULL) == 4);
    rewind(res);
    assert(printHistory(res, rnd) == 4);
    fclose(res);
    fclose(rnd);

    remove(TMP_RESULTS);
    remove(TMP_ROUNDS);
}

// ---------- gfx.c, font.c & present_ppm.c edge cases ----------

static void test_gfx_font_and_ppm_edges(void)
{
    uint32_t a = gfx_rgb(200, 100, 50);
    uint32_t b = gfx_rgb(0, 200, 150);
    assert(gfx_lerp_color(a, b, -0.5) == a);
    assert(gfx_lerp_color(a, b, 1.5) == b);
    uint32_t mid = gfx_lerp_color(a, b, 0.5);
    assert(gfx_r(mid) == 100 && gfx_g(mid) == 150 && gfx_b(mid) == 100);

    // NULL safety across all primitives & font
    fb_clear(NULL, a);
    gfx_put_pixel(NULL, 0, 0, a);
    assert(gfx_get_pixel(NULL, 0, 0) == 0);
    gfx_fill_rect(NULL, 0, 0, 5, 5, a);
    gfx_fill_gradient_v(NULL, 0, 0, 5, 5, a, b);
    gfx_fill_ellipse(NULL, 5, 5, 2, 2, a);
    gfx_draw_line(NULL, 0, 0, 3, 3, a);
    gfx_fill_triangle(NULL, 0, 0, 2, 0, 0, 2, a);
    assert(font_text_width(NULL, 1) == 0);
    assert(font_text_width("AB", 0) == 0);
    font_draw_text(NULL, 0, 0, "HI", a, 1);
    assert(present_save_ppm(NULL, "tests/tmp_unused.ppm") == -1);

    Framebuffer *fb = fb_create(16, 16);
    assert(fb != NULL);
    uint32_t bg = gfx_rgb(10, 20, 30);
    uint32_t fg = gfx_rgb(250, 10, 10);
    fb_clear(fb, bg);

    // Non-positive and completely off-screen shapes do not modify pixels
    gfx_fill_rect(fb, 2, 2, 0, 5, fg);
    gfx_fill_rect(fb, 2, 2, 5, -3, fg);
    gfx_fill_rect(fb, -10, 2, 5, 5, fg);
    gfx_fill_rect(fb, 20, 2, 5, 5, fg);
    gfx_fill_gradient_v(fb, 0, 0, 5, 0, fg, b);
    gfx_fill_ellipse(fb, 8, 8, 0, 3, fg);
    gfx_fill_ellipse(fb, 8, 8, 3, -1, fg);
    gfx_fill_triangle(fb, 0, 0, 4, 4, 8, 8, fg); // collinear: area == 0
    font_draw_text(fb, 0, 0, "HI", fg, 0);
    font_draw_text(fb, 0, 0, NULL, fg, 1);
    font_draw_text(fb, 0, 0, "_,'", fg, 1); // unsupported chars draw nothing
    for (int y = 0; y < 16; y++)
    {
        for (int x = 0; x < 16; x++)
        {
            assert(gfx_get_pixel(fb, x, y) == bg);
        }
    }

    // 1-row gradient uses top color; negative-y clipped gradient interpolates
    gfx_fill_gradient_v(fb, 0, 0, 4, 1, fg, b);
    assert(gfx_get_pixel(fb, 0, 0) == fg);
    gfx_fill_gradient_v(fb, 4, -2, 4, 5, gfx_rgb(0, 0, 0), gfx_rgb(0, 0, 200));
    assert(gfx_b(gfx_get_pixel(fb, 4, 0)) == 100);
    assert(gfx_b(gfx_get_pixel(fb, 4, 2)) == 200);

    // Single-point, diagonal, steep, and clipped lines
    fb_clear(fb, bg);
    gfx_draw_line(fb, 5, 5, 5, 5, fg);
    assert(gfx_get_pixel(fb, 5, 5) == fg);
    gfx_draw_line(fb, 15, 0, 0, 15, fg);
    assert(gfx_get_pixel(fb, 15, 0) == fg && gfx_get_pixel(fb, 0, 15) == fg);
    gfx_draw_line(fb, -4, 8, 20, 8, fg);
    assert(gfx_get_pixel(fb, 0, 8) == fg && gfx_get_pixel(fb, 15, 8) == fg);

    // Opposite-winding triangle (area < 0) and clipped triangle
    fb_clear(fb, bg);
    gfx_fill_triangle(fb, 2, 2, 2, 10, 10, 2, fg);
    assert(gfx_get_pixel(fb, 4, 4) == fg);
    gfx_fill_triangle(fb, -5, 8, 5, 8, 0, 18, b);
    assert(gfx_get_pixel(fb, 0, 10) == b);

    // PPM error paths
    assert(present_save_ppm(fb, NULL) == -1);
    assert(present_save_ppm(fb, "/nonexistent_dir_cs36/out.ppm") == -1);

    fb_destroy(fb);
}

// ---------- sprite2b.c & scene.c edge cases ----------

static void write_temp_sprite(const char *content)
{
    FILE *fp = fopen(TMP_SPRITE, "w");
    assert(fp != NULL);
    fputs(content, fp);
    fclose(fp);
}

static void test_sprite2b_and_scene_edges(void)
{
    remove(TMP_SPRITE);

    assert(sprite2b_load(NULL) == NULL);
    assert(sprite2b_load("tests/does_not_exist.txt") == NULL);
    assert(sprite2b_load_class(NULL, "mage", "idle") == NULL);
    assert(sprite2b_load_class("sprites", NULL, "idle") == NULL);
    assert(sprite2b_load_class("sprites", "mage", NULL) == NULL);

    char long_dir[300];
    memset(long_dir, 'a', sizeof(long_dir) - 1);
    long_dir[sizeof(long_dir) - 1] = '\0';
    assert(sprite2b_load_class(long_dir, "mage", "idle") == NULL);

    // Invalid sprites: empty/comment-only, invalid digit, ragged rows
    write_temp_sprite("# only comments\n\n   # indented comment\n");
    assert(sprite2b_load(TMP_SPRITE) == NULL);

    write_temp_sprite("012\n042\n");
    assert(sprite2b_load(TMP_SPRITE) == NULL);

    write_temp_sprite("0123\n01\n");
    assert(sprite2b_load(TMP_SPRITE) == NULL);

    // Valid 5x3 (15 pixels, non-multiple of 4) with comments and spaces
    write_temp_sprite("# header\n\n0 1 2 3 1\n3 2 1 0 2\n1 0 3 2 3\n");
    Sprite2B *sp = sprite2b_load(TMP_SPRITE);
    assert(sp != NULL && sp->width == 5 && sp->height == 3);
    assert(sprite2b_get(sp, 4, 0) == 1);
    assert(sprite2b_get(sp, 0, 1) == 3);
    assert(sprite2b_get(sp, 4, 2) == 3);
    assert(sprite2b_get(sp, -1, 0) == 0);
    assert(sprite2b_get(sp, 5, 0) == 0);
    assert(sprite2b_get(NULL, 0, 0) == 0);

    Framebuffer *fb = fb_create(16, 16);
    assert(fb != NULL);
    uint32_t bg = gfx_rgb(0, 0, 0);
    uint32_t pal[4] = {0, gfx_rgb(10, 10, 10), gfx_rgb(20, 20, 20), gfx_rgb(30, 30, 30)};
    fb_clear(fb, bg);
    gfx_blit_sprite2b(fb, sp, pal, 0, 0, 0, 0);  // scale 0: no-op
    gfx_blit_sprite2b(fb, sp, pal, 0, 0, -2, 0); // negative scale: no-op
    gfx_blit_sprite2b(NULL, sp, pal, 0, 0, 1, 0);
    gfx_blit_sprite2b(fb, NULL, pal, 0, 0, 1, 0);
    gfx_blit_sprite2b(fb, sp, NULL, 0, 0, 1, 0);
    assert(gfx_get_pixel(fb, 1, 0) == bg);

    sprite2b_destroy(sp);
    sprite2b_destroy(NULL);
    remove(TMP_SPRITE);

    // scene.c edges
    Mage zeroMage = {.mHealth = 0, .mMana = 0};
    Warrior zeroWar = {.wHealth = 0};
    assert(scene_create(NULL, &zeroMage, &zeroWar) == NULL);
    assert(scene_create("missing_dir", &zeroMage, &zeroWar) == NULL);
    assert(scene_create("sprites", NULL, &zeroWar) == NULL);
    assert(scene_create("sprites", &zeroMage, NULL) == NULL);

    BattleScene *scene = scene_create("sprites", &zeroMage, &zeroWar);
    assert(scene != NULL);
    assert(scene->mage_max_hp == 1 && scene->mage_max_mana == 1 && scene->warrior_max_hp == 1);

    // Negative bob indices wrap properly
    assert(scene_bob_offset(-1, 0) == scene_bob_offset(7, 0));
    assert(scene_bob_offset(-3, -2) == scene_bob_offset(3, 0));

    // Safe NULLs and over-max / negative HP + stamina rendering
    scene_step(NULL);
    scene_render(NULL, &zeroMage, &zeroWar, scene);
    Framebuffer *sfb = fb_create(SCENE_WIDTH, SCENE_HEIGHT);
    assert(sfb != NULL);
    zeroMage.mHealth = 500;
    zeroMage.mMana = -10;
    zeroWar.wHealth = 500;
    zeroWar.maxStamina = WARRIOR_MAX_STAMINA;
    zeroWar.stamina = WARRIOR_MAX_STAMINA * 2;
    scene_render(sfb, &zeroMage, &zeroWar, scene);

    // scene_draw_textbox clamps > SCENE_TEXT_LINES and skips NULL lines
    const char *manyLines[6] = {"L1", NULL, "L3", "L4", "L5", "L6"};
    scene_draw_textbox(sfb, manyLines, 6);

    fb_destroy(sfb);
    fb_destroy(fb);
    scene_destroy(scene);
    scene_destroy(NULL);

    // present_sdl_available returns a boolean (0 or 1)
    int avail = present_sdl_available();
    assert(avail == 0 || avail == 1);
}

int main(void)
{
    test_combat_and_stats_edges();
    test_moves_and_turn_edges();
    test_simulateRounds_edges();
    test_logs_edges();
    test_gfx_font_and_ppm_edges();
    test_sprite2b_and_scene_edges();
    puts("test_edge_cases: all passed");
    return 0;
}
