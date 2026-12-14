#include "screen_battle.h"
#include "turn.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

// Burn and stun overlays stay up for the effect's whole duration (plan 2.7):
// from the cue that applies them, through every tick of every round, until
// the game clears them.
int main(void)
{
    Mage m = {.mName = "Merlin", .mHealth = 400, .maxHealth = 400, .mMana = 400, .maxMana = 400,
              .spellPower = 1, .accuracy = 1};
    Warrior w = {.wName = "Conan", .wHealth = 400, .maxHealth = 400, .stamina = 50,
                 .maxStamina = 50, .attack = 1, .accuracy = 0};
    giveStarterMoves(&m, &w);
    learnSkill('M', &m, &w, MOVE_EMBER_LASH);
    int count = 0, cap = 8, ids[MAX_KNOWN_MOVES];
    BattleRound *logs = calloc(cap, sizeof *logs);
    Game g;
    srand(3);
    game_init(&g, &m, &w, &count, &logs, &cap, 'M', "sprites");
    int n = knownMoves('M', m.moves, m.moveCount, ids), lash = -1;
    for (int i = 0; i < n; i++)
        lash = ids[i] == MOVE_EMBER_LASH ? i : lash;
    assert(lash >= 0);
    int burning, stunned;
    game_status(&g, 1, &burning, &stunned);
    assert(!burning && !stunned);

    // The burn shows from its cue on, not before the hit lands.
    game_key(&g, '1' + lash);
    assert(count == 1 && game_busy(&g) && w.status.burnTurns > 0);
    int lit_at = -1;
    while (game_busy(&g))
    {
        game_status(&g, 1, &burning, &stunned);
        if (burning && lit_at < 0)
            lit_at = g.seq.clock;
        assert(!burning == (lit_at < 0)); // never flickers off once lit
        game_tick(&g);
    }
    int applied = -1;
    for (int i = 0; i < g.seq.count; i++)
        if (g.seq.cues[i].kind == CUE_STATUS && g.seq.cues[i].ev.type == EV_BURN_APPLIED)
            applied = g.seq.cues[i].start;
    assert(applied > 0 && lit_at == applied);

    // Every later tick until the game puts the fire out.
    for (int round = 0; round < 6 && game_choice(&g) != FINISHED; round++)
    {
        // Offers, the rest stop and its scene, and level-ups (ENTER) first.
        while ((game_choice(&g) != PICK_MOVE && game_choice(&g) != ADVANCE) || g.levelup ||
               g.rest_scene)
            game_key(&g, g.levelup || g.rest_scene      ? KEY_ENTER
                         : game_choice(&g) == PICK_REST ? '1'
                                                        : '0');
        int before = w.status.burnTurns;
        game_key(&g, game_choice(&g) == PICK_MOVE ? '1' : ' ');
        while (game_busy(&g))
        {
            game_status(&g, 1, &burning, &stunned);
            assert(burning == (before > 0)); // as it was when the round began
            game_tick(&g);
        }
        game_status(&g, 1, &burning, &stunned);
        assert(burning == (w.status.burnTurns > 0));
        for (int t = 0; t < 30; t++)
        {
            game_tick(&g);
            game_status(&g, 1, &burning, &stunned);
            assert(burning == (w.status.burnTurns > 0));
        }
    }
    assert(w.status.burnTurns == 0);

    // Stars from the stun cue until the stunned fighter's skipped turn.
    BattleEvent ev[] = {{EV_MOVE_USED, 'M', 'W', 0, MOVE_FROST_LANCE},
                        {EV_HIT, 'M', 'W', 5, MOVE_FROST_LANCE},
                        {EV_STUNNED, 'M', 'W', 1, MOVE_FROST_LANCE},
                        {EV_STUN_SKIP, 'W', 'W', 0, NO_MOVE}};
    Meters from[2] = {meters('M', &m, &w), meters('W', &m, &w)};
    timeline_build(&g.seq, ev, 4, from);
    g.stunned[1] = 0;
    int on = 0, off_after = 0;
    while (game_busy(&g))
    {
        game_tick(&g);
        game_status(&g, 1, &burning, &stunned);
        on += stunned;
        off_after += on && !stunned;
    }
    assert(on > 0 && off_after > 0);
    game_close(&g);
    free(logs);
    puts("test_status: all passed");
    return 0;
}
