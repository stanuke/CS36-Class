#include "palette.h"
#include <assert.h>
#include <stdio.h>
static unsigned rgb565(unsigned c) { return (c >> 8 & 0xf800) | (c >> 5 & 0x7e0) | (c >> 3 & 31); }
int main(void)
{
    FILE *file = fopen("sprites/palette.txt", "r");
    if (file)
    {
        fclose(file);
        assert(palette_load("sprites/palette.txt"));
    }
    for (int i = 0; i < COLOR_COUNT; i++)
        for (int j = 0; j < i; j++)
            assert(rgb565(palette[i]) != rgb565(palette[j]));
}
