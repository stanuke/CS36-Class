// Arena Battle: headless PPM image presenter for tests and snapshots

#ifndef PRESENT_PPM_H
#define PRESENT_PPM_H

#include "gfx.h"

/**
 * @brief Saves fb as a binary P6 PPM image file.
 * @return 0 on success, -1 on error.
 */
int present_save_ppm(const Framebuffer *fb, const char *path);

#endif // PRESENT_PPM_H
