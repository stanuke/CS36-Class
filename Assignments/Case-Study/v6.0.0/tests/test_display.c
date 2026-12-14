#include <assert.h>
#include "layout.h"
#include "present_sdl.h"
int main(void)
{
    assert(window_zoom(1280, 720) == 2);
    assert(window_zoom(1920, 1080) == 3);
    assert(window_zoom(1366, 768) == 2);
    assert(window_zoom(1279, 800) == 1);
    assert(window_zoom(639, 720) == 0 && window_zoom(700, 359) == 0);
    options.lite = 1;
    assert(app_fps() == 20);
}
