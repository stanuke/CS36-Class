#include "palette.h"
#include "asset_reader.h"
#include <stdlib.h>
#include <string.h>
uint32_t palette[COLOR_COUNT] = {
    0xff181C26, 0xff2E3240, 0xff4A5064, 0xff7A8299, 0xffB4BCCC, 0xffF4F4F0, 0xffECE8D6, 0xffCFC6A4,
    0xff1E2A5C, 0xff3454B4, 0xff5C94E8, 0xffA8D4F8, 0xff6C1C24, 0xffB42C34, 0xffE8504C, 0xffF08C30,
    0xffA06C1C, 0xffE8B43C, 0xffF8E07C, 0xffA8684C, 0xffE0A07C, 0xffF4CCA8, 0xff4C3024, 0xff7C5034,
    0xffA87850, 0xff1C4C34, 0xff3C8C4C, 0xff74C05C, 0xffB4E07C, 0xff3C2460, 0xff7C48B4, 0xffC08CE8};
int palette_load(const char *path)
{
    Reader r;
    if (!reader_open(&r, path))
        return 0;
    uint32_t colors[COLOR_COUNT] = {0};
    for (int i = 0; i < COLOR_COUNT; i++)
    {
        char hex[8], name[48], extra;
        int index;
        if (reader_next(&r, 0) != 1 ||
            sscanf(r.text, "%3d%*[ \t]%7[0-9A-Fa-f]%*[ \t]%47s %c", &index, hex, name, &extra) != 3 ||
            index != i || strlen(hex) != 6)
            return reader_close(&r, 0);
        colors[i] = 0xff000000u | strtoul(hex, NULL, 16);
    }
    if (!reader_close(&r, reader_next(&r, 0) == 0))
        return 0;
    memcpy(palette, colors, sizeof colors);
    return 1;
}
