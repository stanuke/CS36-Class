#include "events.h"
#include "turn.h"
#include <assert.h>
#include <stdlib.h>
int main(void)
{
    Mage m = {.mName = "Merlin", .mHealth = 100, .mMana = 100, .accuracy = 1, .spellPower = 20};
    Warrior w = {.wName = "Conan", .wHealth = 100, .attack = 10, .accuracy = 1};
    giveStarterMoves(&m, &w);
    Mage original = m;
    Warrior other = w;
    EventQueue q = {0};
    events_set_sink(&q);
    srand(42);
    BattleRound round = {0};
    round.mageDamage = mageTurn(&m, &w, MOVE_EMBER_LASH);
    round.warriorDamage = warriorTurn(&m, &w, MOVE_SWING);
    endRound(&m, &w, &round);
    EventType types[] = {EV_MOVE_USED, EV_HIT, EV_BURN_APPLIED, EV_MOVE_USED, EV_HIT, EV_BURN_TICK};
    assert(q.count == 6);
    for (size_t i = 0; i < q.count; i++)
        assert(q.items[i].type == types[i]);
    assert(q.items[1].target == 'W' && q.items[1].amount + q.items[5].amount == round.mageDamage);
    int next = rand();
    events_set_sink(NULL);
    srand(42);
    mageTurn(&original, &other, MOVE_EMBER_LASH);
    warriorTurn(&original, &other, MOVE_SWING);
    endRound(&original, &other, &round);
    assert(original.mHealth == m.mHealth && other.wHealth == w.wHealth && rand() == next &&
           q.count == 6);
    events_free(&q);
}
