#include "ui.h"
#include <stdio.h>
#include <assert.h>
int main(void)
{
    assert(ui_width(BODY, "ab") == 13 && ui_width(SMALL, "") == 0);
    assert(ui_wrap(BODY, "first second", 50) == 5 && ui_wrap(BODY, "abc", 1) == 1);
    const char *path = "tests/tmp_font.txt";
    for (int f = 0; f < 3; f++)
        for (int n = 94; n <= 95; n++)
        {
            FILE *file = fopen(path, "w");
            assert(file);
            for (int c = 32; c < 32 + n; c++)
            {
                fprintf(file, "char %c\n", c);
                for (int y = 0; y < (int[]){7, 10, 12}[f]; y++)
                    fprintf(file, "%.*s\n", (int[]){5, 6, 12}[f], "############");
            }
            fclose(file);
            assert(font_load(f, path) == (n == 95));
        }
    remove(path);
}
