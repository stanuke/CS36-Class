#ifndef PALETTE_H
#define PALETTE_H
#include <stdint.h>
enum
{
    INK,
    CHARCOAL,
    SLATE,
    STEEL,
    SILVER,
    WHITE,
    CREAM,
    PARCHMENT,
    NAVY,
    ROYAL,
    SKY,
    ICE,
    BLOOD,
    CRIMSON,
    RED,
    ORANGE,
    DARK_GOLD,
    GOLD,
    BUTTER,
    DARK_SKIN,
    SKIN,
    LIGHT_SKIN,
    DARK_LEATHER,
    LEATHER,
    WOOD,
    FOREST,
    GREEN,
    LEAF,
    LIME,
    PLUM,
    VIOLET,
    ORCHID,
    COLOR_COUNT
};
extern uint32_t palette[COLOR_COUNT];
int palette_load(const char *path);
#endif
