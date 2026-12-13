// Arena Battle: SDL2 streaming-texture window presenter

#include <stdio.h>

#include "combat.h"
#include "gfx.h"
#include "present_sdl.h"
#include "scene.h"

#if defined(__has_include) && __has_include(<SDL2/SDL.h>)
#define HAVE_SDL2 1
#include <SDL2/SDL.h>
#else
#define HAVE_SDL2 0
#endif

int present_sdl_available(void)
{
    return HAVE_SDL2;
}

#if HAVE_SDL2

static void step_one_round(Mage *m, Warrior *w, int *roundNum,
                           BattleRound **logs, int *capacity)
{
    if (dead(m->mHealth) || dead(w->wHealth) || isStalemate(m, w))
    {
        return;
    }
    if (randomRoll() < NUKE_CHANCE)
    {
        printf("\n*** A nuke drops on the arena. Nobody walks away. ***\n");
        nuke(m, w);
        return;
    }
    if (*roundNum >= *capacity)
    {
        BattleRound *bigger = growLogs(*logs, capacity);
        if (bigger == NULL)
        {
            return;
        }
        *logs = bigger;
    }

    BattleRound *r = &(*logs)[*roundNum];
    r->round = *roundNum + 1;

    if (m->mMana >= SPELL_COST)
    {
        int spell = mageCastSpell(&m->mMana, m->spellPower);
        int hit = attackCrit(spell, m->accuracy - w->dodgeChance,
                             m->critChance, m->critDamage,
                             randomRoll(), randomRoll());
        r->mageDamage = (hit == MISSED)
                            ? 0
                            : warriorTakeDamage(&w->wHealth, w->defence, hit);
    }

    if (!dead(w->wHealth))
    {
        int hit = attackCrit(w->attack, w->accuracy - m->dodgeChance,
                             w->critChance, w->critDamage,
                             randomRoll(), randomRoll());
        r->warriorDamage = (hit == MISSED)
                               ? 0
                               : mageTakeDamage(&m->mHealth, m->defence, hit);
    }

    printf("Round %d: %s dealt %d, %s dealt %d\n",
           r->round, m->mName, r->mageDamage, w->wName, r->warriorDamage);
    (*roundNum)++;
}

int present_run_battle_window(Mage *m, Warrior *w, int *roundNum,
                              BattleRound **logs, int *capacity,
                              const char *sprite_dir, int max_frames)
{
    if (m == NULL || w == NULL || roundNum == NULL || logs == NULL || capacity == NULL)
    {
        return -1;
    }

    BattleScene *scene = scene_create(sprite_dir, m, w);
    Framebuffer *fb = fb_create(SCENE_WIDTH, SCENE_HEIGHT);
    if (scene == NULL || fb == NULL)
    {
        fprintf(stderr, "Failed to load battle sprites or framebuffer.\n");
        fb_destroy(fb);
        scene_destroy(scene);
        return -1;
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        fb_destroy(fb);
        scene_destroy(scene);
        return -1;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    SDL_Window *win = SDL_CreateWindow(
        "Arena Battle (SPACE: fight round, ESC: finish)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCENE_WIDTH * 4, SCENE_HEIGHT * 4,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (win == NULL)
    {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        fb_destroy(fb);
        scene_destroy(scene);
        return -1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(
        win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (ren == NULL)
    {
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    }
    if (ren == NULL)
    {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        fb_destroy(fb);
        scene_destroy(scene);
        return -1;
    }

    SDL_RenderSetLogicalSize(ren, SCENE_WIDTH, SCENE_HEIGHT);

    SDL_Texture *tex = SDL_CreateTexture(
        ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        SCENE_WIDTH, SCENE_HEIGHT);
    if (tex == NULL)
    {
        fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        fb_destroy(fb);
        scene_destroy(scene);
        return -1;
    }

    int running = 1;
    int rendered = 0;
    while (running)
    {
        SDL_Event ev;
        while (SDL_PollEvent(&ev))
        {
            if (ev.type == SDL_QUIT)
            {
                running = 0;
            }
            else if (ev.type == SDL_KEYDOWN)
            {
                SDL_Keycode key = ev.key.keysym.sym;
                if (key == SDLK_ESCAPE || key == SDLK_q)
                {
                    running = 0;
                }
                else if (key == SDLK_SPACE || key == SDLK_RETURN)
                {
                    step_one_round(m, w, roundNum, logs, capacity);
                }
            }
        }

        scene_render(fb, m, w, scene);
        SDL_UpdateTexture(tex, NULL, fb->pixels,
                          fb->width * (int)sizeof(uint32_t));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);

        scene_step(scene);
        rendered++;
        if (max_frames > 0 && rendered >= max_frames)
        {
            running = 0;
        }
        SDL_Delay(66);
    }

    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    fb_destroy(fb);
    scene_destroy(scene);
    return 0;
}

#else

int present_run_battle_window(Mage *m, Warrior *w, int *roundNum,
                              BattleRound **logs, int *capacity,
                              const char *sprite_dir, int max_frames)
{
    (void)m;
    (void)w;
    (void)roundNum;
    (void)logs;
    (void)capacity;
    (void)sprite_dir;
    (void)max_frames;
    fprintf(stderr,
            "SDL2 is not installed (install libsdl2-dev) or run with --no-gfx.\n");
    return -1;
}

#endif
