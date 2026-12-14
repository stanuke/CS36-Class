#ifndef ASSET_READER_H
#define ASSET_READER_H
#include <stdio.h>
typedef struct
{
    FILE *file;
    const char *path;
    int line;
    char text[512];
} Reader;
int reader_open(Reader *r, const char *path);
// 1 line, 0 end, -1 invalid input. Glyph rows may start with '#'.
int reader_next(Reader *r, int glyph);
int reader_close(Reader *r, int valid);
#endif
