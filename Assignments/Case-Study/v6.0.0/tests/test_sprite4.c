#include "sprite4b.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define PAL "pal 0 8 9 10 11 17 18 20 21 19 0 0 0 0 0 31\n"
#define HEAD "size 3 1\n" PAL
static const char *file(const char *s)
{
    const char *p = "tests/tmp_sprite4.txt";
    FILE *f = fopen(p, "w");
    assert(f);
    fputs(s, f);
    fclose(f);
    return p;
}
int main(void)
{
    Sprite4 *s = sprite4_load(file("# comment\n\n" HEAD "anchor 1 0\n10F"));
    assert(s && s->ax == 1 && s->pal[15] == 31);
    Framebuffer *fb = fb_create(3, 1);
    uint8_t map[32] = {[8] = 3, [31] = 7};
    sprite4_draw(fb, s, 1, 0, 1, -1, map);
    assert(fb->pixels[0] == palette[7] && !fb->pixels[1] && fb->pixels[2] == palette[3]);
    sprite4_draw(fb, s, 1, 0, 0, WHITE, NULL);
    assert(fb->pixels[0] == palette[WHITE]);
    sprite4_draw(fb, s, 1, 0, 0, INK, NULL);
    assert(fb->pixels[2] == palette[INK]);
    free(s);
    fb_destroy(fb);
    s = sprite4_load(file(HEAD "ABC"));
    assert(s && !s->ax && !s->ay);
    free(s);
    const char *bad[] = {"",
                         "size3 1\n" PAL "ABC",
                         "size 000031\n" PAL "ABC",
                         HEAD "anchor 000010\nABC",
                         "size 257 2",
                         "size 0 1",
                         "size 3 1\npal 0 1\n000",
                         "size 3 1\npal 0 8 9 10 11 17 18 20 21 19 0 0 0 0 0 32\n000",
                         HEAD "anchor 3 0\n000",
                         HEAD "00",
                         HEAD "0000",
                         HEAD "00G",
                         HEAD "000\n123",
                         HEAD "anchor 1 0\n",
                         HEAD "anchor -1 0\n000"};
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++)
        assert(!sprite4_load(file(bad[i])));
    Manifest m;
    assert(manifest_load(&m, file("# idle\nidle 4 10 loop\nhit 2 6 once\nfaint 3 8 hold")) &&
           m.count == 3 && m.clips[2].mode == HOLD);
    const char *wrong[] = {"",
                           "../a 2 1 once",
                           "idle 1 12loop",
                           "hit 000011 once",
                           "hit 0 1 once",
                           "hit 1 0 once",
                           "hit 2 1 bad",
                           "a 1 1 loop extra",
                           "a 1 1 once\na 1 1 hold"};
    for (size_t i = 0; i < sizeof wrong / sizeof *wrong; i++)
        assert(!manifest_load(&m, file(wrong[i])));
    remove(file(""));
}
