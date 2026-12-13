// Tests for issue #33: XP thresholds, level ups, the XP bar, and saved
// profiles (parse, save, load, old or broken files).

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "battle.h"
#include "moves.h"
#include "profile.h"
#include "xp.h"

#define TMP_PROFILES "tests/tmp_profiles.csv"

// ---------- XP rules ----------
static void test_thresholds(void)
{
    assert(xpForNextLevel(1) == 100);
    assert(xpForNextLevel(2) == 200);
    assert(xpForNextLevel(5) == 500);
    assert(xpForNextLevel(0) == 100); // a {0} struct counts as level 1
    assert(winBonusXp(1) == 25);
    assert(winBonusXp(4) == 100);
}

static void test_add_xp(void)
{
    int level = 1, xp = 0;
    assert(addXp(&level, &xp, 99) == 0 && level == 1 && xp == 99);
    assert(addXp(&level, &xp, 1) == 1 && level == 2 && xp == 0); // exactly 100
    assert(addXp(&level, &xp, -50) == 0 && xp == 0);              // ignored

    // one big gain crosses several levels: 200 (lv2) + 300 (lv3) + 10 left
    assert(addXp(&level, &xp, 510) == 2 && level == 4 && xp == 10);

    level = 0; // {0} struct
    xp = 0;
    assert(addXp(&level, &xp, 0) == 0 && level == 1);
}

static void test_xp_bar(void)
{
    char out[64];
    xpBar(out, sizeof(out), 3, 140);
    assert(strcmp(out, "Lv 3 [####------] 140/300 XP") == 0); // 140/300 = 4.67 -> 4
    xpBar(out, sizeof(out), 1, 0);
    assert(strcmp(out, "Lv 1 [----------] 0/100 XP") == 0);
    xpBar(out, sizeof(out), 1, 100);
    assert(strcmp(out, "Lv 1 [##########] 100/100 XP") == 0);
    xpBar(out, sizeof(out), 1, 250); // never over-full
    assert(strstr(out, "[##########]") != NULL);
    char tiny[8];
    xpBar(tiny, sizeof(tiny), 1, 50); // cut short, still a string
    assert(strlen(tiny) == sizeof(tiny) - 1);
}

static void test_level_up_stats(void)
{
    Mage m = {.level = 1, .mHealth = 100, .maxHealth = 100, .mMana = 50, .spellPower = 20,
              .defence = 5};
    gainMageXp(&m, 350); // 100 -> lv2, 200 -> lv3, 50 left
    assert(m.level == 3 && m.exp_point == 50);
    assert(m.mHealth == 100 + 2 * MAGE_LEVEL_HP && m.maxHealth == m.mHealth);
    assert(m.mMana == 50 + 2 * MAGE_LEVEL_MANA);
    assert(m.spellPower == 20 + 2 * MAGE_LEVEL_POWER && m.defence == 5 + 2 * LEVEL_DEFENCE);

    Warrior w = {.level = 1, .wHealth = 100, .attack = 10};
    levelUpWarrior(&w, 0); // no levels, no change
    assert(w.wHealth == 100);
    levelUpWarrior(&w, 1);
    assert(w.wHealth == 100 + WARRIOR_LEVEL_HP && w.attack == 10 + WARRIOR_LEVEL_ATTACK);
}

static void test_round_and_win_xp(void)
{
    Mage m = {.mName = "M", .level = 1, .mHealth = 50};
    Warrior w = {.wName = "W", .level = 2, .wHealth = 5};
    BattleRound r = {.mageDamage = 30, .warriorDamage = 12};
    awardRoundXp(&m, &w, &r);
    assert(m.exp_point == 30 && w.exp_point == 12);
    awardWinXp(&m, &w); // warrior is out: mage wins 25 * 1
    assert(m.exp_point == 55 && w.exp_point == 12);

    w.wHealth = 50; // nobody out: a draw gives no bonus
    awardWinXp(&m, &w);
    assert(m.exp_point == 55);
}

