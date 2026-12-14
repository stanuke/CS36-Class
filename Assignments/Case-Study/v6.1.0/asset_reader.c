#include "asset_reader.h"
#include <string.h>
#include <ctype.h>
int reader_open(Reader *r, const char *path)
{
    *r = (Reader){.file = fopen(path, "rb"), .path = path};
    if (!r->file)
        fprintf(stderr, "%s:0: cannot open asset\n", path);
    return r->file != NULL;
}
int reader_next(Reader *r, int glyph)
{
    for (;;)
    {
        size_t n = 0;
        int c;
        r->line++;
        while ((c = fgetc(r->file)) != EOF && c != '\n')
        {
            if (!c || n + 1 == sizeof r->text)
                return -1;
            r->text[n++] = (char)c;
        }
        if (ferror(r->file))
            return -1;
        if (!n && c == EOF)
            return 0;
        if (n && r->text[n - 1] == '\r')
            n--;
        r->text[n] = 0;
        if (glyph)
            return 1;
        char *p = r->text;
        while (isspace((unsigned char)*p))
            p++;
        if (*p && *p != '#')
            return 1;
    }
}
int reader_close(Reader *r, int valid)
{
    if (!valid)
        fprintf(stderr, "%s:%d: invalid or incomplete asset\n", r->path, r->line);
    fclose(r->file);
    return valid;
}
