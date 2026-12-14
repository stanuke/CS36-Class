// The window's battle log (plan 3.2): event sentences, colours, the growable
// line array, the outcome banner text and its fade timing.
#include "battle_log.h"
#include "screen_battle.h"
#include "turn.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void seeded_round(void)
{
    Mage m = {.mName = "Merlin", .mHealth = 100, .mMana = 100, .accuracy = 1, .spellPower = 20};
    Warrior w = {.wName = "Conan", .wHealth = 100, .attack = 10, .accuracy = 1};
    giveStarterMoves(&m, &w);
    EventQueue q = {0};
    events_set_sink(&q);
    srand(42);
    BattleRound round = {0};
    events_emit((BattleEvent){EV_ROUND, 0, 0, 1, NO_MOVE});
    round.mageDamage = mageTurn(&m, &w, MOVE_EMBER_LASH);
    round.warriorDamage = warriorTurn(&m, &w, MOVE_SWING);
    endRound(&m, &w, &round);
    events_emit((BattleEvent){EV_XP, 'M', 'M', 12, -1}); // XP has no line of its own
    BattleLog log = {0};
    const char *expected[] = {"Round 1",          "  Merlin used Ember Lash.",
                              "  Conan takes 26.", "  Conan is burning (3).",
                              "  Conan used Swing.", "  Merlin takes 10.",
                              "  Conan burns for 5."};
    assert(log_build(&log, &q, &m, &w) == 7);
    for (int i = 0; i < 7; i++)
        assert(!strcmp(log.lines[i].text, expected[i]));
    assert(log.lines[0].font == TITLE && log.lines[1].font == BODY);
    assert(log.lines[3].color == ORANGE && log.lines[6].color == ORANGE &&
           log.lines[2].color == INK);
    // Rebuilding replaces the lines instead of adding to them.
    assert(log_build(&log, &q, &m, &w) == 7 && log.count == 7);
    log_free(&log);
    assert(!log.lines && !log.count && !log.capacity);
    events_free(&q);
}
static void every_event(void)
{
    Mage m = {.mName = "Merlin"};
    Warrior w = {.wName = "Conan"};
    LogLine l;
    struct
    {
        BattleEvent e;
        const char *text;
        int color;
    } cases[] = {
        {{EV_MISS, 'W', 'M', 0, MOVE_SWING}, "  Conan missed.", SLATE},
        {{EV_DODGE, 'M', 'W', 0, MOVE_FIREBALL}, "  Conan dodged.", SLATE},
        {{EV_CRIT, 'M', 'W', 48, MOVE_FIREBALL}, "  CRIT! Conan takes 48.", RED},
        {{EV_STUNNED, 'W', 'M', 1, NO_MOVE}, "  Merlin is stunned.", VIOLET},
        {{EV_STUN_SKIP, 'M', 'M', 0, NO_MOVE}, "  Merlin is stunned and loses the turn.", VIOLET},
        {{EV_LIFESTEAL, 'M', 'M', 8, MOVE_LEECH_RAY}, "  Merlin drains 8 HP.", GREEN},
        {{EV_REST, 'W', 'W', 30, 1}, "  Conan rests: +30 HP.", GREEN},
        {{EV_LEVEL_UP, 'W', 'W', 1, 5}, "  Conan reached level 5!", DARK_GOLD},
        {{EV_SKILL_LEARNED, 'M', 'M', 0, MOVE_FROST_SHARD}, "  Merlin learned Frost Shard.",
         ROYAL},
        {{EV_GEAR_EQUIPPED, 'M', 'M', 0, findGearByName("Oak Staff")},
         "  Merlin equipped Oak Staff.", ROYAL},
        {{EV_NUKE, 0, 0, 0, NO_MOVE}, "  A nuke drops on the arena!", CRIMSON},
        {{EV_FAINT, 0, 'W', 0, NO_MOVE}, "  Conan faints.", CRIMSON},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++)
    {
        assert(log_line_for_event(&cases[i].e, &m, &w, &l) == 1);
        assert(!strcmp(l.text, cases[i].text) && l.color == cases[i].color && l.font == BODY);
    }
    assert(!log_line_for_event(&(BattleEvent){EV_XP, 'M', 'M', 5, -1}, &m, &w, &l));

    // Long fights grow the array past its first 64 lines.
    EventQueue q = {0};
    events_set_sink(&q);
    for (int i = 0; i < 200; i++)
        events_emit((BattleEvent){EV_ROUND, 0, 0, i + 1, NO_MOVE});
    events_set_sink(NULL);
    BattleLog log = {0};
    assert(log_build(&log, &q, &m, &w) == 200 && log.capacity >= 200);
    assert(!strcmp(log.lines[199].text, "Round 200"));
    log_free(&log);
    events_free(&q);
}
static void outcome(void)
{
    Mage m = {.mName = "Merlin", .mHealth = 50};
    Warrior w = {.wName = "Conan", .wHealth = 0};
    Game g = {.m = &m, .w = &w, .side = 'M'};
    char buf[32];
    int color;
    assert(!strcmp(game_outcome(&g, buf, sizeof buf, &color), "YOU WON") && color == GOLD);
    g.side = 'W';
    assert(!strcmp(game_outcome(&g, buf, sizeof buf, &color), "YOU LOST") && color == CRIMSON);
    g.side = 0;
    assert(!strcmp(game_outcome(&g, buf, sizeof buf, &color), "MERLIN WINS") && color == ROYAL);
    m.mHealth = 0;
    w.wHealth = 50;
    assert(!strcmp(game_outcome(&g, buf, sizeof buf, &color), "CONAN WINS") && color == RED);
    w.wHealth = 0; // the nuke
    assert(!strcmp(game_outcome(&g, buf, sizeof buf, &color), "DRAW") && color == SLATE);
    // Neither can hurt the other: stalemate. Ended early otherwise: draw.
    Mage stuck = {.mName = "Merlin", .mHealth = 50, .defence = 999};
    Warrior wall = {.wName = "Conan", .wHealth = 50, .defence = 999, .maxStamina = 10};
    giveStarterMoves(&stuck, &wall);
    g = (Game){.m = &stuck, .w = &wall, .side = 'M'};
    assert(!strcmp(game_outcome(&g, buf, sizeof buf, &color), "STALEMATE") && color == SLATE);
    stuck.defence = 0;
    stuck.mMana = 100;
    stuck.spellPower = 2000;
    assert(!strcmp(game_outcome(&g, buf, sizeof buf, &color), "DRAW"));

    // ~0.5 s fade in, ~1.5 s hold, ~0.5 s out, in eight dither steps.
    assert(banner_level(-1) == 0 && banner_level(0) == 1 && banner_level(14) == 4);
    assert(banner_level(BANNER_FADE) == 8 && banner_level(BANNER_FADE + BANNER_HOLD - 1) == 8);
    assert(banner_level(BANNER_TICKS - 1) == 0 && banner_level(BANNER_TICKS) == 0);
    for (int t = 1; t < BANNER_TICKS; t++)
        assert(t < BANNER_FADE + BANNER_HOLD ? banner_level(t) >= banner_level(t - 1)
                                             : banner_level(t) <= banner_level(t - 1));
}
int main(void)
{
    seeded_round();
    every_event();
    outcome();
    printf("test_battle_log: all passed\n");
    return 0;
}
