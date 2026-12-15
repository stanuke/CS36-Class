#include "events.h"
#include "popups.h"
#include "screen_battle.h"
#include <stdio.h>
#include <stdlib.h>
#include "layout.h"
#include <string.h>
#include <ctype.h>

#include "combat.h"
#include "gfx.h"
#include "present_sdl.h"
#include "scene.h"
#include "skills.h"
#include "gear.h"
#include "rest.h"
#include "turn.h"
#include "xp.h"
#include "profile.h"

// One round in the window: the player's side uses playerMove (picked with
// a number key), the other side the AI's move. Same order as the terminal
// game: nuke roll, then mage, then warrior if still standing.
// After the round the AI learns its skill right away; the player's offers
// go to offers[] / *offerCount for the window to show (issue #32).
// Returns 1 if the nuke dropped.
// A move id for play_moves that means "let the AI pick, when it's that side's turn".
#define AI_PICKS (-2)
// The shared part of a round: nuke roll, mage, then warrior if still
// standing, end of round and XP. Returns -1 if the nuke dropped, 0 if the
// log couldn't grow, 1 if the round was played.
static int play_moves(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                      int mageMove, int warriorMove)
{
    events_emit((BattleEvent){EV_ROUND, 0, 0, *roundNum + 1, NO_MOVE});
    if (randomRoll() < NUKE_CHANCE)
    {
        printf("\n*** A nuke drops on the arena. Nobody walks away. ***\n");
        nuke(m, w);
        return -1;
    }
    if (*roundNum >= *capacity)
    {
        BattleRound *bigger = growLogs(*logs, capacity);
        if (bigger == NULL)
        {
            return 0;
        }
        *logs = bigger;
    }

    BattleRound *r = &(*logs)[*roundNum];
    r->round = *roundNum + 1;
    printf("\n--- Round %d ---\n", r->round);

    r->mageDamage = mageTurn(m, w, mageMove == AI_PICKS ? aiMoveFor(CLASS_MAGE, m, w) : mageMove);
    if (!dead(w->wHealth))
    {
        // The AI warrior picks after the mage's move, like the terminal game
        r->warriorDamage =
            warriorTurn(m, w, warriorMove == AI_PICKS ? aiMoveFor(CLASS_WARRIOR, m, w) : warriorMove);
    }
    endRound(m, w, r);
    awardRoundXp(m, w, r);
    displayStats(m, w);
    printXpBars(m, w);
    (*roundNum)++;
    return 1;
}
int step_one_round(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                   char playerSide, int playerMove, int offers[MAX_OFFERS], int *offerCount,
                   int gearOffers[MAX_GEAR_OFFERS], int *gearOfferCount, int *restPending)
{
    int played = play_moves(m, w, roundNum, logs, capacity,
                            playerSide == CLASS_MAGE ? playerMove : AI_PICKS,
                            playerSide == CLASS_WARRIOR ? playerMove : AI_PICKS);
    if (played <= 0)
    {
        return played < 0;
    }

    // Same order as the terminal game: mage's offers, then the warrior's
    if (!dead(m->mHealth) && !dead(w->wHealth))
    {
        const char sides[2] = {CLASS_MAGE, CLASS_WARRIOR};
        for (int i = 0; i < 2; i++)
        {
            if (sides[i] == playerSide)
            {
                *offerCount = rollSkillOffers(sides[i], m, w, offers);
            }
            else
            {
                offerSkills(sides[i], playerSide, m, w);
            }
        }
        // then gear (issue #35), same order as the terminal game
        for (int i = 0; i < 2; i++)
        {
            if (sides[i] == playerSide)
            {
                *gearOfferCount = rollGearFor(sides[i], m, w, gearOffers);
            }
            else
            {
                offerGear(sides[i], playerSide, m, w);
            }
        }
    }

    // Rest stop (issue #34): mage first, then warrior, like restStop(). The
    // AI stops now until the player's turn; that waits for keys 1/2, and an
    // AI warrior after a player mage waits with it (*restPending 2), so the
    // side battles roll in the terminal's order (plan 4.4).
    if (isRestStop(*roundNum) && !dead(m->mHealth) && !dead(w->wHealth))
    {
        printf("\n~~~ Round %d: rest stop ~~~\n", *roundNum);
        const char sides[2] = {CLASS_MAGE, CLASS_WARRIOR};
        for (int i = 0; i < 2; i++)
        {
            if (sides[i] == playerSide)
            {
                *restPending = i == 0 ? 2 : 1;
                break;
            }
            doRestStop(sides[i], chooseRest(sides[i], playerSide, m, w), m, w);
        }
    }
    return 0;
}

int step_hotseat_round(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                       int mageMove, int warriorMove, Seat seats[2], int *restQueue)
{
    int played = play_moves(m, w, roundNum, logs, capacity, mageMove, warriorMove);
    if (played <= 0)
    {
        return played < 0;
    }
    const char sides[2] = {CLASS_MAGE, CLASS_WARRIOR};
    if (!dead(m->mHealth) && !dead(w->wHealth))
    {
        // Rolled in the terminal's order: both skills, then both gear
        for (int i = 0; i < 2; i++)
            seats[i].skills = rollSkillOffers(sides[i], m, w, seats[i].offers);
        for (int i = 0; i < 2; i++)
            seats[i].items = rollGearFor(sides[i], m, w, seats[i].gear);
    }
    if (isRestStop(*roundNum) && !dead(m->mHealth) && !dead(w->wHealth))
    {
        printf("\n~~~ Round %d: rest stop ~~~\n", *roundNum);
        *restQueue = 2;
    }
    return 0;
}

