#include "screen_battle.h"
#include "sequencer.h"
#include "turn.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int step_one_round(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                   char playerSide, int playerMove, int offers[MAX_OFFERS], int *offerCount,
                   int gearOffers[MAX_GEAR_OFFERS], int *gearOfferCount, int *restPending);

static void fighters(Mage *m, Warrior *w)
{
    *m = (Mage){.mName = "Merlin", .mHealth = 100, .maxHealth = 100, .mMana = 60, .maxMana = 60,
                .spellPower = 20, .accuracy = 1};
    *w = (Warrior){.wName = "Conan", .wHealth = 100, .maxHealth = 100, .stamina = 40,
                   .maxStamina = 40, .attack = 20, .accuracy = 1};
    giveStarterMoves(m, w);
}
static int same_fighters(const Mage *a, const Warrior *b, const Mage *c, const Warrior *d)
{
    return a->mHealth == c->mHealth && a->mMana == c->mMana && a->exp_point == c->exp_point &&
           a->level == c->level && a->moveCount == c->moveCount &&
           !memcmp(&a->status, &c->status, sizeof a->status) && b->wHealth == d->wHealth &&
           b->stamina == d->stamina && b->exp_point == d->exp_point && b->level == d->level &&
           b->moveCount == d->moveCount && !memcmp(&b->status, &d->status, sizeof b->status);
}
// Field by field: struct padding is not guaranteed to match.
static int same_event(const BattleEvent *a, const BattleEvent *b)
{
    return a->type == b->type && a->actor == b->actor && a->target == b->target &&
           a->amount == b->amount && a->moveId == b->moveId;
}
static int same_timeline(const Timeline *a, const Timeline *b)
{
    if (a->count != b->count || a->length != b->length || a->clock != b->clock)
        return 0;
    for (int i = 0; i < 2; i++)
        if (a->from[i].hp != b->from[i].hp || a->from[i].resource != b->from[i].resource)
            return 0;
    for (int i = 0; i < a->count; i++)
        if (a->cues[i].kind != b->cues[i].kind || a->cues[i].start != b->cues[i].start ||
            a->cues[i].length != b->cues[i].length || !same_event(&a->cues[i].ev, &b->cues[i].ev))
            return 0;
    return 1;
}
// The same seed gives the same timeline, and the window shows the same
// round the game resolved without it: no extra rand() calls.
static void deterministic(void)
{
    Timeline first, again;
    int next[2];
    Mage ms[2];
    Warrior ws[2];
    EventQueue copy = {0};
    for (int run = 0; run < 2; run++)
    {
        Mage m;
        Warrior w;
        fighters(&m, &w);
        int count = 0, cap = 4;
        BattleRound *logs = calloc(cap, sizeof *logs);
        Game g;
        srand(1234);
        game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
        game_key(&g, '2');
        assert(count == 1 && game_busy(&g));
        while (game_busy(&g))
            game_tick(&g);
        *(run ? &again : &first) = g.seq;
        next[run] = rand();
        ms[run] = m;
        ws[run] = w;
        if (!run)
        {
            copy.count = g.events.count;
            copy.items = malloc(copy.count * sizeof *copy.items);
            memcpy(copy.items, g.events.items, copy.count * sizeof *copy.items);
        }
        game_close(&g);
        free(logs);
    }
    assert(first.count > 4 && first.length > 0 && same_timeline(&first, &again));
    assert(next[0] == next[1] && same_fighters(&ms[0], &ws[0], &ms[1], &ws[1]));

    // Without the window: same events, same fighters, same next roll.
    Mage m;
    Warrior w;
    fighters(&m, &w);
    int count = 0, cap = 4, offers[MAX_OFFERS], n = 0, gear[MAX_GEAR_OFFERS], items = 0, rest = 0;
    BattleRound *logs = calloc(cap, sizeof *logs);
    EventQueue q = {0};
    events_set_sink(&q);
    srand(1234);
    int ids[MAX_KNOWN_MOVES];
    knownMoves('M', m.moves, m.moveCount, ids);
    step_one_round(&m, &w, &count, &logs, &cap, 'M', ids[1], offers, &n, gear, &items, &rest);
    assert(rand() == next[0] && same_fighters(&m, &w, &ms[0], &ws[0]));
    assert(q.count == copy.count);
    for (size_t i = 0; i < q.count; i++)
        assert(same_event(&q.items[i], &copy.items[i]));

    // Building again from those events gives the identical timeline.
    Timeline t;
    timeline_build(&t, q.items, q.count, first.from);
    first.clock = 0;
    assert(same_timeline(&t, &first));
    events_set_sink(NULL);
    events_free(&q);
    free(copy.items);
    free(logs);
}
// attacker anim -> projectile -> impact -> number -> drain -> message
static void order(void)
{
    BattleEvent ev[] = {{EV_ROUND, 0, 0, 1, NO_MOVE},
                        {EV_MOVE_USED, 'M', 'W', 10, MOVE_ARCANE_BOLT},
                        {EV_CRIT, 'M', 'W', 30, MOVE_ARCANE_BOLT},
                        {EV_XP, 'M', 'M', 5, -1},
                        {EV_MOVE_USED, 'W', 'M', 5, MOVE_SWING},
                        {EV_DODGE, 'W', 'M', 0, MOVE_SWING},
                        {EV_MOVE_USED, 'W', 'M', 5, MOVE_SWING},
                        {EV_HIT, 'W', 'M', 120, MOVE_SWING},
                        {EV_FAINT, 'W', 'M', 0, MOVE_SWING}};
    Meters from[2] = {{100, 60, 100}, {150, 40, 150}};
    Timeline t;
    timeline_build(&t, ev, sizeof ev / sizeof *ev, from);
    for (int i = 1; i < t.count; i++)
        assert(t.cues[i].start >= t.cues[i - 1].start);
    const CueKind kinds[] = {CUE_MESSAGE, CUE_MESSAGE, CUE_ATTACK, CUE_DRAIN, CUE_PROJECTILE,
                             CUE_IMPACT, CUE_NUMBER, CUE_DRAIN, CUE_MESSAGE};
    for (int i = 0; i < 9; i++)
        assert(t.cues[i].kind == kinds[i]);
    int impact = t.cues[5].start;
    assert(t.cues[4].start + t.cues[4].length == impact && impact > t.cues[2].start);
    assert(timeline_busy(&t));

    // Bars hold until the cue that moves them; the mage pays mana on the cast.
    Meters a = timeline_meters(&t, 0), b = timeline_meters(&t, 1);
    assert(a.hp == 100 && a.resource == 50 && b.hp == 150 && b.resource == 40);
    assert(timeline_message(&t, 0)->type == EV_MOVE_USED && timeline_message(&t, 1)->type == EV_ROUND);
    timeline_advance(&t, impact - 1);
    assert(timeline_meters(&t, 1).hp == 150);
    timeline_advance(&t, 1);
    assert(timeline_meters(&t, 1).hp == 120 && timeline_message(&t, 0)->type == EV_CRIT);
    int fired = 0;
    while (timeline_next(&t))
        fired++;
    assert(fired == 9 && !timeline_next(&t));
    timeline_skip(&t);
    assert(!timeline_busy(&t) && timeline_meters(&t, 0).hp == 0 &&
           timeline_meters(&t, 1).resource == 30);
    assert(timeline_message(&t, 0)->type == EV_FAINT);
    int last = -1;
    const Cue *c;
    while ((c = timeline_next(&t)))
        last = c->kind;
    assert(last == CUE_MESSAGE && t.fired == t.count);
    timeline_build(&t, ev, 0, from);
    assert(!timeline_busy(&t) && !t.count);
}
// Input waits while the round plays; SPACE skips; F plays it at 2x.
static void input(void)
{
    Mage m;
    Warrior w;
    fighters(&m, &w);
    int count = 0, cap = 4;
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    srand(7);
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    game_key(&g, '1');
    assert(count == 1 && game_busy(&g));
    int length = g.seq.length, mana = m.mMana;
    game_key(&g, '1');
    game_key(&g, KEY_RIGHT);
    assert(count == 1 && g.cursor == 0 && m.mMana == mana);
    game_key(&g, 'p'); // the pause menu still opens, and freezes the playback
    assert(g.paused);
    game_tick(&g);
    assert(g.seq.clock == 0);
    game_key(&g, KEY_ESC);
    game_key(&g, 'f');
    assert(g.speed == 2);
    int ticks = 0;
    while (game_busy(&g))
    {
        game_tick(&g);
        ticks++;
    }
    assert(ticks == (length + 1) / 2);
    game_key(&g, 'f');
    assert(g.speed == 1);
    for (int i = 0; i < 4 && game_choice(&g) != PICK_MOVE; i++)
        game_key(&g, game_choice(&g) == PICK_REST ? '1' : '0'); // pass on any offer
    assert(game_choice(&g) == PICK_MOVE);
    game_key(&g, '1');
    assert(count == 2 && game_busy(&g));
    game_key(&g, ' ');
    assert(!game_busy(&g) && count == 2);
    Meters shown = timeline_meters(&g.seq, 1);
    assert(shown.hp == w.wHealth);
    game_close(&g);
    free(logs);
}
int main(void)
{
    deterministic();
    order();
    input();
    puts("test_sequencer: all passed");
    return 0;
}
