// Screen router (plan 4.1): a scripted game reaches every screen in order,
// title -> setup -> battle -> rewards -> rest -> end, through keys alone.
#include "combat.h"
#include "profile.h"
#include "screen_battle.h"
#include "turn.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void fighters(Mage *m, Warrior *w)
{
    *m = (Mage){.mName = "Merlin", .mHealth = 400, .maxHealth = 400, .mMana = 300,
                .maxMana = 300, .spellPower = 30, .defence = 5, .level = 1, .accuracy = 0.9,
                .dodgeChance = 0.2, .critChance = 0.05, .critDamage = 100};
    *w = (Warrior){.wName = "Conan", .wHealth = 400, .maxHealth = 400, .attack = 25,
                   .defence = 5, .stamina = 50, .maxStamina = 50, .level = 1, .accuracy = 1,
                   .dodgeChance = 0.05, .critChance = 0.05, .critDamage = 100};
    giveStarterMoves(m, w);
}
// The key a player would press on whatever is showing now.
static int next_key(Game *g)
{
    if (g->screen == SCREEN_REWARDS)
        return g->levelup ? KEY_ENTER : '1';
    if (g->screen == SCREEN_REST)
        return g->rest_scene ? KEY_ENTER : '2';
    if (g->screen != SCREEN_BATTLE || g->ending || game_busy(g))
        return KEY_ENTER;
    Choice c = game_choice(g);
    if (c != PICK_MOVE)
        return ' ';
    int ids[MAX_KNOWN_MOVES], n = knownMoves('M', g->m->moves, g->m->moveCount, ids);
    int pick = aiMoveFor('M', g->m, g->w);
    for (int i = 0; i < n; i++)
        if (ids[i] == pick)
            return '1' + i;
    return KEY_ENTER;
}
static void keys(Game *g, const char *list)
{
    for (; *list; list++)
        game_key(g, *list == '\n' ? KEY_ENTER : *list == 'v' ? KEY_DOWN : *list);
}
// Plays a whole game from the title, typing the setup; returns the screens
// seen, in first-seen order.
static int play(unsigned seed, Screen order[SCREEN_COUNT])
{
    Mage m = {0};
    Warrior w = {0};
    int count = 0, cap = 4, seen = 0, visited[SCREEN_COUNT] = {0};
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    srand(seed);
    game_open(&g, &m, &w, &count, &logs, &cap, 0, "sprites", SCREEN_TITLE);
    snprintf(g.profiles, sizeof g.profiles, "no-such-profiles.csv");
    for (int i = 0; i < 20000 && !g.done; i++)
    {
        if (!visited[g.screen])
        {
            visited[g.screen] = 1;
            order[seen++] = g.screen;
        }
        if (g.screen == SCREEN_SETUP)
        {
            // Long fights reach the rest stop: 400 HP each.
            keys(&g, "\n400v300v30v5\n\n400v25v5\nm");
            assert(g.screen == SCREEN_BATTLE && g.side == 'M' && m.mHealth == 400 &&
                   m.mMana == 300 && m.spellPower == 30 && m.defence == 5 && w.wHealth == 400 &&
                   w.attack == 25 && w.defence == 5 && !strcmp(m.mName, "Merlin"));
            continue;
        }
        game_key(&g, next_key(&g));
        game_tick(&g);
    }
    assert(g.done && !g.quit && !g.aborted);
    game_close(&g);
    free(logs);
    return seen;
}
// Feeds the terminal prompts from a file, as tests/ui does.
static void stdin_from(const char *text)
{
    FILE *f = fopen("screens_stdin.txt", "w");
    assert(f);
    fputs(text, f);
    fclose(f);
    assert(freopen("screens_stdin.txt", "r", stdin));
}
// Setup (plan 4.2): typing names, steppers, limits, ESC back, and the result
// matches the terminal prompts answered the same way, profiles included.
static void setup_screen(void)
{
    char name[MAX_LENGTH] = "";
    setup_type(name, "Sir Lancelot,the");
    assert(!strcmp(name, "SirLancelotthe"));
    setup_type(name, "abcdefghij");
    assert(strlen(name) == MAX_LENGTH - 1);
    assert(setup_clamp(-5) == STAT_MIN && setup_clamp(123456) == STAT_STEP_MAX);

    FILE *f = fopen("screens_profiles.csv", "w");
    assert(f);
    fputs("name,class,level,xp,skills,gear\n"
          "Gandalf,M,3,180,Frost Lance|Soul Drain,Oak Staff\n"
          "Conan,W,2,90,Cleave,\n",
          f);
    fclose(f);

    // The terminal way: main() with --no-gfx.
    Mage tm = {0};
    Warrior tw = {0};
    stdin_from("Gandalf\n150\n120\n25\n8\nConan\n160\n22\n6\n");
    mageInit(&tm);
    warriorInit(&tw);
    giveStarterMoves(&tm, &tw);
    loadFighters("screens_profiles.csv", &tm, &tw);

    // The same answers on the setup screen.
    Mage m = {0};
    Warrior w = {0};
    int count = 0, cap = 4;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    game_open(&g, &m, &w, &count, &logs, &cap, 0, "sprites", SCREEN_TITLE);
    snprintf(g.profiles, sizeof g.profiles, "screens_profiles.csv");
    game_key(&g, KEY_ENTER);
    assert(g.screen == SCREEN_SETUP && g.setup.step == SETUP_MAGE_NAME);
    for (int i = 0; i < 6; i++)
        game_key(&g, 8); // backspace "Merlin"
    game_key(&g, KEY_ENTER); // an empty name is not taken
    assert(g.setup.step == SETUP_MAGE_NAME);
    game_text(&g, "Gand");
    game_key(&g, 'x'); // letters come as text, not as keys
    game_text(&g, "alf");
    keys(&g, "\n");
    assert(g.setup.step == SETUP_MAGE_STATS && !strcmp(g.setup.name[0], "Gandalf"));
    game_text(&g, "99"); // no typing into the steppers as text
    keys(&g, "150v120v");
    game_key(&g, KEY_PGUP); // 30 + 10
    game_key(&g, KEY_PGDN);
    game_key(&g, KEY_PGDN); // 30 - 10 = 20
    for (int i = 0; i < 5; i++)
        game_key(&g, KEY_RIGHT); // 25
    keys(&g, "v");
    game_key(&g, KEY_LEFT);
    game_key(&g, KEY_LEFT);
    game_key(&g, KEY_LEFT);
    game_key(&g, KEY_LEFT);
    game_key(&g, KEY_LEFT);
    game_key(&g, KEY_LEFT); // 5 - 6 stops at STAT_MIN
    assert(g.setup.stats[0][3] == STAT_MIN);
    keys(&g, "8");
    game_key(&g, KEY_UP);
    game_key(&g, KEY_UP);
    game_key(&g, KEY_UP);
    assert(g.setup.row == 0);
    keys(&g, "1500");
    game_key(&g, 8); // backspace: 150
    assert(g.setup.stats[0][0] == 150 && g.setup.stats[0][1] == 120 &&
           g.setup.stats[0][2] == 25 && g.setup.stats[0][3] == 8);
    keys(&g, "\n");
    assert(g.setup.step == SETUP_WARRIOR_NAME);
    game_key(&g, KEY_ESC); // back to the mage's stats, values kept
    assert(g.setup.step == SETUP_MAGE_STATS && g.setup.stats[0][2] == 25);
    keys(&g, "\n\n160v22v6\n");
    assert(g.setup.step == SETUP_SIDE && g.setup.saved_level[0] == 3 &&
           g.setup.saved_level[1] == 2);
    game_key(&g, KEY_RIGHT);
    game_key(&g, KEY_RIGHT);
    assert(g.setup.pick == 2);
    game_key(&g, KEY_RIGHT);
    assert(g.setup.pick == 3); // the two-player card
    game_key(&g, KEY_RIGHT);
    game_key(&g, KEY_RIGHT);
    assert(g.setup.pick == 1); // wrapped around the four cards
    game_key(&g, KEY_ENTER);
    assert(g.screen == SCREEN_BATTLE && g.side == 'W' && g.staged);
    assert(!memcmp(&m, &tm, sizeof m) && !memcmp(&w, &tw, sizeof w));
    assert(m.level == 3 && w.level == 2 && !count && !g.events.count);
    game_close(&g);

    // 'a' picks auto-battle like the terminal prompt.
    game_open(&g, &m, &w, &count, &logs, &cap, 'M', "sprites", SCREEN_SETUP);
    snprintf(g.profiles, sizeof g.profiles, "no-such-profiles.csv");
    keys(&g, "\n\n\n\na");
    assert(g.screen == SCREEN_BATTLE && g.side == 0 && m.mHealth == 100 && w.wHealth == 120);
    game_close(&g);

    // 't' picks two players: the mage is up first.
    game_open(&g, &m, &w, &count, &logs, &cap, 'M', "sprites", SCREEN_SETUP);
    snprintf(g.profiles, sizeof g.profiles, "no-such-profiles.csv");
    keys(&g, "\n\n\n\nt");
    assert(g.screen == SCREEN_BATTLE && g.hotseat && g.side == 'M');
    game_close(&g);
    free(logs);
}
int main(void)
{
    // The end screens save the CSVs in the current folder: use a scratch one.
    mkdir("build", 0755);
    mkdir("build/screens_tmp", 0755);
    assert(!chdir("build/screens_tmp"));
    Screen order[SCREEN_COUNT];
    int found = 0;
    for (unsigned seed = 1; seed < 40 && !found; seed++)
    {
        int seen = play(seed, order);
        found = seen == SCREEN_COUNT;
    }
    assert(found);
    const Screen want[SCREEN_COUNT] = {SCREEN_TITLE,   SCREEN_SETUP, SCREEN_BATTLE,
                                       SCREEN_REWARDS, SCREEN_REST,  SCREEN_END};
    assert(!memcmp(order, want, sizeof want));

    setup_screen();

    // ESC on the title closes the window with nothing to save; ESC on setup goes back.
    Mage m;
    Warrior w;
    fighters(&m, &w);
    int count = 0, cap = 4;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    game_open(&g, &m, &w, &count, &logs, &cap, 'M', "sprites", SCREEN_TITLE);
    assert(!g.staged);
    game_key(&g, KEY_ENTER);
    assert(g.screen == SCREEN_SETUP);
    game_key(&g, KEY_ESC);
    assert(g.screen == SCREEN_TITLE && !g.done);
    game_key(&g, KEY_ESC);
    assert(g.done && g.aborted && !count);
    game_close(&g);

    // An offer hands the screen to rewards, the rest stop to its screen, and
    // both give it back to the battle once taken.
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    assert(g.screen == SCREEN_BATTLE && g.staged);
    g.skills = 1;
    g.offers[0] = MOVE_FROST_SHARD;
    g.rest = 1;
    game_tick(&g);
    assert(g.screen == SCREEN_REWARDS);
    game_key(&g, '0');
    assert(g.screen == SCREEN_REST);
    game_key(&g, 'p'); // the pause menu opens over the rest stop too
    assert(g.paused && g.screen == SCREEN_REST);
    game_key(&g, '3'); // End battle: back to the battle for the banner
    assert(g.screen == SCREEN_BATTLE && g.ending == END_BANNER);
    game_close(&g);

    // Rewards (plan 4.3): a round that levels the player up shows the
    // level-up first (number keys wait), then the offers, then the battle.
    fighters(&m, &w);
    m.spellPower = 150; // 150 damage = 150 XP: level 2
    count = 0;
    srand(3);
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    game_key(&g, '1');
    assert(count == 1 && game_busy(&g) && g.screen == SCREEN_BATTLE);
    assert(g.levelup == m.level - 1 && g.level_to == m.level && m.level >= 2);
    game_key(&g, ' '); // skip the playback
    game_tick(&g);
    assert(g.screen == SCREEN_REWARDS);
    int known = m.moveCount, skills = g.skills;
    game_key(&g, '1');
    assert(g.levelup && m.moveCount == known && g.skills == skills);
    game_key(&g, 'p');
    assert(g.paused);
    game_key(&g, KEY_ESC);
    assert(!g.paused && g.levelup);
    game_key(&g, KEY_ENTER);
    assert(!g.levelup);
    while (g.skills || g.items)
    {
        assert(g.screen == SCREEN_REWARDS);
        game_key(&g, '0');
    }
    assert(g.screen == SCREEN_BATTLE || g.screen == SCREEN_REST);
    assert(m.moveCount == known && count == 1);
    game_close(&g);
    free(logs);
    printf("test_screens: all passed\n");
    return 0;
}