// The player's move this frame comes from a number key: not while stunned
// or when nothing is affordable (then SPACE plays the round).
int player_can_pick(const Mage *m, const Warrior *w, char playerSide)
{
    return playerSide != 0 && !statusOf(playerSide, m, w)->stunned &&
           aiMoveFor(playerSide, m, w) != NO_MOVE;
}

void game_init(Game *g, Mage *m, Warrior *w, int *count, BattleRound **logs, int *capacity,
               char side, const char *root)
{
    game_open(g, m, w, count, logs, capacity, side, root, SCREEN_BATTLE);
}
void game_open(Game *g, Mage *m, Warrior *w, int *count, BattleRound **logs, int *capacity,
               char side, const char *root, Screen first)
{
    *g = (Game){.m = m,
                .w = w,
                .count = count,
                .rounds = logs,
                .capacity = capacity,
                .speed = 1};
    game_set_side(g, side);
    snprintf(g->root, sizeof g->root, "%s", root);
    snprintf(g->profiles, sizeof g->profiles, "%s", PROFILES_FILE);
    setup_defaults(&g->setup);
    fx_seed(&g->fx, 0x5EED0000u);
    events_set_sink(&g->events);
    game_goto(g, first);
}
void game_set_side(Game *g, char side)
{
    g->hotseat = side == SIDE_BOTH;
    g->side = g->hotseat ? CLASS_MAGE : side;
}
void hotseat_next(Game *g)
{
    if (!g->hotseat || g->holding || g->skills || g->items || g->levelup || g->rest ||
        g->rest_scene || g->ending)
        return;
    for (int i = 0; i < 2; i++)
    {
        Seat *s = &g->seats[i];
        if (s->skills || s->items || s->levelup)
        {
            g->side = i ? CLASS_WARRIOR : CLASS_MAGE;
            memcpy(g->offers, s->offers, sizeof g->offers);
            memcpy(g->gear, s->gear, sizeof g->gear);
            g->skills = s->skills;
            g->items = s->items;
            g->levelup = s->levelup;
            g->level_to = s->level_to;
            *s = (Seat){0};
            g->cursor = 0;
            return;
        }
    }
    if (g->rest_queue)
    {
        g->side = g->rest_queue == 2 ? CLASS_MAGE : CLASS_WARRIOR;
        g->rest_queue--;
        g->rest = 1;
        g->cursor = 0;
        return;
    }
    g->side = CLASS_MAGE; // a new round: the mage picks first
}
void game_goto(Game *g, Screen screen)
{
    g->screen = screen;
    g->cursor = 0;
    for (int i = 0; i < 2 && screen <= SCREEN_SETUP; i++)
        if (!g->portrait[i])
            g->portrait[i] = sprite2b_load_class(g->root, i ? "warrior" : "mage", "idle");
    if (screen >= SCREEN_BATTLE && !g->staged)
    {
        stage_init(&g->stage, g->root, g->m, g->w);
        g->staged = 1;
        // Where the XP bars start on the end screen (plan 4.5).
        g->start_level[0] = g->m->level;
        g->start_level[1] = g->w->level;
        g->start_xp[0] = g->m->exp_point;
        g->start_xp[1] = g->w->exp_point;
    }
    if (screen == SCREEN_END)
        end_begin(g);
}
void game_close(Game *g)
{
    if (g->staged)
        stage_close(&g->stage);
    g->staged = 0;
    for (int i = 0; i < 2; i++)
    {
        sprite2b_destroy(g->portrait[i]);
        g->portrait[i] = NULL;
    }
    log_free(&g->log);
    events_free(&g->events);
}
int game_busy(const Game *g) { return timeline_busy(&g->seq); }
// Crits, the nuke and the two quake moves shake the arena; power in pixels.
static void start_shake(Game *g, const BattleEvent *e)
{
    int power = e->type == EV_NUKE                    ? 8
                : e->moveId == MOVE_TITAN_FALL        ? 6
                : e->moveId == MOVE_EARTHSHAKER       ? 4
                : e->type == EV_CRIT                  ? 3
                                                      : 0;
    if (!power || (e->type != EV_NUKE && e->type != EV_HIT && e->type != EV_CRIT))
        return;
    g->shake_start = g->tick;
    g->shake_len = e->type == EV_NUKE ? 40 : 18;
    g->shake_power = power;
}
void game_shake(const Game *g, int *dx, int *dy)
{
    static const int jx[8] = {3, -2, 1, -3, 2, -1, 3, -2}, jy[8] = {-1, 2, -2, 1, -1, 2, 1, -2};
    int e = g->tick - g->shake_start;
    *dx = *dy = 0;
    if (options.reduce_motion || e < 0 || e >= g->shake_len)
        return;
    // The same jitter every time, dying down over the shake.
    int amp = g->shake_power * (g->shake_len - e) / g->shake_len;
    *dx = jx[e / 2 % 8] * amp / 3;
    *dy = jy[e / 2 % 8] * amp / 3;
}
void game_status(const Game *g, int fighter, int *burning, int *stunned)
{
    if (game_busy(g))
    {
        *burning = g->burning[fighter];
        *stunned = g->stunned[fighter];
        return;
    }
    const Status *s = statusOf(fighter ? 'W' : 'M', g->m, g->w);
    *burning = s->burnTurns > 0;
    *stunned = s->stunned != 0;
}
// A status cue changes what the playback shows: on fire, dazed, or not any more.
static void status_cue(Game *g, const Cue *c)
{
    if (c->kind != CUE_STATUS)
        return;
    if (c->ev.type == EV_BURN_APPLIED)
        g->burning[stage_slot(c->ev.target)] = 1;
    else if (c->ev.type == EV_STUNNED)
        g->stunned[stage_slot(c->ev.target)] = 1;
    else if (c->ev.type == EV_STUN_SKIP)
        g->stunned[stage_slot(c->ev.actor)] = 0;
}
// Middle of fighter 0 (mage) or 1 (warrior) on screen, where effects land.
static void chest(const Game *g, int fighter, int *x, int *y)
{
    int size;
    stage_spot(g->side, fighter, x, y, &size);
    *y -= size / 2;
}
// Where a projectile cue's spell is right now; 0 if it is not in flight.
static int projectile_at(const Game *g, const Cue *c, int *x, int *y)
{
    int e = g->seq.clock - c->start, x0, y0, x1, y1;
    if (c->kind != CUE_PROJECTILE || e < 0 || e >= c->length)
        return 0;
    chest(g, stage_slot(c->ev.actor), &x0, &y0);
    chest(g, stage_slot(c->ev.target), &x1, &y1);
    fx_path(x0, y0, x1, y1, e, c->length, x, y);
    return 1;
}
// The particle burst a cue starts (plan 2.6): impacts, crits, misses, heals.
static void emit_for(Game *g, const Cue *c)
{
    const BattleEvent *e = &c->ev;
    VfxStyle style = fx_style(e->moveId);
    int x, y, feet, size;
    if (c->kind == CUE_IMPACT && e->type == EV_NUKE)
    {
        for (int i = 0; i < 2; i++)
        {
            chest(g, i, &x, &y);
            fx_emit(&g->fx, EMIT_NUKE, style, x, y, fx_count(48));
        }
        return;
    }
    int target = stage_slot(e->target), actor = stage_slot(e->actor);
    chest(g, target, &x, &y);
    if (c->kind == CUE_IMPACT && e->type == EV_BURN_TICK)
        fx_emit(&g->fx, EMIT_FLAME, VFX_FIRE, x, y, fx_count(10));
    else if (c->kind == CUE_IMPACT)
    {
        fx_emit(&g->fx, e->type == EV_CRIT ? EMIT_CRIT : EMIT_IMPACT, style, x, y,
                fx_count(e->type == EV_CRIT ? 28 : 14));
        fx_emit(&g->fx, EMIT_TRAIL, style, x, y, fx_count(10)); // the move's own colours
        if (style == VFX_EARTH)
        {
            stage_spot(g->side, target, &x, &feet, &size);
            fx_emit(&g->fx, EMIT_DUST, style, x, feet, fx_count(20));
        }
    }
    else if (c->kind == CUE_NUMBER && (e->type == EV_MISS || e->type == EV_DODGE))
        fx_emit(&g->fx, EMIT_PUFF, style, x, y, fx_count(8));
    else if (c->kind == CUE_NUMBER && (e->type == EV_LIFESTEAL || e->type == EV_REST))
    {
        chest(g, actor, &x, &y);
        fx_emit(&g->fx, EMIT_HEAL, style, x, y, fx_count(12));
    }
}
// Starts the animation of every cue the clock has reached. After a skip only
// the faints still play, so the loser ends up down.
static void fire_cues(Game *g, int skipped)
{
    const Cue *c;
    while ((c = timeline_next(&g->seq)))
    {
        if (c->kind == CUE_FAINT || (!skipped && (c->kind == CUE_ATTACK || c->kind == CUE_IMPACT)))
            stage_react(&g->stage, &c->ev, g->tick);
        if (!skipped && c->kind == CUE_IMPACT)
            start_shake(g, &c->ev);
        if (!skipped)
            emit_for(g, c);
        status_cue(g, c);
    }
}
// What the bars head for: the round's cues while it plays, then the real values.
static Meters bar_target(const Game *g, int fighter)
{
    return game_busy(g) ? timeline_meters(&g->seq, fighter) : meters(fighter ? 'W' : 'M', g->m, g->w);
}
static void skip_cues(Game *g)
{
    timeline_skip(&g->seq);
    fx_seed(&g->fx, g->fx.seed); // clear the air
    fire_cues(g, 1);
    for (int i = 0; i < 2; i++)
        g->stage.shown[i] = bar_target(g, i); // skipping lands the bars at once
}
Choice game_choice(Game *g)
{
    if (dead(g->m->mHealth) || dead(g->w->wHealth))
        return FINISHED;
    if (g->skills)
        return PICK_SKILL;
    if (g->items)
        return PICK_GEAR;
    if (g->rest)
        return PICK_REST;
    if (isStalemate(g->m, g->w))
        return FINISHED;
    return player_can_pick(g->m, g->w, g->side) ? PICK_MOVE : ADVANCE;
}
static int move_list(Game *g, int *ids)
{
    return g->side == 'M' ? knownMoves('M', g->m->moves, g->m->moveCount, ids)
                          : knownMoves('W', g->w->moves, g->w->moveCount, ids);
}
static int navigate(int cursor, int key, int count)
{
    int pages = (count + 3) / 4;
    int next = cursor;
    if (key == 'e' || key == 'q' || key == KEY_PGDN || key == KEY_PGUP)
    {
        int forward = key == 'e' || key == KEY_PGDN;
        return ((cursor / 4 + (forward ? 1 : pages - 1)) % pages) * 4;
    }
    if (key == KEY_LEFT || key == 'a')
        next--;
    if (key == KEY_RIGHT || key == 'd')
        next++;
    if (key == KEY_UP || key == 'w')
        next -= 2;
    if (key == KEY_DOWN || key == 's')
        next += 2;
    return (next + count * 2) % count;
}
static void round_step(Game *g, int move)
{
    size_t first = g->events.count;
    Meters before[2] = {meters('M', g->m, g->w), meters('W', g->m, g->w)};
    for (int i = 0; i < 2; i++)
        game_status(g, i, &g->burning[i], &g->stunned[i]);
    if (g->hotseat)
    {
        step_hotseat_round(g->m, g->w, g->count, g->rounds, g->capacity, g->held, move, g->seats,
                           &g->rest_queue);
        g->holding = 0;
    }
    else
        step_one_round(g->m, g->w, g->count, g->rounds, g->capacity, g->side, move, g->offers,
                       &g->skills, g->gear, &g->items, &g->rest);
    // The player's level-ups this round wait for the reward screen (plan 4.3);
    // with two players each side's wait in its seat until its turn.
    for (size_t i = first; i < g->events.count && g->side; i++)
    {
        const BattleEvent *e = &g->events.items[i];
        if (e->type != EV_LEVEL_UP || !isHuman(e->actor, g->hotseat ? SIDE_BOTH : g->side))
            continue;
        int *levels = g->hotseat ? &g->seats[stage_slot(e->actor)].levelup : &g->levelup;
        int *to = g->hotseat ? &g->seats[stage_slot(e->actor)].level_to : &g->level_to;
        *levels += e->amount;
        *to = e->moveId;
    }
    // The round is already decided; the timeline only shows it.
    timeline_build(&g->seq, g->events.items + first, g->events.count - first, before);
    fx_seed(&g->fx, 0x5EED0000u + (unsigned)*g->count);
    g->cursor = 0;
}
// Skill and gear offers end with a Skip card; the rest stop has two cards.
static int option_count(const Game *g, Choice choice)
{
    return choice == PICK_SKILL  ? g->skills + 1
           : choice == PICK_GEAR ? g->items + 1
           : choice == PICK_REST ? 2
                                 : 0;
}
// A move picked (or SPACE when there's no choice). With two players the
// mage's pick waits, hidden, while the warrior picks; then the round plays.
static void pick_move(Game *g, int move)
{
    if (g->hotseat && g->side == CLASS_MAGE)
    {
        g->held = move;
        g->holding = 1;
        g->side = CLASS_WARRIOR;
        g->cursor = 0;
        return;
    }
    round_step(g, move);
}
// Card index pick: an offer, the Skip card (last) or REST_CHOICE_REST/SIDE - 1.
static void take_offer(Game *g, Choice choice, int pick)
{
    if (choice == PICK_SKILL)
    {
        if (pick < g->skills)
            learnSkill(g->side, g->m, g->w, g->offers[pick]);
        g->skills = 0;
    }
    else if (choice == PICK_GEAR)
    {
        if (pick < g->items)
            wearGear(g->side, g->m, g->w, g->gear[pick]);
        g->items = 0;
    }
    else
        rest_pick(g, pick + 1); // plays the scene; clears g->rest
    g->cursor = 0;
}
static int is_up(int key) { return key == KEY_UP || key == 'w' || key == KEY_LEFT || key == 'a'; }
static int is_down(int key)
{
    return key == KEY_DOWN || key == 's' || key == KEY_RIGHT || key == 'd';
}
// The fight is over (knockout, nuke, stalemate or End battle): the banner
// plays, then the log page. The window closes after it and the terminal
// report saves results.csv and rounds.csv as before.
static void start_end(Game *g)
{
    g->paused = 0;
    g->confirm = 0;
    g->screen = SCREEN_BATTLE; // End battle from the menu over an offer or the rest stop
    g->levelup = 0;            // the end screens show the levels instead
    if (g->hotseat)
    {
        g->side = 0; // both sides are players: the end shows them like auto-battle does
        g->holding = 0;
        g->rest_queue = 0;
        g->seats[0] = g->seats[1] = (Seat){0};
    }
    g->ending = END_BANNER;
    g->end_tick = 0;
    char winner = battleWinner(g->m, g->w);
    if (winner)
        anim_play(&g->stage.anim[stage_slot(winner)], ANIM_VICTORY, g->tick);
}
// Builds the lines from every event so far and scrolls to the newest one.
static void open_log(Game *g)
{
    log_build(&g->log, &g->events, g->m, g->w);
    g->log_offset = g->log.count > LOG_ROWS ? g->log.count - LOG_ROWS : 0;
    g->log_open = 1;
    if (g->ending)
        g->ending = END_LOG;
}
static void log_key(Game *g, int key)
{
    int last = g->log.count > LOG_ROWS ? g->log.count - LOG_ROWS : 0;
    int step = key == KEY_UP || key == 'w'     ? -1
               : key == KEY_DOWN || key == 's' ? 1
               : key == KEY_PGUP               ? -LOG_ROWS
               : key == KEY_PGDN               ? LOG_ROWS
                                               : 0;
    g->log_offset += step;
    if (g->log_offset > last)
        g->log_offset = last;
    if (g->log_offset < 0)
        g->log_offset = 0;
    if (key != KEY_ENTER && key != KEY_ESC)
        return;
    if (g->ending && key == KEY_ENTER)
    {
        g->log_open = 0; // on to the end screen
        game_goto(g, SCREEN_END);
    }
    else if (g->ending)
        g->done = 1; // ESC: straight to the terminal report
    else
        g->log_open = 0; // back to the pause menu
}
int banner_level(int t)
{
    if (t < 0 || t >= BANNER_TICKS)
        return 0;
    if (t < BANNER_FADE)
        return 1 + t * 8 / BANNER_FADE;
    if (t < BANNER_FADE + BANNER_HOLD)
        return 8;
    return (BANNER_TICKS - t) * 8 / BANNER_FADE;
}
const char *game_outcome(const Game *g, char *buf, size_t size, int *color)
{
    char winner = battleWinner(g->m, g->w);
    *color = SLATE;
    if (!winner && !dead(g->m->mHealth) && isStalemate(g->m, g->w))
        snprintf(buf, size, "STALEMATE");
    else if (!winner)
        snprintf(buf, size, "DRAW");
    else if (g->side == 0)
    {
        snprintf(buf, size, "%s WINS", winner == 'M' ? g->m->mName : g->w->wName);
        for (char *c = buf; *c; c++)
            *c = (char)toupper((unsigned char)*c);
        *color = winner == 'M' ? ROYAL : RED;
    }
    else
    {
        snprintf(buf, size, winner == g->side ? "YOU WON" : "YOU LOST");
        *color = winner == g->side ? GOLD : CRIMSON;
    }
    return buf;
}
// While the menu is open every key stops here, so a number never plays a card.
static void pause_key(Game *g, int key)
{
    if (g->confirm)
    {
        if (is_up(key) || is_down(key))
            g->yes = !g->yes;
        if (key == '1' || (key == KEY_ENTER && g->yes))
        {
            g->quit = 1; // saved like End battle, but no banner or log
            g->paused = 0;
            g->done = 1;
        }
        else if (key == '2' || key == KEY_ESC || key == KEY_ENTER)
            g->confirm = 0;
        return;
    }
    if (key == KEY_ESC || key == 'p')
    {
        g->paused = 0;
        return;
    }
    if (is_up(key))
        g->menu = (g->menu + MENU_COUNT - 1) % MENU_COUNT;
    if (is_down(key))
        g->menu = (g->menu + 1) % MENU_COUNT;
    int pick = key == KEY_ENTER ? g->menu : key >= '1' && key <= '0' + MENU_COUNT ? key - '1' : -1;
    if (pick >= 0)
        g->menu = pick; // coming back from the log or the confirm lands on the same row
    if (pick == MENU_RESUME)
        g->paused = 0;
    else if (pick == MENU_LOG)
        open_log(g);
    else if (pick == MENU_END)
        start_end(g);
    else if (pick == MENU_QUIT)
    {
        g->confirm = 1;
        g->yes = 0;
    }
}
static void open_pause(Game *g)
{
    g->paused = 1;
    g->menu = MENU_RESUME;
    g->confirm = 0;
}
void battle_key(Game *g, int key)
{
    Choice choice = game_choice(g);
    if (g->log_open)
    {
        log_key(g, key);
        return;
    }
    if (g->ending)
    {
        if (key == KEY_ENTER || key == ' ')
            open_log(g); // skip the banner
        return;
    }
    if (g->paused)
    {
        pause_key(g, key);
        return;
    }
    if (game_busy(g))
    {
        // Input waits for the round to play out: SPACE/ENTER skip it, F
        // switches 1x/2x, and the pause menu still opens.
        if (key == ' ' || key == KEY_ENTER)
            skip_cues(g);
        else if (key == 'f')
            g->speed = g->speed == 1 ? 2 : 1;
        else if ((key == KEY_ESC || key == 'p') && choice != FINISHED)
            open_pause(g);
        return;
    }
    if (choice == FINISHED)
    {
        start_end(g);
        return;
    }
    if (key == 'f')
    {
        g->speed = g->speed == 1 ? 2 : 1;
        return;
    }
    if (key == KEY_ESC || key == 'p')
    {
        open_pause(g);
        return;
    }
    int pick = key == KEY_ENTER ? g->cursor : key >= '1' && key <= '9' ? key - '1' : -1;
    if (choice == PICK_MOVE)
    {
        int ids[MAX_KNOWN_MOVES], n = move_list(g, ids);
        g->cursor = navigate(g->cursor, key, n);
        if (pick >= 0 && pick < n && getMove(ids[pick])->cost <= resourceOf(g->side, g->m, g->w))
            pick_move(g, ids[pick]);
    }
    else if (choice == ADVANCE && (key == ' ' || key == KEY_ENTER))
        pick_move(g, NO_MOVE);
    else if (choice == PICK_SKILL || choice == PICK_GEAR || choice == PICK_REST)
    {
        // Number keys name offers (1-3) and 0 skips, as in v5.4.0; ENTER takes the card under
        // the cursor, which may be the Skip card.
        int n = option_count(g, choice), offers = choice == PICK_REST ? n : n - 1;
        if (key != 'q' && key != 'e' && key != KEY_PGUP && key != KEY_PGDN)
            g->cursor = navigate(g->cursor, key, n);
        if (key != KEY_ENTER && pick >= offers)
            pick = -1;
        if (key == '0' && choice != PICK_REST)
            pick = n - 1;
        if (pick >= 0 && pick < n)
            take_offer(g, choice, pick);
    }
}
// Animations run off tick, so holding it still freezes the scene under the menu.
void battle_tick(Game *g)
{
    if (g->paused || g->log_open)
        return;
    g->tick++;
    for (int step = 0; step < (game_busy(g) ? g->speed : 1); step++)
    {
        for (int i = 0; i < 2; i++)
            meters_step(&g->stage.shown[i], bar_target(g, i), &g->stage.hold[i]);
        fx_step(&g->fx);
        for (int i = 0; i < 2; i++)
        {
            int burning, stunned, x, y;
            game_status(g, i, &burning, &stunned);
            if (burning && g->tick % 6 == 0 && g->stage.anim[i].state != ANIM_FAINT)
            {
                chest(g, i, &x, &y);
                fx_emit(&g->fx, EMIT_FLAME, VFX_FIRE, x, y + 10, 1); // embers
            }
        }
        // Spells leave a trail in their colours.
        for (int i = g->seq.fired - 1; i >= 0 && game_busy(g); i--)
        {
            const Cue *c = &g->seq.cues[i];
            int x, y;
            if (projectile_at(g, c, &x, &y))
                fx_emit(&g->fx, EMIT_TRAIL, fx_style(c->ev.moveId), x, y, fx_count(2));
        }
    }
    if (game_busy(g))
    {
        timeline_advance(&g->seq, g->speed);
        fire_cues(g, 0);
    }
    else if (!g->ending && game_choice(g) == FINISHED)
        start_end(g);
    else if (g->ending == END_BANNER && ++g->end_tick >= BANNER_TICKS)
        open_log(g);
}

