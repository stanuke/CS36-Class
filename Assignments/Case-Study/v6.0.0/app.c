#include "screen_battle.h"
// Arena Battle: SDL2 streaming-texture window presenter
//
// Turn-based since v5.0.0 (issue #31): a text box along the bottom shows the
// player's moves; number keys pick one, SPACE plays a round when the player
// has nothing to pick (auto-battle, or out of mana/stamina).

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
                              char playerSide, const char *sprite_dir, int max_frames)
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

    SDL_Window *win =
        SDL_CreateWindow("Arena Battle (1-9: pick a move, SPACE: next round, ESC: finish)",
                         SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, CANVAS_W, CANVAS_H,
                         SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE |
                             (options.windowed ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP));
    if (win == NULL)
    {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        fb_destroy(fb);
        scene_destroy(scene);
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
        scene_destroy(scene);
        return -1;
    }

    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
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

    resize(ren, tex);
    Uint64 next = SDL_GetPerformanceCounter(), freq = SDL_GetPerformanceFrequency();
    unsigned ticks = 0;
    int interval = LOGIC_HZ / app_fps();
    int running = 1;
    int rendered = 0;
    int nuked = 0;
    int offers[MAX_OFFERS];
    int offerCount = 0;  // the player's skill offers waiting for a pick
    int restPending = 0; // the player's rest stop choice is waiting
    int gearOffers[MAX_GEAR_OFFERS];
    int gearOfferCount = 0; // the player's gear offers waiting for a pick
    while (running)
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
        // Input/UI state priority per frame (mutually exclusive):
        // over -> learning skill -> equipping gear -> rest stop -> player move -> auto-step.
        int over = nuked || dead(m->mHealth) || dead(w->wHealth) || isStalemate(m, w);
        // The player picks with a number key only when they have a move to pay for
        int learning = !over && offerCount > 0;
        int equipping = !over && !learning && gearOfferCount > 0;
        int resting = !over && !learning && !equipping && restPending;
        int playerPicks =
            !over && !learning && !equipping && !resting && player_can_pick(m, w, playerSide);

        // Drain queued events; state-changing keys break immediately so flags
        // recompute on the next frame before consuming further buffered input.
        SDL_Event ev;
        while (SDL_PollEvent(&ev))
        {
            if (ev.type == SDL_QUIT)
            {
                running = 0;
            }
            else if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
                resize(ren, tex);
            else if (ev.type == SDL_KEYDOWN && !ev.key.repeat)
            {
                SDL_Keycode key = ev.key.keysym.sym;
                if (key == SDLK_F11)
                {
                    SDL_SetWindowFullscreen(win, SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN
                                                     ? 0
                                                     : SDL_WINDOW_FULLSCREEN_DESKTOP);
                    resize(ren, tex);
                }
                else if (key == SDLK_ESCAPE || key == SDLK_q)
                {
                    running = 0;
                }
                else if (over)
                {
                    continue; // only ESC/Q/close once the fight is decided
                }
                else if (learning && key >= SDLK_0 && key <= SDLK_9)
                {
                    int pick = (int)(key - SDLK_0);
                    if (pick <= offerCount)
                    {
                        if (pick > 0)
                        {
                            learnSkill(playerSide, m, w, offers[pick - 1]);
                        }
                        offerCount = 0;
                        break;
                    }
                }
                else if (equipping && key >= SDLK_0 && key <= SDLK_9)
                {
                    int pick = (int)(key - SDLK_0);
                    if (pick <= gearOfferCount)
                    {
                        if (pick > 0)
                        {
                            wearGear(playerSide, m, w, gearOffers[pick - 1]);
                        }
                        gearOfferCount = 0;
                        break;
                    }
                }
                else if (resting && (key == SDLK_1 || key == SDLK_2))
                {
                    doRestStop(playerSide, key == SDLK_1 ? REST_CHOICE_REST : REST_CHOICE_SIDE, m,
                               w);
                    restPending = 0;
                    break;
                }
                else if (playerPicks && key >= SDLK_1 && key <= SDLK_9)
                {
                    int moves[MAX_KNOWN_MOVES];
                    int count = playerSide == CLASS_MAGE
                                    ? knownMoves(CLASS_MAGE, m->moves, m->moveCount, moves)
                                    : knownMoves(CLASS_WARRIOR, w->moves, w->moveCount, moves);
                    int pick = (int)(key - SDLK_1);
                    const Move *mv = pick < count ? getMove(moves[pick]) : NULL;
                    if (mv != NULL && mv->cost <= resourceOf(playerSide, m, w))
                    {
                        nuked = step_one_round(m, w, roundNum, logs, capacity, playerSide,
                                               moves[pick], offers, &offerCount, gearOffers,
                                               &gearOfferCount, &restPending);
                        break; // re-check the state before reading more keys
                    }
                }
                else if (!learning && !equipping && !resting && !playerPicks &&
                         (key == SDLK_SPACE || key == SDLK_RETURN))
                {
                    nuked =
                        step_one_round(m, w, roundNum, logs, capacity, playerSide, NO_MOVE, offers,
                                       &offerCount, gearOffers, &gearOfferCount, &restPending);
                    break;
                }
            }
        }

        if (ticks % 4 == 0)
            scene_step(scene);
        if (ticks++ % interval)
            continue;
        over = nuked || dead(m->mHealth) || dead(w->wHealth) || isStalemate(m, w);
        char buf[SCENE_TEXT_LINES][48] = {{0}};
        const char *lines[SCENE_TEXT_LINES];
        int n = build_textbox(m, w, playerSide, over, *roundNum, *logs, offers, offerCount,
                              gearOffers, gearOfferCount, restPending, buf, lines);

        scene_render(fb, m, w, scene);
        scene_draw_textbox(fb, lines, n);
        SDL_UpdateTexture(tex, NULL, fb->pixels, fb->width * (int)sizeof(uint32_t));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, &(SDL_Rect){0, 0, CANVAS_W, CANVAS_H});
        SDL_RenderPresent(ren);

        rendered++;
        if (max_frames > 0 && rendered >= max_frames)
        {
            running = 0;
        }
    }

    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    fb_destroy(fb);
    scene_destroy(scene);

    // A stalemate ends at the tea party, which asks its questions in the terminal.
    if (!nuked && !dead(m->mHealth) && !dead(w->wHealth) && isStalemate(m, w))
    {
        teaParty(m, w, playerSide);
    }
    return 0;
}

#else
// Fallback when SDL2 headers are absent (e.g., headless environments without libsdl2-dev).

int present_run_battle_window(Mage *m, Warrior *w, int *roundNum, BattleRound **logs, int *capacity,
                              char playerSide, const char *sprite_dir, int max_frames)
{
    (void)playerSide;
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
