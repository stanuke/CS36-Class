#include "ui.h"
#include "sprite2b.h"
#include "arena.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>

static int validated;
static int ends_with(const char *s, const char *tail)
{
    size_t n = strlen(s), k = strlen(tail);
    return n >= k && !strcmp(s + n - k, tail);
}
static void validate(const char *dir, const char *file, const char *path)
{
    // Only .txt and .map files are assets; previews (.png) and notes are not.
    if (!ends_with(file, ".txt") && !ends_with(file, ".map"))
        return;
    validated++;
    if (ends_with(file, ".map"))
    {
        Tilemap t;
        assert(tilemap_load(&t, path));
        return;
    }
    if (!strcmp(file, "arena.txt"))
    {
        Arena a;
        assert(arena_load(&a, dir)); // also checks its maps, tiles and props fit together
        arena_free(&a);
        return;
    }
    if (!strcmp(file, "palette.txt"))
    {
        assert(palette_load(path));
        return;
    }
    if (!strcmp(dir, "fonts"))
    {
        const char *names[] = {"small5x7.txt", "body6x10.txt", "title12x12.txt"};
        for (int f = 0; f < 3; f++)
            if (!strcmp(file, names[f]))
            {
                assert(font_load(f, path));
                return;
            }
    }
    if (!strcmp(file, "anim.txt"))
    {
        Manifest m;
        assert(manifest_load(&m, path));
        for (int i = 0; i < m.count; i++)
        {
            Clip *clip = &m.clips[i];
            int w = 0, h = 0;
            for (int j = 0; j < clip->count; j++)
            {
                char frame[2048];
                snprintf(frame, sizeof frame, "%s/%s_%d.txt", dir, clip->name, j);
                Sprite4 *s = sprite4_load(frame);
                assert(s);
                if (j)
                    assert(s->w == w && s->h == h);
                w = s->w;
                h = s->h;
                free(s);
            }
        }
        return;
    }
    if (!strcmp(path, "sprites/mage/idle.txt") || !strcmp(path, "sprites/warrior/idle.txt"))
    {
        Sprite2B *s = sprite2b_load(path);
        assert(s && s->width == 16 && s->height == 16);
        sprite2b_destroy(s);
        return;
    }
    Sprite4 *s = sprite4_load(path);
    assert(s);
    int side =
        strstr(path, "/back/")                                                                 ? 128
        : strstr(path, "/front/") || strstr(path, "/monsters/") || strstr(path, "/portraits/") ? 96
        : strstr(path, "/icons/")                                                              ? 16
        : strstr(path, "/gear/")                                                               ? 32
                                                                                               : 0;
    if (side)
        assert(s->w == side && s->h == side);
    if (!strcmp(file, "tiles.txt"))
        assert(!(s->w % 32) && !(s->h % 32));
    char name[32], extra;
    int index;
    if (sscanf(file, "%31[a-zA-Z]_%d.txt%c", name, &index, &extra) == 2 &&
        (strstr(dir, "/back") || strstr(dir, "/front") || strstr(dir, "/monsters/")))
    {
        char manifest[2048];
        snprintf(manifest, sizeof manifest, "%s/anim.txt", dir);
        if (index || strcmp(name, "idle") || !stat(manifest, &(struct stat){0}))
        {
            Manifest m;
            assert(manifest_load(&m, manifest));
            int found = 0;
            for (int i = 0; i < m.count; i++)
                if (!strcmp(name, m.clips[i].name))
                    found = index >= 0 && index < m.clips[i].count;
            assert(found);
        }
    }
    free(s);
}
static void walk(const char *dir)
{
    DIR *d = opendir(dir);
    if (!d)
    {
        assert(errno == ENOENT && strcmp(dir, "sprites"));
        return;
    }
    struct dirent *entry;
    while ((entry = readdir(d)))
    {
        if (entry->d_name[0] == '.')
            continue;
        char path[1024];
        assert(snprintf(path, sizeof path, "%s/%s", dir, entry->d_name) < (int)sizeof path);
        struct stat st;
        assert(!stat(path, &st));
        if (S_ISDIR(st.st_mode))
            walk(path);
        else
            validate(dir, entry->d_name, path);
    }
    closedir(d);
}
// A tiny arena with every kind of file an arena folder holds, so the walk
// is shown to route .map and arena.txt to their own parsers and skip .png.
static void write(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    assert(f && fputs(text, f) >= 0 && !fclose(f));
}
static void arena_fixture(void)
{
    mkdir("build", 0755);
    mkdir("build/assets_fixture", 0755);
    mkdir("build/assets_fixture/arena", 0755);
    write("build/assets_fixture/arena/arena.txt", "name Test Yard\nlayer 0 0\nlayer 1 100\n"
                                                "prop torch 40 60 anim=flicker\n"
                                                "cycle 14 15 18 speed=8\n");
    write("build/assets_fixture/arena/layer_0.map", "gradient 10 11 dither\n");
    char map[600] = "size 20 12\n";
    for (int y = 0; y < 12; y++)
        strcat(map, y < 8 ? "........................................\n"
                          : "00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00\n");
    write("build/assets_fixture/arena/layer_1.map", map);
    char tiles[2000] = "size 32 32\npal 0 18 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n";
    for (int y = 0; y < 32; y++)
        strcat(tiles, "11111111111111111111111111111111\n");
    write("build/assets_fixture/arena/tiles.txt", tiles);
    write("build/assets_fixture/arena/preview.png", "\x89PNG not an asset\n");
    validated = 0;
    walk("build/assets_fixture");
    assert(validated == 4);
}
int main(void)
{
    arena_fixture();
    walk("sprites");
    walk("arenas");
    walk("fonts");
    if (!stat("fonts", &(struct stat){0}))
    {
        assert(font_load(SMALL, "fonts/small5x7.txt"));
        assert(font_load(BODY, "fonts/body6x10.txt"));
        assert(font_load(TITLE, "fonts/title12x12.txt"));
    }
}
