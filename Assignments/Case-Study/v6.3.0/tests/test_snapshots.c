#include "screen_battle.h"
#include "moves.h"
#include "stage.h"
#include "hud.h"
#include "ui.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include "scene.h"
#include "present_ppm.h"
#include "layout.h"

static FILE *golden;
static int update, failed;
// Hash RGB bytes in PPM order so the golden is independent of host byte order.
static void snapshot(const char *name, Framebuffer *fb)
{
    char path[256];
    snprintf(path, sizeof path, "build/snapshots/%s.ppm", name);
    assert(present_save_ppm(fb, path) == 0);
    uint32_t crc = UINT32_MAX;
    for (int i = 0; i < fb->width * fb->height; i++)
        for (int shift = 16; shift >= 0; shift -= 8)
        {
            crc ^= (fb->pixels[i] >> shift) & 255;
            for (int j = 0; j < 8; j++)
                crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0);
        }
    char actual[160], expected[160] = {0};
    snprintf(actual, sizeof actual, "%s %08x\n", name, (unsigned)~crc);
    if (update)
        fputs(actual, golden);
    else if (!fgets(expected, sizeof expected, golden) || strcmp(actual, expected))
    {
        fprintf(stderr, "snapshot mismatch: %sExpected %s", actual, expected);
        failed = 1;
    }
}
int main(int argc, char **argv)
{
    update = argc == 2 && !strcmp(argv[1], "--update-golden");
    mkdir("build", 0755);
    mkdir("build/snapshots", 0755);
    golden = fopen("tests/golden/snapshots.txt", update ? "w" : "r");
    assert(golden);
    srand(42);
    Mage m = {.mName = "Merlin",
              .mHealth = 120,
              .maxHealth = 120,
              .mMana = 60,
              .maxMana = 60,
              .spellPower = 30,
              .level = 3,
              .accuracy = 1};
    Warrior w = {.wName = "Conan",
                 .wHealth = 150,
                 .maxHealth = 150,
                 .attack = 25,
                 .level = 4,
                 .accuracy = 1};
    BattleScene *scene = scene_create("sprites", &m, &w);
    assert(scene);
    Framebuffer *old = fb_create(SCENE_WIDTH, SCENE_HEIGHT);
    assert(old);
    scene_render(old, &m, &w, scene);
    const char *lines[] = {"MERLIN HP 120 MANA 60: PICK A MOVE", "1 ARCANE BOLT 10",
                           "2 FIREBALL 25"};
    scene_draw_textbox(old, lines, 3);
    snapshot("before", old);
    fb_destroy(old);
    scene_destroy(scene);
    ui_init();
    Framebuffer *fb = fb_create(CANVAS_W, CANVAS_H);
    assert(fb);
    fb_clear(fb, palette[NAVY]);
    ui_window(fb, 30, 30, 180, 120, NORMAL);
    snapshot("window", fb);
    ui_text(fb, TITLE, 120, 40, "Arena", ROYAL, CENTER | SHADOW);
    snapshot("text", fb);
    ui_bar(fb, 48, 80, 138, 6, 28, 50, 40, LEAF);
    snapshot("bar", fb);
    ui_icon(fb, BURN, 48, 99);
    snapshot("icon", fb);
    ui_card(fb, 230, 30, 180, 40, 3, HIGHLIGHT);
    snapshot("card", fb);
    ui_cursor(fb, 245, 50, 0);
    snapshot("cursor", fb);
    ui_dim(fb, 4);
    snapshot("dim", fb);
    ui_banner(fb, BANNER_Y, BANNER_H, GOLD, "YOU WON", 8);
    snapshot("banner", fb);
    LogLine example = {"Merlin takes 10 damage.", RED, BODY};
    ui_scroll_text(fb, &example, 1, 0);
    snapshot("scroll", fb);

    fb_clear(fb, palette[NAVY]);
    hud(fb, &m, &w, 'W', 0, meters('W', &m, &w));
    hud(fb, &m, &w, 'M', 1, meters('M', &m, &w));
    snapshot("full", fb);
    m.status = (Status){.burnTurns = 2, .stunned = 1};
    hud(fb, &m, &w, 'M', 1, (Meters){60, 30, 60});
    snapshot("half", fb);
    hud(fb, &m, &w, 'M', 1, (Meters){12, 0, 12});
    snapshot("low", fb);
    m.status = (Status){0};

    Stage stage;
    stage_init(&stage, "sprites", &m, &w);
    for (int i = 0; i < 3; i++)
    {
        stage_draw(fb, &stage, &m, &w, "MW"[i], 0, 0, 0);
        snapshot((const char *[]){"mage", "warrior", "auto"}[i], fb);
    }
    stage_close(&stage);

    giveStarterMoves(&m, &w);
    Game g;
    int count = 0, cap = 4;
    BattleRound *logs = calloc(cap, sizeof *logs);
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    game_draw(&g, fb);
    snapshot("moves", fb);
    g.skills = 2;
    g.offers[0] = MOVE_FROST_SHARD;
    g.offers[1] = MOVE_LEECH_RAY;
    game_draw(&g, fb);
    snapshot("offer_skill", fb);
    g.cursor = 2;
    game_draw(&g, fb);
    snapshot("offer_skip", fb);
    g.skills = 0;
    g.cursor = 0;
    g.items = 3;
    g.gear[0] = findGearByName("Crystal Wand");
    g.gear[1] = findGearByName("Chain Mail");
    g.gear[2] = findGearByName("Owl Amulet");
    game_draw(&g, fb);
    snapshot("offer_gear", fb);
    // Gear compare (plan 4.3): an Oak Staff in the weapon slot against the wand.
    Mage plain = m;
    equipMage(&m, findGearByName("Oak Staff"));
    game_draw(&g, fb);
    snapshot("offer_compare", fb);
    m = plain;
    g.items = 0;
    // Level-up banner (plan 4.3): two levels at once, before any offer.
    g.levelup = 2;
    g.level_to = 5;
    game_draw(&g, fb);
    snapshot("levelup", fb);
    g.levelup = 0;
    g.rest = 1;
    game_draw(&g, fb);
    snapshot("offer_rest", fb);
    g.cursor = 1;
    game_draw(&g, fb);
    snapshot("offer_side", fb);
    g.paused = 1;
    game_draw(&g, fb);
    snapshot("pause", fb);
    g.confirm = 1;
    game_draw(&g, fb);
    snapshot("pause_quit", fb);
    g.confirm = 0;
    g.paused = 0;
    g.rest = 0;
    g.cursor = 0;

    // End sequence (plan 3.2): banner fade steps 0, 4 and 8, then the log page.
    events_set_sink(&g.events);
    srand(42);
    w.wHealth = 30;
    m.spellPower = 400;
    for (int i = 0; i < 100 && game_choice(&g) != FINISHED; i++)
    {
        Choice c = game_choice(&g);
        game_key(&g, game_busy(&g) || c == ADVANCE         ? ' '
                     : c == PICK_MOVE || c == PICK_REST ? '1'
                                                        : '0');
    }
    assert(game_choice(&g) == FINISHED);
    game_key(&g, ' '); // skip the last round's playback
    game_tick(&g);
    const int steps[] = {BANNER_TICKS - 1, 14, BANNER_FADE};
    for (int i = 0; i < 3; i++)
    {
        g.end_tick = steps[i];
        game_draw(&g, fb);
        snapshot((const char *[]){"banner_0", "banner_4", "banner_8"}[i], fb);
    }
    game_key(&g, KEY_ENTER);
    game_draw(&g, fb);
    snapshot("log", fb);
    game_close(&g);

    // Mid-round playback (plan 2.2): a seeded round, 34 ticks in.
    Mage m2 = {.mName = "Merlin", .mHealth = 120, .maxHealth = 120, .mMana = 60, .maxMana = 60,
               .spellPower = 30, .level = 3, .accuracy = 1};
    Warrior w2 = {.wName = "Conan", .wHealth = 150, .maxHealth = 150, .stamina = 50,
                  .maxStamina = 50, .attack = 25, .level = 4, .accuracy = 1};
    giveStarterMoves(&m2, &w2);
    count = 0;
    srand(5);
    game_init(&g, &m2, &w2, &count, &logs, &cap, 'M', "sprites");
    game_key(&g, '1');
    assert(game_busy(&g));
    for (int i = 0; i < 18; i++) // the Arcane Bolt in flight, with its trail (plan 2.6)
        game_tick(&g);
    game_draw(&g, fb);
    snapshot("projectile", fb);
    for (int i = 18; i < 34; i++)
        game_tick(&g);
    game_draw(&g, fb);
    snapshot("playback", fb);
    for (int i = 0; i < 36; i++) // the first number is fading out (plan 2.3)
        game_tick(&g);
    game_draw(&g, fb);
    snapshot("popup_fade", fb);
    game_close(&g);

    // Impact (plan 2.5): a Titan Fall crit, two ticks after it lands: the
    // mage flashes white, leans back, and the arena shakes.
    game_init(&g, &m2, &w2, &count, &logs, &cap, 'M', "sprites");
    BattleEvent quake[] = {{EV_MOVE_USED, 'W', 'M', 40, MOVE_TITAN_FALL},
                           {EV_CRIT, 'W', 'M', 60, MOVE_TITAN_FALL}};
    Meters from[2] = {meters('M', &m2, &w2), meters('W', &m2, &w2)};
    timeline_build(&g.seq, quake, 2, from);
    while (g.seq.clock < g.seq.cues[4].start + 2)
        game_tick(&g);
    game_draw(&g, fb);
    snapshot("impact", fb);
    game_close(&g);

    // Status overlays (plan 2.7): the warrior burns, the mage is stunned,
    // and a Leech Ray's motes stream back to the mage.
    game_init(&g, &m2, &w2, &count, &logs, &cap, 'M', "sprites");
    BattleEvent leech[] = {{EV_MOVE_USED, 'M', 'W', 16, MOVE_LEECH_RAY},
                           {EV_HIT, 'M', 'W', 20, MOVE_LEECH_RAY},
                           {EV_LIFESTEAL, 'M', 'M', 6, MOVE_LEECH_RAY}};
    from[0] = meters('M', &m2, &w2);
    from[1] = meters('W', &m2, &w2);
    timeline_build(&g.seq, leech, 3, from);
    g.burning[1] = g.stunned[0] = 1;
    for (int i = 0; i < 64; i++)
        game_tick(&g);
    game_draw(&g, fb);
    snapshot("status", fb);
    game_close(&g);

    // Rest stop (plan 4.4): the heal by the fire, a side battle mid-fight and
    // its result once played out.
    const char *rest_names[3] = {"rest_heal", "rest_fight", "rest_done"};
    for (int i = 0; i < 2; i++)
    {
        Mage m3 = m2;
        Warrior w3 = w2;
        m3.mHealth = 60;
        m3.defence = 2;
        count = 0;
        srand(11);
        game_init(&g, &m3, &w3, &count, &logs, &cap, 'M', "sprites");
        g.rest = 1;
        game_tick(&g);
        rest_pick(&g, i ? REST_CHOICE_SIDE : REST_CHOICE_REST);
        for (int t = 0; t < (i ? 100 : 20); t++)
            game_tick(&g);
        assert(g.screen == SCREEN_REST && game_busy(&g) == 0);
        game_draw(&g, fb);
        snapshot(rest_names[i], fb);
        if (i)
        {
            game_key(&g, ' ');
            game_tick(&g);
            game_draw(&g, fb);
            snapshot(rest_names[2], fb);
        }
        game_close(&g);
    }

    // End screens (plan 4.5): the tea party's question, the cups, the
    // reveal, then the results page with the XP bars half filled.
    {
        Mage m4 = {0};
        Warrior w4 = {0};
        mageCreate(&m4, "Merlin", 100, 100, 3, 80);
        warriorCreate(&w4, "Conan", 120, 3, 80);
        giveStarterMoves(&m4, &w4);
        count = 0;
        srand(8);
        game_init(&g, &m4, &w4, &count, &logs, &cap, 'M', "sprites");
        g.finished = 1; // no saving from the snapshot test
        game_tick(&g);
        game_key(&g, KEY_ENTER);
        game_key(&g, KEY_ENTER);
        assert(g.screen == SCREEN_END && g.end_phase == END_TEA_ASK);
        game_draw(&g, fb);
        snapshot("tea_ask", fb);
        game_key(&g, 'y');
        game_key(&g, KEY_RIGHT);
        game_draw(&g, fb);
        snapshot("tea_cup", fb);
        game_key(&g, KEY_ENTER);
        game_draw(&g, fb);
        snapshot("tea_reveal", fb);
        g.result = (BattleResult){battleWinner(&m4, &w4), 87, 412};
        g.start_level[0] = 1;
        g.start_xp[0] = 40;
        m4.level = 2;
        m4.exp_point = 60;
        game_key(&g, KEY_ENTER);
        for (int i = 0; i < XP_FILL_TICKS / 2; i++)
            game_tick(&g);
        game_draw(&g, fb);
        snapshot("results_fill", fb);
        game_key(&g, KEY_ENTER);
        game_draw(&g, fb);
        snapshot("results", fb);
        game_close(&g);
    }

    // Screens (plan 4.1): the title and the setup screen's name entry.
    count = 0;
    game_open(&g, &m2, &w2, &count, &logs, &cap, 'M', "sprites", SCREEN_TITLE);
    game_draw(&g, fb);
    snapshot("title", fb);
    snprintf(g.profiles, sizeof g.profiles, "build/no-such-profiles.csv");
    game_key(&g, KEY_ENTER);
    game_draw(&g, fb);
    snapshot("setup", fb);
    // Setup (plan 4.2): the mage's steppers on Spell power, then the side picker.
    game_key(&g, KEY_ENTER);
    game_key(&g, KEY_DOWN);
    game_key(&g, KEY_DOWN);
    game_draw(&g, fb);
    snapshot("setup_stats", fb);
    for (int i = 0; i < 3; i++)
        game_key(&g, KEY_ENTER);
    game_draw(&g, fb);
    snapshot("setup_side", fb);
    game_close(&g);
    free(logs);

    ui_close();
    fb_destroy(fb);
    if (!update && fgetc(golden) != EOF)
        failed = 1;
    assert(!fclose(golden));
    return failed;
}
