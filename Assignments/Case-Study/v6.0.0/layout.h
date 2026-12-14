#ifndef LAYOUT_H
#define LAYOUT_H
enum
{
    CANVAS_W = 640,
    CANVAS_H = 360,
    LOGIC_HZ = 60,
    LOG_ROWS = 16,
    LOG_TOP = 54,
    LOG_STEP = 16,
    MESSAGE_Y = 264,
    CARD_X = 260,
    CARD_Y = 267,
    CARD_W = 180,
    CARD_H = 40,
    PAUSE_W = 240,
    PAUSE_H = 120,
    PAUSE_X = 200,
    PAUSE_Y = 120,
    BANNER_Y = 144,
    BANNER_H = 72,
    PLAYER_X = 136,
    PLAYER_Y = 267,
    FOE_X = 472,
    FOE_Y = 192,
    PLAYER_PANEL_X = 352,
    PLAYER_PANEL_Y = 176,
    FOE_PANEL_X = 16,
    FOE_PANEL_Y = 16
};
static inline int window_zoom(int w, int h)
{
    return w / CANVAS_W < h / CANVAS_H ? w / CANVAS_W : h / CANVAS_H;
}
#endif
