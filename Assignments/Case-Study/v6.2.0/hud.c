#include "hud.h"
#include "layout.h"
#include "xp.h"
#include "turn.h"
Meters meters(char side, const Mage *m, const Warrior *w)
{
    int hp = side == 'M' ? m->mHealth : w->wHealth;
    return (Meters){hp, resourceOf(side, m, w), hp};
}
// One step of value toward target: a quarter of the gap (at least 1).
static int approach(int value, int target, int divisor)
{
    int gap = target - value, step = gap / divisor;
    return value + (step ? step : gap > 0 ? 1 : gap < 0 ? -1 : 0);
}
void meters_step(Meters *shown, Meters target, int *hold)
{
    if (target.hp < shown->hp)
        *hold = LAG_HOLD; // the wait starts once HP stops falling
    shown->hp = approach(shown->hp, target.hp, 4);
    shown->resource = approach(shown->resource, target.resource, 4);
    if (shown->lag < shown->hp)
        shown->lag = shown->hp; // a heal fills the bar at once
    else if (*hold > 0)
        (*hold)--;
    else
        shown->lag = approach(shown->lag, shown->hp, 6);
}
void hud(Framebuffer *fb, const Mage *m, const Warrior *w, char side, int player, Meters shown)
{
    int x = player ? PLAYER_PANEL_X : FOE_PANEL_X, y = player ? PLAYER_PANEL_Y : FOE_PANEL_Y;
    int width = player ? 272 : 256, mage = side == 'M';
    int max = mage ? m->maxHealth : w->maxHealth, cap = mage ? m->maxMana : w->maxStamina;
    int lv = mage ? m->level : w->level;
    char str[64];
    ui_window(fb, x, y, width, player ? 80 : 68, NORMAL);
    ui_icon(fb, mage ? ICON_MAGE : ICON_WARRIOR, x + 8, y + 6);
    ui_text(fb, BODY, x + 28, y + 10, mage ? m->mName : w->wName, NAVY, 0);
    snprintf(str, sizeof str, "Lv %d", lv);
    gfx_fill_rect(fb, x + width - 58, y + 7, 48, 14, palette[NAVY]);
    ui_text(fb, BODY, x + width - 34, y + 10, str, BUTTER, CENTER);
    int pct = bar_width(100, shown.hp, max);
    for (int i = 0; i < 2; i++)
    {
        int value = i ? shown.resource : shown.hp, total = i ? cap : max;
        int color = i ? (mage ? SKY : ORANGE) : pct > 50 ? LEAF : pct > 20 ? BUTTER : RED;
        int top = y + 26 + i * 13;
        ui_text(fb, SMALL, x + 10, top, i ? (mage ? "MP" : "ST") : "HP", INK, 0);
        ui_bar(fb, x + 28, top, width - 120, 7, value, total, i ? value : shown.lag, color);
        snprintf(str, sizeof str, "%d/%d", value, total);
        ui_text(fb, SMALL, x + width - 86, top, str, INK, 0);
    }
    int bottom = y + (player ? 59 : 53);
    ui_text(fb, SMALL, x + 10, bottom, "XP", INK, 0);
    ui_bar(fb, x + 28, bottom, width - 120, 4, mage ? m->exp_point : w->exp_point,
           xpForNextLevel(lv), 0, GOLD);
    const Status *status = statusOf(side, m, w);
    if (status->burnTurns)
        ui_icon(fb, BURN, x + width - 66, bottom - 5);
    if (status->stunned)
        ui_icon(fb, STUN, x + width - 44, bottom - 5);
}