// ---------- profiles ----------
static void test_parse_and_format(void)
{
    Profile p;
    assert(parseProfileLine("Merlin,M,3,140,Frost Lance|Soul Drain\n", &p) == 1);
    assert(strcmp(p.name, "Merlin") == 0 && p.cls == 'M' && p.level == 3 && p.xp == 140);
    assert(p.skillCount == 2 && p.skills[0] == MOVE_FROST_LANCE && p.skills[1] == MOVE_SOUL_DRAIN);

    // unknown skills are skipped; an empty skills column is fine
    assert(parseProfileLine("Bob,W,1,0,Gone Move|Cleave", &p) == 1);
    assert(p.skillCount == 1 && p.skills[0] == MOVE_CLEAVE);
    assert(parseProfileLine("Bob,W,2,5,\n", &p) == 1 && p.skillCount == 0);
    assert(parseProfileLine("Bob,W,2,5", &p) == 1 && p.skillCount == 0); // old row, no column

    // header, blanks, bad class / level / XP are not rows
    assert(parseProfileLine(PROFILES_HEADER, &p) == 0);
    assert(parseProfileLine("\n", &p) == 0);
    assert(parseProfileLine("Bob,X,1,0,", &p) == 0);
    assert(parseProfileLine("Bob,W,0,0,", &p) == 0);
    assert(parseProfileLine("Bob,W,1,-5,", &p) == 0);

    Profile q = {.name = "Ann", .cls = 'W', .level = 2, .xp = 7, .skills = {MOVE_JAB, MOVE_CLEAVE},
                 .skillCount = 2};
    char line[128];
    formatProfileLine(&q, line, sizeof(line));
    assert(strcmp(line, "Ann,W,2,7,Jab|Cleave,\n") == 0); // empty gear column (v5.4.0)
    Profile back;
    assert(parseProfileLine(line, &back) == 1 && back.skillCount == 2 && back.xp == 7);
}

static void test_save_and_load(void)
{
    remove(TMP_PROFILES);
    Profile p;
    assert(loadProfile(TMP_PROFILES, "Ann", 'W', &p) == 0); // no file yet

    Profile ann = {.name = "Ann", .cls = 'W', .level = 2, .xp = 7};
    Profile mia = {.name = "Mia", .cls = 'M', .level = 1, .xp = 3,
                   .skills = {MOVE_METEOR}, .skillCount = 1};
    assert(saveProfile(TMP_PROFILES, &ann) == 0);
    assert(saveProfile(TMP_PROFILES, &mia) == 0);
    ann.level = 3;
    assert(saveProfile(TMP_PROFILES, &ann) == 0); // replaces, doesn't append

    assert(loadProfile(TMP_PROFILES, "Ann", 'W', &p) == 1 && p.level == 3);
    assert(loadProfile(TMP_PROFILES, "Ann", 'M', &p) == 0); // same name, other class
    assert(loadProfile(TMP_PROFILES, "Mia", 'M', &p) == 1 && p.skills[0] == MOVE_METEOR);

    // the file has the header and exactly two rows
    FILE *f = fopen(TMP_PROFILES, "r");
    assert(f != NULL);
    char line[128];
    int lines = 0;
    while (fgets(line, sizeof(line), f) != NULL)
    {
        lines++;
    }
    fclose(f);
    assert(lines == 3);

    // a broken line is kept as it was, and doesn't stop loading
    f = fopen(TMP_PROFILES, "a");
    fputs("garbage without commas", f); // no newline at the end
    fclose(f);
    assert(saveProfile(TMP_PROFILES, &mia) == 0);
    assert(loadProfile(TMP_PROFILES, "Ann", 'W', &p) == 1);
    remove(TMP_PROFILES);
}

static void test_fighter_round_trip(void)
{
    Mage m = {.mName = "Mia", .mHealth = 100, .maxHealth = 100, .spellPower = 10};
    Warrior w = {.wName = "Ann", .wHealth = 100, .attack = 10};
    giveStarterMoves(&m, &w);
    learnMove(m.moves, &m.moveCount, MOVE_METEOR);
    m.level = 3;
    m.exp_point = 42;

    Profile p;
    profileFromMage(&m, &p);
    assert(p.level == 3 && p.xp == 42 && p.skillCount == 1 && p.skills[0] == MOVE_METEOR);

    Mage fresh = {.mName = "Mia", .mHealth = 100, .maxHealth = 100, .spellPower = 10};
    Warrior w2 = {0};
    giveStarterMoves(&fresh, &w2);
    applyProfileToMage(&fresh, &p);
    assert(fresh.level == 3 && fresh.exp_point == 42);
    assert(fresh.mHealth == 100 + 2 * MAGE_LEVEL_HP); // 2 levels of bonus on typed stats
    assert(fresh.moveCount == 3 && fresh.moves[2] == MOVE_METEOR);
}

int main(void)
{
    test_thresholds();
    test_add_xp();
    test_xp_bar();
    test_level_up_stats();
    test_round_and_win_xp();
    test_parse_and_format();
    test_save_and_load();
    test_fighter_round_trip();
    puts("test_xp: all passed");
    return 0;
}