// Left half of the bottom panel: what the highlighted card does.
static void details(Framebuffer *fb, const char *title, const char *line1, const char *line2,
                    const char *footer)
{
    ui_window(fb, 6, CARD_Y, 248, 88, NORMAL);
    ui_text(fb, TITLE, 16, 276, title, NAVY, 0);
    ui_text(fb, BODY, 16, 295, line1, INK, 0);
    ui_text(fb, BODY, 16, 310, line2, SLATE, 0);
    ui_text(fb, BODY, 16, 333, footer, DARK_GOLD, 0);
}
// One card in the 2x2 grid: slot 0-3, label "1 Fireball", a small sub line,
// an icon on the right and up to 10 power pips.
static void card(Framebuffer *fb, int slot, const char *label, const char *sub, int rarity,
                 IconId icon, int pips, Style style, int tick)
{
    int x = CARD_X + (slot % 2) * (CARD_W + 6), y = CARD_Y + (slot / 2) * (CARD_H + 5);
    int locked = style == DISABLED;
    ui_card(fb, x, y, CARD_W, CARD_H, rarity, style);
    if (style == HIGHLIGHT)
        ui_cursor(fb, x + 12, y + 20, tick);
    ui_text(fb, BODY, x + 22, y + 9, label, locked ? SLATE : INK, 0);
    ui_icon(fb, locked ? LOCK : icon, x + 154, y + 11);
    ui_text(fb, SMALL, x + 22, y + 23, sub, SLATE, 0);
    for (int p = 0; p < pips && p < 10; p++)
        gfx_fill_rect(fb, x + 68 + p * 7, y + 25, 5, 4, palette[locked ? STEEL : DARK_GOLD]);
}
#define STR_(x) #x
#define STR(x) STR_(x)
// Built from the moves.h constants so the text follows any balance change
static const char *const effect_lines[] = {
    "Direct damage.", "Burns for " STR(BURN_TURNS) " rounds.", "Stuns for one turn.",
    "Heals " STR(LIFESTEAL_PCT) "% of damage dealt."};
