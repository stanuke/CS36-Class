#ifndef LAYOUT_H
#define LAYOUT_H
enum
{
    CANVAS_W = 640,
    CANVAS_H = 360,
    LOGIC_HZ = 60
};
static inline int window_zoom(int w, int h)
{
    return w / CANVAS_W < h / CANVAS_H ? w / CANVAS_W : h / CANVAS_H;
}
#endif
