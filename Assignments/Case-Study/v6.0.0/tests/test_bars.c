#include "hud.h"
#include <assert.h>
#include <stdio.h>

// Bar widths over ticks (plan 2.4): a 160px HP bar out of 100 HP.
int main(void)
{
    Meters shown = {100, 50, 100}, target = {40, 30, 40};
    int hold = 0, last = bar_width(160, shown.hp, 100);
    int lag_moved = -1, settled = -1, hp_done = -1;
    for (int t = 1; t <= 120; t++)
    {
        meters_step(&shown, target, &hold);
        int hp = bar_width(160, shown.hp, 100), lag = bar_width(160, shown.lag, 100);
        assert(hp <= last && hp >= bar_width(160, 40, 100) && lag >= hp);
        last = hp;
        if (hp_done < 0 && shown.hp == 40)
            hp_done = t;
        if (lag_moved < 0 && shown.lag < 100)
            lag_moved = t;
        if (settled < 0 && shown.hp == 40 && shown.lag == 40 && shown.resource == 30)
            settled = t;
    }
    // HP drains in about a quarter second; the white segment waits, then follows.
    assert(hp_done > 1 && hp_done <= 15);
    assert(lag_moved == hp_done + LAG_HOLD && settled > lag_moved && settled < 90);
    shown = (Meters){100, 50, 100};
    hold = 0;
    for (int t = 0; t < 15; t++)
        meters_step(&shown, target, &hold);
    assert(shown.hp == 40 && shown.lag == 100 && shown.resource == 30);

    // A second hit restarts the wait; a heal fills the bar and the lag at once.
    meters_step(&shown, (Meters){30, 30, 30}, &hold);
    assert(hold == LAG_HOLD - 1 && shown.lag == 100);
    shown = (Meters){30, 30, 30};
    meters_step(&shown, (Meters){60, 30, 60}, &hold);
    assert(shown.hp > 30 && shown.lag == shown.hp);
    for (int t = 0; t < 30; t++)
        meters_step(&shown, (Meters){60, 50, 60}, &hold);
    assert(shown.hp == 60 && shown.lag == 60 && shown.resource == 50);
    puts("test_bars: all passed");
    return 0;
}