static const IconId effect_icons[] = {NONE, BURN, STUN, DRAIN};
static int power_pips(const Move *mv) { return (mv->powerPct + 39) / 40; }
const char *move_effect_line(int effect) { return effect_lines[effect]; }
IconId move_effect_icon(int effect) { return effect_icons[effect]; }
int move_power_pips(const Move *mv) { return power_pips(mv); }
static void move_summary(const Game *g, const Move *mv, char *buf, size_t size)
{
    snprintf(buf, size, "%s   %d %s   PWR %d%%", rarityName(mv->rarity), mv->cost,
             g->side == 'M' ? "MP" : "ST", mv->powerPct);
}
static void move_cards(Game *g, Framebuffer *fb)
{
    int ids[MAX_KNOWN_MOVES], n = move_list(g, ids), page = g->cursor / 4;
    char buf[128], label[64], sub[32];
    const Move *mv = getMove(ids[g->cursor]);
    move_summary(g, mv, buf, sizeof buf);
    if (g->hotseat) // two players: say whose turn it is at the keyboard
        snprintf(label, sizeof label, "%.10s's turn   Q/E page %d/%d", g->side == 'M' ? g->m->mName : g->w->wName,
                 page + 1, (n + 3) / 4);
    else
        snprintf(label, sizeof label, "Q/E page %d/%d   Enter to play", page + 1, (n + 3) / 4);
    details(fb, mv->name, buf, effect_lines[mv->effect], label);
    for (int j = 0; j < 4 && 4 * page + j < n; j++)
    {
        int i = 4 * page + j;
        mv = getMove(ids[i]);
        int locked = mv->cost > resourceOf(g->side, g->m, g->w);
        snprintf(label, sizeof label, "%d %s", i + 1, mv->name);
        snprintf(sub, sizeof sub, "%d %s", mv->cost, g->side == 'M' ? "MP" : "ST");
        card(fb, j, label, sub, mv->rarity, effect_icons[mv->effect], power_pips(mv),
             locked ? DISABLED : i == g->cursor ? HIGHLIGHT : NORMAL, g->tick);
    }
}
static Style offer_style(const Game *g, int i) { return i == g->cursor ? HIGHLIGHT : NORMAL; }
static void skip_card(Game *g, Framebuffer *fb, int slot, const char *footer)
{
    card(fb, slot, "0 Skip", "Keep what you have", RARITY_COMMON, NONE, 0, offer_style(g, slot),
         g->tick);
    if (g->cursor == slot)
        details(fb, "Skip", "Take nothing this time.", "You can choose again later.", footer);
}
static void skill_cards(Game *g, Framebuffer *fb)
{
    char buf[128], label[64], sub[32], footer[48];
    snprintf(footer, sizeof footer, "New skill: 1-%d or 0 to skip", g->skills);
    for (int i = 0; i < g->skills; i++)
    {
        const Move *mv = getMove(g->offers[i]);
        snprintf(label, sizeof label, "%d %s", i + 1, mv->name);
        snprintf(sub, sizeof sub, "%d %s", mv->cost, g->side == 'M' ? "MP" : "ST");
        card(fb, i, label, sub, mv->rarity, effect_icons[mv->effect], power_pips(mv),
             offer_style(g, i), g->tick);
        if (i == g->cursor)
        {
            move_summary(g, mv, buf, sizeof buf);
            details(fb, mv->name, buf, effect_lines[mv->effect], footer);
        }
    }
    skip_card(g, fb, g->skills, footer);
}
IconId slot_icon(GearSlot slot)
{
    return slot == SLOT_WEAPON ? WEAPON : slot == SLOT_ARMOR ? ARMOR : TRINKET;
}
static void gear_cards(Game *g, Framebuffer *fb)
{
    char bonus[48], line[96], now[96], label[64], footer[48];
    const int *equipped = g->side == 'M' ? g->m->gear : g->w->gear;
    snprintf(footer, sizeof footer, "New gear: 1-%d or 0 to skip", g->items);
    for (int i = 0; i < g->items; i++)
    {
        const Gear *it = getGear(g->gear[i]);
        describeGear(it, bonus, sizeof bonus);
        snprintf(label, sizeof label, "%d %s", i + 1, it->name);
        card(fb, i, label, bonus, it->rarity, slot_icon(it->slot), 0, offer_style(g, i), g->tick);
        if (i == g->cursor)
        {
            snprintf(line, sizeof line, "%s %s   %s", rarityName(it->rarity), slotName(it->slot),
                     bonus);
            snprintf(now, sizeof now, "Now wearing: %s", gearNameOrDash(equipped[it->slot]));
            details(fb, it->name, line, now, footer);
        }
    }
    skip_card(g, fb, g->items, footer);
}
void battle_rest_cards(Game *g, Framebuffer *fb)
{
    int mage = g->side == 'M';
    int hp = mage ? g->m->mHealth : g->w->wHealth, max = mage ? g->m->maxHealth : g->w->maxHealth;
    int level = mage ? g->m->level : g->w->level;
    Monster mon = monsterForLevel(level);
    char heal[48], foe[48], line[96], footer[] = "Rest stop: 1 rest  2 fight";
    snprintf(heal, sizeof heal, "+%d HP", restHeal(hp, max) - hp);
    snprintf(foe, sizeof foe, "Lv %d %s", mon.level, mon.name);
    card(fb, 0, "1 Rest", heal, RARITY_UNCOMMON, HP, 0, offer_style(g, 0), g->tick);
    card(fb, 1, "2 Side battle", foe, RARITY_RARE, STAR, 0, offer_style(g, 1), g->tick);
    if (g->cursor == 0)
    {
        snprintf(line, sizeof line, "%s and refill %s.", heal, mage ? "mana" : "stamina");
        details(fb, "Rest", line, "A quiet round by the fire.", footer);
    }
    else
    {
        snprintf(line, sizeof line, "%s  %d HP", foe, mon.health);
        snprintf(heal, sizeof heal, "Win %d XP. Retreat below %d%%.", sideBattleXp(level),
                 RETREAT_PCT);
        details(fb, "Side battle", line, heal, footer);
    }
}
// Centred 240x120 window over the dithered scene (plan 3.1).
void battle_pause_draw(Game *g, Framebuffer *fb)
{
    static const char *const rows[MENU_COUNT] = {"Resume", "Battle log", "End battle",
                                                 "Quit game"};
    char buf[32];
    ui_dim(fb, 4);
    ui_window(fb, PAUSE_X, PAUSE_Y, PAUSE_W, PAUSE_H, PAUSE);
    ui_text(fb, TITLE, PAUSE_X + PAUSE_W / 2, PAUSE_Y + 8, g->confirm ? "QUIT?" : "PAUSED", NAVY,
            CENTER);
    if (g->confirm)
    {
        ui_text(fb, BODY, PAUSE_X + PAUSE_W / 2, PAUSE_Y + 34, "The fight is saved first.",
                SLATE, CENTER);
        for (int i = 0; i < 2; i++)
        {
            int x = PAUSE_X + 64 + i * 80, y = PAUSE_Y + 60;
            ui_text(fb, BODY, x, y, i ? "2  No" : "1  Yes", INK, 0);
            if ((i == 0) == (g->yes != 0))
                ui_cursor(fb, x - 10, y + 4, 0);
        }
    }
    else
        for (int i = 0; i < MENU_COUNT; i++)
        {
            int y = PAUSE_Y + 28 + i * 16;
            snprintf(buf, sizeof buf, "%d  %s", i + 1, rows[i]);
            ui_text(fb, BODY, PAUSE_X + 30, y, buf, INK, 0);
            if (i == g->menu)
                ui_cursor(fb, PAUSE_X + 22, y + 4, 0);
        }
    ui_text(fb, SMALL, PAUSE_X + 30, PAUSE_Y + PAUSE_H - 16, "ESC: back", SLATE, 0);
}
// "YOU LOST - 9 rounds - dealt 212 - taken 240 - +140 XP"; mid-fight it says so.
static void log_summary(const Game *g, char *buf, size_t size)
{
    int mage = 0, warrior = 0, xp = 0;
    for (int i = 0; i < *g->count; i++)
    {
        mage += (*g->rounds)[i].mageDamage;
        warrior += (*g->rounds)[i].warriorDamage;
    }
    for (size_t i = 0; i < g->events.count; i++)
        if (g->events.items[i].type == EV_XP && g->events.items[i].actor == g->side)
            xp += g->events.items[i].amount;
    char head[48];
    int color;
    if (g->ending)
        game_outcome(g, head, sizeof head, &color);
    else
        snprintf(head, sizeof head, "SO FAR");
    if (g->side == 0)
        snprintf(buf, size, "%s - %d round%s - %s dealt %d - %s dealt %d", head, *g->count,
                 *g->count == 1 ? "" : "s", g->m->mName, mage, g->w->wName, warrior);
    else
        snprintf(buf, size, "%s - %d round%s - dealt %d - taken %d - +%d XP", head, *g->count,
                 *g->count == 1 ? "" : "s", g->side == 'M' ? mage : warrior,
                 g->side == 'M' ? warrior : mage, xp);
}
// The whole window: header, the scrolling event lines, summary and keys (plan 3.2).
void battle_log_draw(Game *g, Framebuffer *fb)
{
    char buf[160];
    fb_clear(fb, palette[NAVY]);
    ui_window(fb, 8, 6, CANVAS_W - 16, CANVAS_H - 12, NORMAL);
    ui_text(fb, TITLE, CANVAS_W / 2, 14, "BATTLE LOG", NAVY, CENTER);
    snprintf(buf, sizeof buf, "%s (Mage Lv%d)  vs  %s (Warrior Lv%d)", g->m->mName,
             g->m->level ? g->m->level : 1, g->w->wName, g->w->level ? g->w->level : 1);
    ui_text(fb, BODY, 24, 34, buf, INK, 0);
    ui_text(fb, BODY, 616 - ui_width(BODY, "Colosseum"), 34, "Colosseum", SLATE, 0);
    gfx_fill_rect(fb, 20, 48, CANVAS_W - 40, 2, palette[PARCHMENT]);
    if (g->log.count)
        ui_scroll_text(fb, g->log.lines, g->log.count, g->log_offset);
    else
        ui_text(fb, BODY, 24, LOG_TOP, "No events yet.", SLATE, 0);
    gfx_fill_rect(fb, 20, LOG_TOP + LOG_ROWS * LOG_STEP + 2, CANVAS_W - 40, 2,
                  palette[PARCHMENT]);
    log_summary(g, buf, sizeof buf);
    ui_text(fb, BODY, 24, 318, buf, NAVY, 0);
    ui_text(fb, SMALL, 24, 336,
            g->ending ? "Up/Down scroll   PgUp/PgDn page   ENTER continue   ESC quit"
                      : "Up/Down scroll   PgUp/PgDn page   ENTER or ESC: back to the menu",
            SLATE, 0);
}
// Flames while burning, stars while stunned, motes while a drain heals (plan 2.7).
static void overlays(Game *g, Framebuffer *fb)
{
    for (int i = 0; i < 2; i++)
    {
        int burning, stunned, x, feet, size;
        game_status(g, i, &burning, &stunned);
        if (g->stage.anim[i].state == ANIM_FAINT)
            continue;
        stage_spot(g->side, i, &x, &feet, &size);
        if (burning)
            fx_burning(fb, x, feet, size, g->tick);
        if (stunned)
            fx_stunned(fb, x, feet, size, g->tick);
    }
    for (int i = 0; i < g->seq.fired && game_busy(g); i++)
    {
        const Cue *c = &g->seq.cues[i];
        int e = g->seq.clock - c->start, x0, y0, x1, y1;
        if (c->kind != CUE_STATUS || c->ev.type != EV_LIFESTEAL || e >= c->length)
            continue;
        // ev.target is the healer itself; the motes come from the other fighter.
        int healer = stage_slot(c->ev.actor);
        chest(g, !healer, &x0, &y0);
        chest(g, healer, &x1, &y1);
        fx_motes(fb, x0, y0, x1, y1, e);
    }
}
// While a round plays out: its newest three lines, newest at the bottom.
static void messages(Game *g, Framebuffer *fb)
{
    ui_window(fb, 6, CARD_Y, 628, 88, NORMAL);
    for (int back = 0; back < 3; back++)
    {
        const BattleEvent *e = timeline_message(&g->seq, back);
        LogLine line;
        if (e && log_line_for_event(e, g->m, g->w, &line))
            ui_text(fb, line.font, 20, 318 - back * 20, line.text, line.color, 0);
    }
    const char *hint = g->speed == 2 ? "SPACE skip   F speed 2x" : "SPACE skip   F speed 1x";
    ui_text(fb, SMALL, 618 - ui_width(SMALL, hint), 338, hint, SLATE, 0);
}
void battle_draw(Game *g, Framebuffer *fb)
{
    if (g->log_open)
    {
        battle_log_draw(g, fb);
        return;
    }
    int dx, dy;
    game_shake(g, &dx, &dy);
    stage_draw(fb, &g->stage, g->m, g->w, g->side, g->tick, dx, dy);
    overlays(g, fb);
    fx_draw(fb, &g->fx);
    for (int i = 0; i < g->seq.fired && game_busy(g); i++)
    {
        int x, y;
        if (projectile_at(g, &g->seq.cues[i], &x, &y))
            fx_projectile(fb, fx_style(g->seq.cues[i].ev.moveId), x, y, g->seq.clock);
    }
    if (game_busy(g))
        popups_draw(fb, &g->seq, g->side);
    stage_shake(fb, dx, dy);
    gfx_fill_rect(fb, 0, MESSAGE_Y, CANVAS_W, CANVAS_H - MESSAGE_Y, palette[NAVY]);
    Choice choice = game_choice(g);
    if (game_busy(g))
        messages(g, fb);
    else if (choice == PICK_MOVE)
        move_cards(g, fb);
    else if (choice == PICK_SKILL)
        skill_cards(g, fb);
    else if (choice == PICK_GEAR)
        gear_cards(g, fb);
    else if (choice == PICK_REST)
        battle_rest_cards(g, fb);
    else
    {
        char line[64] = "SPACE  Next round";
        if (g->hotseat && choice == ADVANCE) // this side is stunned or out of mana/stamina
            snprintf(line, sizeof line, "SPACE  %s can't move this round",
                     g->side == 'M' ? g->m->mName : g->w->wName);
        ui_window(fb, 6, CARD_Y, 628, 88, NORMAL);
        ui_text(fb, BODY, 24, 298, choice == FINISHED ? "Battle over." : line, INK, 0);
    }
    if (g->paused)
        battle_pause_draw(g, fb);
    if (g->ending == END_BANNER)
    {
        char text[64];
        int color, level = banner_level(g->end_tick);
        game_outcome(g, text, sizeof text, &color);
        ui_dim(fb, level / 2);
        ui_banner(fb, BANNER_Y, BANNER_H, color, text, level);
    }
}
