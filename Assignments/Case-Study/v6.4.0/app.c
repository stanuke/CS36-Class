#include "screen_battle.h"
#include <stdio.h>
#include <stdlib.h>
#include "layout.h"
#include <string.h>

#include "combat.h"
#include "gfx.h"
#include "present_sdl.h"
#include "scene.h"
#include "skills.h"
#include "gear.h"
#include "rest.h"
#include "turn.h"
#include "xp.h"

// Compile-time SDL2 detection: builds the window loop when <SDL2/SDL.h> is
// available, or falls back to a stub returning -1 with a --no-gfx hint.
#if defined(__has_include) && __has_include(<SDL2/SDL.h>)
#define HAVE_SDL2 1
#include <SDL2/SDL.h>
#else
#define HAVE_SDL2 0
#endif

AppOptions options;
int app_fps(void)
{
    const char *fps = getenv("ARENA_FPS");
    return options.lite ? 20 : fps && !strcmp(fps, "60") ? 60 : 30;
}

int present_sdl_available(void) { return HAVE_SDL2; }

#if HAVE_SDL2

void app_poll(Game *g, void *window)
{
    SDL_Window *win = window;
    SDL_Event ev;
    while (!g->done && SDL_PollEvent(&ev))
    {
        if (ev.type == SDL_QUIT)
        {
            g->done = 1;
            return;
        }
        if (ev.type == SDL_TEXTINPUT)
        {
            game_text(g, ev.text.text); // names on the setup screen
            continue;
        }
        if (ev.type != SDL_KEYDOWN || ev.key.repeat)
            continue;
        int key = ev.key.keysym.sym;
        switch (key)
        {
        case SDLK_F11:
            if (win)
                SDL_SetWindowFullscreen(win, SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN
                                                 ? 0
                                                 : SDL_WINDOW_FULLSCREEN_DESKTOP);
            continue;
        case SDLK_UP:
            key = KEY_UP;
            break;
        case SDLK_DOWN:
            key = KEY_DOWN;
            break;
        case SDLK_LEFT:
            key = KEY_LEFT;
            break;
        case SDLK_RIGHT:
            key = KEY_RIGHT;
            break;
        case SDLK_PAGEUP:
            key = KEY_PGUP;
            break;
        case SDLK_PAGEDOWN:
            key = KEY_PGDN;
            break;
        case SDLK_KP_ENTER:
            key = KEY_ENTER;
            break;
        }
        game_key(g, key);
    }
}

static void resize(SDL_Renderer *ren, SDL_Texture *tex)
{
    int w, h;
    if (SDL_GetRendererOutputSize(ren, &w, &h) < 0)
        return;
    int zoom = window_zoom(w, h);
    SDL_RenderSetIntegerScale(ren, zoom ? SDL_TRUE : SDL_FALSE);
    SDL_RenderSetLogicalSize(ren, CANVAS_W, CANVAS_H);
    SDL_SetTextureScaleMode(tex, zoom ? SDL_ScaleModeNearest : SDL_ScaleModeLinear);
}

int present_run_battle_window(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                              const char *sprite_dir, int max_frames)
{
    if (m == NULL || w == NULL || roundNum == NULL || logs == NULL || capacity == NULL)
    {
        return -1;
    }

    Framebuffer *fb = fb_create(CANVAS_W, CANVAS_H);
    if (fb == NULL)
    {
        fprintf(stderr, "Failed to load battle sprites or framebuffer.\n");
        fb_destroy(fb);

        return -1;
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        fb_destroy(fb);

        return -1;
    }

    // No display: SDL silently picks its invisible "offscreen" driver and the
    // game would wait forever for keys. Stop unless that driver was asked for.
    const char *driver = SDL_GetCurrentVideoDriver();
    if (driver != NULL && strcmp(driver, "offscreen") == 0 && getenv("SDL_VIDEODRIVER") == NULL)
    {
        fprintf(stderr, "No display found: run `export DISPLAY=:1` (view at "
                        "http://localhost:6080/vnc.html) or use ./arena --no-gfx\n");
        SDL_Quit();
        fb_destroy(fb);

        return -1;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    SDL_Window *win = SDL_CreateWindow("Arena Battle", SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED, CANVAS_W, CANVAS_H,
                                       SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE |
                                           (options.windowed ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP));
    if (win == NULL)
    {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        fb_destroy(fb);

        return -1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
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

        return -1;
    }

    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                                         CANVAS_W, CANVAS_H);
    if (tex == NULL)
    {
        fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        fb_destroy(fb);

        return -1;
    }

    resize(ren, tex);
    Uint64 next = SDL_GetPerformanceCounter(), freq = SDL_GetPerformanceFrequency();
    unsigned ticks = 0;
    int interval = LOGIC_HZ / app_fps();
    ui_init();
    Game game;
    const char *autosetup = getenv("ARENA_AUTOSETUP");
    if (autosetup && !strcmp(autosetup, "1"))
    {
        // CI: the default fighters, auto-battle, and the window plays itself to the end.
        game_open(&game, m, w, roundNum, logs, capacity, 0, sprite_dir, SCREEN_SETUP);
        setup_apply(&game.setup, m, w, game.profiles);
        game_goto(&game, SCREEN_BATTLE);
        game.autoplay = 1;
    }
    else
        game_open(&game, m, w, roundNum, logs, capacity, 0, sprite_dir, SCREEN_TITLE);
    SDL_StartTextInput();
    int rendered = 0, last_w = 0, last_h = 0;
    while (!game.done)
    {
        Uint64 now = SDL_GetPerformanceCounter();
        if (now < next)
        {
            SDL_Delay(1);
            continue;
        }
        if (now - next > freq / 4)
            next = now;
        next += freq / LOGIC_HZ;
        app_poll(&game, win);
        game_tick(&game);
        if (ticks++ % interval)
            continue;
        int w_out, h_out;
        if (!SDL_GetRendererOutputSize(ren, &w_out, &h_out) && (w_out != last_w || h_out != last_h))
        {
            resize(ren, tex);
            last_w = w_out;
            last_h = h_out;
        }
        game_draw(&game, fb);
        SDL_UpdateTexture(tex, NULL, fb->pixels, CANVAS_W * sizeof(uint32_t));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
        if (max_frames > 0 && ++rendered >= max_frames)
            break;
    }
    SDL_StopTextInput();
    int aborted = game.aborted || !game.staged; // closed before the fight began
    int finished = game.finished;
    game_close(&game);
    ui_close();
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    fb_destroy(fb);

    if (aborted)
        return 1;
    // The end screens held the tea party and saved everything; otherwise
    // (ESC on the log, Quit game, a frame limit) main() saves the fight as it is.
    return finished ? 2 : 0;
}

#else
// Fallback when SDL2 headers are absent (e.g., headless environments without libsdl2-dev).

int present_run_battle_window(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                              const char *sprite_dir, int max_frames)
{
    (void)m;
    (void)w;
    (void)roundNum;
    (void)logs;
    (void)capacity;
    (void)sprite_dir;
    (void)max_frames;
    fprintf(stderr, "SDL2 is not installed (install libsdl2-dev) or run with --no-gfx.\n");
    return -1;
}

#endif
