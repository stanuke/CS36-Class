# Pixel UI overhaul plan (v6.x): Codex + Gemini

Plan for rebuilding Arena Battle's SDL2 window with much more detailed 2D
pixel art. **Codex owns the engine and UI code; Gemini owns the art.** Read
`AGENTS.md` first: issue-first, one issue per branch, worktrees, 📘 Concepts
comment, co-author trailers all still apply.

Every decision below was confirmed with the student. Don't reopen them
without asking.

---

## 1. Where we are (v5.4.0)

| Thing | Today |
|---|---|
| Canvas | 160x96 framebuffer, window is 640x384 (4x), stretches when resized |
| Sprites | One 16x16 frame per class, 2-bit (3 colors + transparent), drawn at 2x |
| Font | 3x5, uppercase only (`font.c`) |
| HUD | Two small cream panels, no names; LV label clipped at the top edge; the text box covers the mage's panel and legs |
| Menu | 4-line text box, number keys only, no cursor, no icons |
| Background | Gradient sky, 2 triangle mountains, grey wall strip, green field |
| Feedback | None: a round resolves instantly; results only in the terminal |
| Loop | `SDL_Delay(66)` (~15 fps), all state in `present_sdl.c` |
| Outside the battle | Setup, rest stop, side battle, tea party and the report are terminal-only |

## 2. Decisions

| Topic | Decision |
|---|---|
| Canvas | **Fixed 640x360** logical canvas (16:9): 15x the pixels of today's 160x96, the most that still shows at a crisp 2x in a laptop browser (see §2.1) |
| Display | Played **in the browser through noVNC**. The X desktop is resized to match the browser tab (noVNC remote resize); the game runs borderless fullscreen in it and scales by the biggest whole number that fits, letterboxing the rest. F11 toggles windowed; `--windowed` starts windowed |
| Colors | **4-bit sprites (16 local colors) indexing one shared 32-color master palette** |
| Art direction | **Bright fantasy JRPG**: SNES-era warmth, cream UI windows with dark ink outlines |
| Fighters | **Pokemon back/front pair**: the player's fighter from behind at **128x128** (foreground), the opponent from the front at **96x96** (the 64/48 sizes chosen for 320x180, doubled to keep the same share of the screen). Both classes need both views (either side can be played). Auto-battle: Mage takes the back view |
| Animation | **Core set** per view: idle 4, attack/cast 4, hit 2, faint 3, victory 2 frames |
| HUD | **Upgraded Pokemon panels**: name plate, class icon, LV badge, HP bar going green→yellow→red, numbers, mana/stamina, XP strip, status icons. Never covered by the text box |
| Menu | **Move cards + cursor**: rarity-coloured border, effect icon, cost, greyed if unaffordable; arrows/WASD + ENTER, number keys still work; the selected move's details show in the message box |
| Exit menu | **ESC (or P) opens a pause menu** instead of quitting at once: 1 Resume, 2 Battle log, 3 End battle, 4 Quit game. Pick with a number key or arrows + ENTER (§3.1) |
| End of battle | **Full-width banner fades in** ("YOU WON" / "YOU LOST"), holds, fades out, then a **battle log page** shows the whole fight as text inside the window (§3.2) |
| Fonts | **Three fonts**: 5x7 small (HUD numbers), 6x10 body (upper and lower case with descenders, punctuation) and 12x12 bold title font; drop shadow and 1px outline modes |
| Background | **4 animated arenas** with parallax layers and ambient animation |
| Combat VFX | **All four**: damage numbers + HP drain, hit flash + screen shake, per-effect particles + projectiles, persistent status overlays |
| Screens | **All four**: title + in-window setup, reward screens, rest stop scene, end screens |
| Asset format | **Hex text grids** (`0`-`F` per pixel), reviewed via a PNG preview tool |
| Split | **Codex: engine/UI/tests. Gemini: art/palette/fonts/art review.** Contracts frozen in phase 0 so both work in parallel |
| Shipping | **v6.0.0** (rework), then **v6.1.0, v6.2.0, v6.3.0**, each a GitHub release |

Not in scope unless the student asks: sound, mouse input, gear drawn on
the fighter sprites, gamepad.

### 2.1 Why 640x360 (browser and laptop budget)

The game draws in the container and reaches the student's browser through
Xtigervnc → noVNC. Measured in this devcontainer: the X desktop is
**1440x768 at 16-bit colour**, and it accepts any size up to 32768x32768
(RandR), so noVNC can resize it to match the browser tab.

| Canvas | Pixels | Scale in a 1280x720+ browser tab (13-15" laptops) | Scale at 1920x1080 | Verdict |
|---|---|---|---|---|
| 160x96 (today) | 15k | 8x, very blocky | 11x | too coarse |
| 320x180 | 58k | 4x | 6x | fine, but leaves detail on the table |
| **640x360** | **230k** | **2x** | **3x** | **most detail that stays crisp on laptops** |
| 960x540 | 518k | 1x (pixels too small to read as pixel art) | 2x | breaks on laptops |
| 1280x720 | 922k | 1x, and doesn't fit 1366x768 laptops | 1x | breaks on laptops, too much art |

Budget that keeps laptops safe:

- **CPU**: 640x360 is 0.9 MB per frame; a full software redraw at 60 ticks/s
  is about 14M pixel writes/s, a few percent of one core in C.
- **Streaming**: VNC sends only changed screen regions. The window is
  presented at **30 fps by default** (`ARENA_FPS=60` to raise it), and
  logic still ticks at 60/s. Big flat pixel-art areas compress well;
  constant full-screen motion (camera sway on every layer) is avoided.
- **`--lite` flag**: halves particles, turns off parallax sway and ambient
  crowd animation, presents at 20 fps. For older laptops or slow networks.
- **Tiny tabs**: below 1280x720 the game falls back to 1x (still crisp,
  just smaller); below 640x360 it downscales smoothly instead of cropping.
- **Colour depth**: run the desktop at 24-bit so the 32-colour palette is
  shown exactly. A test checks all 32 colours stay distinct after 16-bit
  (RGB565) rounding, so it still looks right if 16-bit is kept for speed.

---

## 3. Target layout (640x360)

Coordinates are a starting point. Codex puts every number in `layout.h` so
they're tuned in one place, never scattered as magic numbers.

```text
x=0                                                                   x=639
y=0   ┌───────────────────────────── arena (parallax) ────────────────┐
      │ ┌[⚔]CONAN────────Lv4┐                                         │
      │ │HP ▰▰▰▰▰▰▱▱▱  60/100│  opponent HUD  256x68 @ (16,16)         │
      │ │ST ▰▰▰▰▱▱      20/30│                    ┌──────┐             │
      │ └🔥────────────────┘                    │ opp  │ 96x96 front  │
      │                                         │ 96x96│ feet (472,192)│
      │                                     ~~~~platform rx88~~~~      │
      │   ┌──────────┐                                                │
      │   │  player  │128x128 back  ┌[★]MERLIN──────────Lv3┐           │
      │   │ 128x128  │ (72,140)     │HP ▰▰▰▰▰▰▰▱▱▱   55/80 │ player HUD│
      │   │          │              │MP ▰▰▰▰▰▱▱▱▱▱   25/40 │ 272x80    │
      │ ~~platform rx112~~          │XP ▪▪▪▪▪▫▫▫▫▫ ⚡       │ @(352,176)│
y=264 ├───────────────────────────────────────────────────────────────┤
      │┌ message / details 248x88 ┐┌ move cards 2x2, 180x40 each ────┐│
      ││Fireball  RARE            ││▶FIREBALL 🔥 25│ FROST SH. ❄ 12 ││
      ││25 MP  PWR 180            │├───────────────┼────────────────┤│
      ││Burns for 3 rounds.       ││ ZAP ⚡   18   │ LEECH RAY ♥ 16 ││
      │└──────────────────────────┘└──────────────────── ◀ 1/3 ▶ ─────┘│
y=359 └───────────────────────────────────────────────────────────────┘
```

With 180x40 cards there is room for a 16x16 effect icon, the full move
name in the body font, the cost, and a power pip row on each card.

- Up to 9 known moves: cards show 4 per page, `◀ ▶` / Q,E change page,
  number keys 1-9 still pick directly across pages.
- The player's sprite is cut off by the bottom panel (Pokemon style); the
  opponent never is.
- Outside move picking, the bottom panel is one full-width message box with
  typewriter text ("Merlin used Fireball!", "Critical hit!").

### 3.1 Pause / exit menu

Keys were the easiest option (mouse input is out of scope), so: **ESC or P
opens the menu** at any point in the battle window. Today ESC/Q ends the
fight at once; Q is now freed for card paging, so a stray key can't quit.
Closing the window with its X still ends the fight right away, like today.

```text
        ┌──────── PAUSED ────────┐       scene behind is dimmed with a
        │ ▶ 1  Resume            │       checkerboard dither (ink, 50%),
        │   2  Battle log        │       animations freeze
        │   3  End battle        │
        │   4  Quit game         │
        │                        │
        │  ESC: back             │
        └────────────────────────┘       centred window, 240x120
```

| Option | What it does |
|---|---|
| 1 Resume | Closes the menu (ESC again does the same) |
| 2 Battle log | Opens the battle log page (§3.2) for the fight so far; ESC returns to the menu |
| 3 End battle | Same result as ESC does today: the fight stops, results are saved, then the end sequence (§3.2) runs |
| 4 Quit game | Asks "Quit? 1 Yes  2 No"; Yes saves the fight like *End battle* and closes the window without the end sequence |

- **Number keys pick menu items while it is open**; they never reach the
  move cards underneath. Arrows/W/S + ENTER also work.
- The menu opens on top of whatever is on screen (move cards, skill offer,
  rest stop) and returns to exactly that state.
- It does not open during the end sequence; that has its own keys.

### 3.2 End sequence: banner → battle log

When the fight ends (knockout, nuke, *End battle*, or stalemate):

1. **Last hit plays out** (faint animation once phase 2 exists).
2. **Banner fades in**: a horizontal strip **the full 640px width, ~72px
   tall**, centred vertically, over a darkened scene. Text in the 12x12 title
   font at 3x (36px letters), outlined.
   - Player won: **YOU WON** (gold strip, cream text).
   - Player lost: **YOU LOST** (crimson strip, cream text).
   - Auto-battle: **MERLIN WINS** (winner's name, class colour strip).
   - Draw / stalemate: **DRAW** / **STALEMATE** (slate strip).
   - Fade is done with ordered (Bayer 4x4) dithering, 8 steps, so it stays
     pixel art without needing alpha blending: ~0.5 s in, ~1.5 s hold,
     ~0.5 s out. ENTER/SPACE skips to the log.
3. **Battle log page** fills the window: a cream text window with the whole
   fight, one line per event, newest at the bottom, auto-scrolled to the end.

```text
┌─────────────────────────── BATTLE LOG ───────────────────────────┐
│ MERLIN (Mage Lv3)  vs  CONAN (Warrior Lv4)       Colosseum        │
├───────────────────────────────────────────────────────────────────┤
│ Round 1                                                           │
│   Merlin used Fireball. CRIT! Conan takes 48.                     │
│   Conan used Heavy Strike. Merlin dodged.                         │
│ Round 2                                                           │
│   Merlin used Ember Lash. Conan takes 22 and is burning (3).      │
│   Conan burns for 6.                                              │
│ ...                                                               │
│ Round 9                                                           │
│   Conan used Shield Bash. Merlin takes 31 and faints.             │
├───────────────────────────────────────────────────────────────────┤
│ YOU LOST  ·  9 rounds  ·  dealt 212  ·  taken 240  ·  +140 XP     │
│ ↑↓ scroll   PgUp/PgDn page   ENTER continue   ESC quit            │
└───────────────────────────────────────────────────────────────────┘
```

- Lines come from the battle events (§4.6) turned into sentences by one
  function, `log_line_for_event()`, so the window log, the in-battle message
  box and the pause-menu log all read the same. Round headers use the title
  font; lines use the body font; crits in red, heals in green, burn in orange.
- The log is kept in a growable array in the window code (like `growLogs`).
  `results.csv` / `rounds.csv` don't change.
- ENTER continues: to the stalemate tea party in the terminal (as today,
  until 4.5 moves it in-window), or closes the window and prints the usual
  terminal report. From v6.3.0, ENTER goes on to the XP/reward end screens.

---

## 4. Contracts (frozen in phase 0)

Both agents build against these. Changing one needs an issue and both
agents' sign-off.

### 4.1 Master palette: `sprites/palette.txt`

32 lines, `index RRGGBB name`. Index numbers never change once v6.0.0
ships (sprites refer to them). Gemini may tune hex values in phase 0.

| # | Name | Hex | # | Name | Hex |
|---|---|---|---|---|---|
| 0 | ink | 181C26 | 16 | gold-dark | A06C1C |
| 1 | charcoal | 2E3240 | 17 | gold | E8B43C |
| 2 | slate | 4A5064 | 18 | butter | F8E07C |
| 3 | steel | 7A8299 | 19 | skin-dark | A8684C |
| 4 | silver | B4BCCC | 20 | skin | E0A07C |
| 5 | white | F4F4F0 | 21 | skin-light | F4CCA8 |
| 6 | cream | ECE8D6 | 22 | leather-dark | 4C3024 |
| 7 | parchment | CFC6A4 | 23 | leather | 7C5034 |
| 8 | navy | 1E2A5C | 24 | wood | A87850 |
| 9 | royal | 3454B4 | 25 | forest | 1C4C34 |
| 10 | sky | 5C94E8 | 26 | green | 3C8C4C |
| 11 | ice | A8D4F8 | 27 | leaf | 74C05C |
| 12 | blood | 6C1C24 | 28 | lime | B4E07C |
| 13 | crimson | B42C34 | 29 | plum | 3C2460 |
| 14 | red | E8504C | 30 | violet | 7C48B4 |
| 15 | orange | F08C30 | 31 | orchid | C08CE8 |

Fixed meanings: HP high/mid/low = 27/18/14; mana = 10; stamina = 15;
XP = 17. Rarity: Common 4, Uncommon 27, Rare 10, Epic 30, Legendary 17.
UI window = 6 fill, 0 ink border, 7 inner shade, 17 corner studs.

### 4.2 Sprite file: `sprites/<group>/<name>.txt`

```text
# mage back view, idle frame 0
size 128 128
pal 0 8 9 10 11 17 18 20 21 19 0 0 0 0 0 0
anchor 64 127
0000000000000000000000000000000000000000000000000000000000111111...
...128 rows of 128 hex digits...
```

- `size W H`: up to 256x256 per frame (arena layers use tilemaps instead).
- `pal`: 16 master indices for local digits `0`-`F`. **Local `0` is always
  transparent** (the value given for it is ignored).
- `anchor X Y`: the pixel placed at the draw position (feet for fighters,
  centre for VFX). Default `0 0`.
- `#` lines and blank lines are ignored. Any other malformed line → load fails
  with a message naming file and line.

### 4.3 Animation manifest: `sprites/<group>/anim.txt`

```text
# name   frames  ticks_per_frame  loop
idle     4       10               loop
attack   4       5                once
hit      2       6                once
faint    3       8                hold
victory  2       12               loop
```

Frames load from `<group>/<name>_<i>.txt`. 60 ticks = 1 second.

### 4.4 Tiles and tilemaps (arenas, rest stop, title)

- `arenas/<arena>/tiles.txt`: a sprite file whose height is a multiple of
  32; each 32x32 block is one tile, numbered left-to-right, top-to-bottom.
- `arenas/<arena>/layer_<n>.map`: `size 20 12`, then rows of 2-char tile
  ids (`..` = empty). Layer 0 is the sky (may be a gradient spec instead:
  `gradient <top-index> <bottom-index> dither`).
- `arenas/<arena>/arena.txt`: layer list with parallax factors, prop
  placements (`prop torch 40 60 anim=flicker`), platform sprites, and
  palette cycles (`cycle 14 15 18 speed=8` for torches/lava/water).

Full 640x360 backgrounds are **not** authored as one giant grid: tiles +
maps keep each file small enough to get right.

### 4.5 Fonts: `fonts/small5x7.txt`, `fonts/body6x10.txt`, `fonts/title12x12.txt`

One block per glyph: `char A` then rows of `.` and `#`. All printable ASCII
32-126. Codex's loader reports missing glyphs; a test checks all 95 exist in each font.
The body font has a 2-row descender area (g, j, p, q, y) inside its 10 rows.

### 4.6 Battle events (Codex, `events.h`)

Game logic emits events; the window turns them into animation. Text mode
passes no sink, so terminal output and `tests/ui/` goldens don't change.

```c
typedef enum { EV_MOVE_USED, EV_MISS, EV_DODGE, EV_HIT, EV_CRIT,
               EV_BURN_APPLIED, EV_BURN_TICK, EV_STUNNED, EV_STUN_SKIP,
               EV_LIFESTEAL, EV_REST, EV_LEVEL_UP, EV_SKILL_LEARNED,
               EV_GEAR_EQUIPPED, EV_NUKE, EV_FAINT } EventType;

typedef struct { EventType type; char actor; char target;
                 int amount; int moveId; } BattleEvent;

void events_set_sink(EventQueue *q);   // NULL = off (text mode)
void events_emit(BattleEvent e);
```

### 4.7 UI widget API (Codex, `ui.h`)

`ui_window(fb, x, y, w, h, style)` (9-slice frame from a sprite),
`ui_bar(...)` (segmented, colour by percentage, lagging drain segment),
`ui_icon(fb, IconId, x, y)`, `ui_text(fb, Font, x, y, str, color, flags)`
(shadow / outline / centre / wrap width), `ui_card(...)`,
`ui_cursor(...)`. Screens draw only through these, so art changes don't
touch screen code.

Added for §3.1–3.2: `ui_dim(fb, level)` (dithered darken of the whole
frame, level 0-8), `ui_banner(fb, y, h, style, text, level)` (full-width
strip, dither-faded by level), `ui_scroll_text(...)` (window of wrapped,
coloured lines with a scroll offset and scrollbar).

---

## 5. Phases

Each numbered item is one GitHub issue → one branch → one PR. **C** = Codex,
**G** = Gemini. Items in a phase with no arrow between them run in
parallel.

### Phase 0: foundations (lands inside v6.0.0)

| # | Owner | Issue | Done when |
|---|---|---|---|
| 0.1 | C | Create `v6.0.0/` from `v5.4.0/` (old folder → `older-versions/`); update README, CHANGELOG, CI paths | `./build.sh` passes in `v6.0.0/` |
| 0.2 | C | 640x360 canvas, `SDL_WINDOW_FULLSCREEN_DESKTOP`, `SDL_RenderSetLogicalSize` + `SDL_RenderSetIntegerScale` (smooth downscale below 640x360), follows live desktop resizes, F11, `--windowed`, 60 ticks/s logic, `ARENA_FPS` (default 30) presentation, `--lite` | Crisp 2x at a 1280x720 tab, 3x at 1920x1080, 1x at 1366x768; `ARENA_GFX_FRAMES` CI run still works with the dummy driver |
| 0.9 | C | Browser setup: devcontainer desktop at 24-bit (`VNC_RESOLUTION`, check the desktop-lite feature honours it), README link `http://localhost:6080/vnc.html?autoconnect=true&resize=remote`, Fluxbox fullscreen check, RGB565 palette test | Opening the link fills the tab, resizing the tab resizes the game, pixels stay square |
| 0.3 | C | `palette.c` + `sprite4b.c` loader/blitter (palette remap, flip, flash-to-colour, silhouette), anim manifest loader | Unit tests for every format rule in §4.2–4.3, including bad files |
| 0.4 | C | `tools/pixview.py` (stdlib only): renders any sprite/anim/tilemap/font file to a scaled PNG or contact sheet | `python3 tools/pixview.py sprites/mage/back` writes a sheet of every frame |
| 0.5 | C | Snapshot harness: `tests/test_snapshots.c` renders fixed, seeded game states to `build/snapshots/*.ppm`, compares CRCs in `tests/golden/snapshots.txt`; `--update-golden` rewrites them | A changed pixel fails CI with the state name |
| 0.6 | C | `tests/test_assets.c`: loads every file under `sprites/`, `arenas/`, `fonts/`; checks sizes, hex digits, palette range, frame counts vs manifests | Broken art fails `./build.sh` |
| 0.7 | C | Event stream (§4.6) emitted from `turn.c`, `combat.c`, `rest.c`, `gear.c`, `xp.c` | Tests check event order for a seeded round; `tests/ui/` goldens unchanged |
| 0.8 | C | Split `present_sdl.c` into `app.c` (loop, input), `screen_battle.c`, `layout.h` before parallel work starts | No behaviour change; reduces merge conflicts |
| 0.A | G | Final 32-colour palette + `Agents/art-bible.md` (rules in §7) | Student approves a swatch sheet PNG |
| 0.B | G | **Placeholder** art at final sizes for everything in v6.0.0 (flat silhouettes are fine) | Codex is never blocked on art |

### Phase 1: battle screen → **v6.0.0**

| # | Owner | Issue | Done when |
|---|---|---|---|
| 1.1 | C | Font loader + `ui_text` (shadow, outline, wrap, centre) | Tests: widths, wrap, missing glyph |
| 1.2 | C | `ui.c` widget kit (§4.7) | Snapshot per widget |
| 1.3 | C | HUD panels: names, class icon, LV badge, HP colour bands, numbers, resource bar, XP strip, status icons | Snapshot at full / half / low HP; burn + stun icons visible |
| 1.4 | C | Move cards: 2x2 pages, cursor (arrows/WASD/ENTER), number keys, greyed unaffordable, details in message box | Keyboard tests via injected SDL events |
| 1.5 | C | Skill and gear offers + rest-stop choice drawn as cards (interim; full screens in phase 4) | All v5.4.0 window flows still reachable |
| 1.6 | C | Battle renders back/front views by player side, platforms, one static arena | Snapshot for player = Mage, Warrior, auto |
| 1.A | G | Fonts: `small5x7`, `body6x10`, `title12x12`, all 95 glyphs each | Asset test passes; pixview sheet reviewed |
| 1.B | G | UI kit art: window 9-slice (3 styles: normal, highlighted, disabled), 5 rarity card frames, cursor (2 frames), icons 16x16 (see §6) | Codex swaps placeholders with no code change |
| 1.C | G | Fighters, idle_0 only: mage back 128, mage front 96, warrior back 128, warrior front 96 | Student approves the 4 frames |
| 1.D | G | Colosseum arena, static (tiles + 3 layers + 2 platforms) | Snapshot reviewed |
| 1.7 | C | Pause / exit menu (§3.1): ESC/P opens it, number keys or arrows + ENTER, Resume / Battle log / End battle / Quit with confirm; Q no longer quits | Injected-key tests: each option; menu numbers never play a move; state restored after Resume |
| 1.8 | C | End sequence (§3.2): dithered fade banner (YOU WON / YOU LOST / name WINS / DRAW / STALEMATE), then the scrollable battle log page built from events | Snapshots at fade steps 0/4/8 and of the log; test the text of a seeded fight's log; ENTER/SPACE skip works |
| 1.E | G | Banner art: full-width strip ends/edge trim in 4 styles (gold, crimson, class colour, slate), pause-menu window style, scrollbar + up/down arrows | Approved in a snapshot |

**Release gate v6.0.0:** full battle playable in fullscreen, pause menu and
end banner + battle log working, all old tests +
new snapshot/asset tests pass, before/after screenshots in the PR.

### Phase 2: animation + combat VFX → **v6.1.0**

| # | Owner | Issue | Done when |
|---|---|---|---|
| 2.1 | C | Animation player (per fighter state machine: idle→attack→idle, hit, faint, victory) | Tests: frame index at tick N |
| 2.2 | C | **Battle sequencer**: turns a round's events into a timeline (attacker anim → projectile → impact → number → HP drain → message); input waits until done; SPACE/ENTER skips; speed setting 1x/2x | Seeded round produces the same timeline every run |
| 2.3 | C | Floating numbers (`-24`, `CRIT!`, `MISS`, `DODGE`, `+12` heal) with title font, outline, rise + fade | Snapshot mid-popup |
| 2.4 | C | HP bar drain with lagging white/red segment; resource bars animate too | Test bar width over ticks |
| 2.5 | C | Hit flash (palette → white 2 frames), knockback nudge, screen shake (crit, nuke, Earthshaker/Titan Fall); a `--reduce-motion` flag disables shake | Snapshot + flag test |
| 2.6 | C | Particle system: fixed pool, seeded RNG, emitters from §6 VFX list; projectiles travel between anchor points | No allocations per frame; deterministic snapshots |
| 2.7 | C | Status overlays: flames on burning fighter, stars circling stunned, green motes on lifesteal | Visible for the effect's whole duration |
| 2.A | G | Remaining fighter frames: 4 views × 15 frames = 60 | Contact sheets approved |
| 2.B | G | VFX sheets (§6) + `sprites/vfx/moves.txt` mapping each of the 30 moves to projectile / impact / particle colours | Every move has a mapping (asset test checks) |

### Phase 3: arenas → **v6.2.0**

| # | Owner | Issue | Done when |
|---|---|---|---|
| 3.1 | C | Tilemap renderer, parallax layers (camera sway + shake offset per layer), dithered gradient skies | Snapshot per arena |
| 3.2 | C | Ambient animation: animated props, palette cycling, drifting clouds, crowd bob | Runs at 60 fps without frame drops |
| 3.3 | C | Arena choice: seeded random, or by highest fighter level (1-2 Colosseum, 3-4 Forest, 5-7 Forge, 8+ Castle) | Test the rule |
| 3.A | G | Finish **Sunlit Colosseum** (banners, torches, crowd, sand floor) | Approved |
| 3.B | G | **Forest Ruins** (mossy pillars, fireflies, swaying canopy) | Approved |
| 3.C | G | **Volcanic Forge** (lava with palette cycle, embers, anvils) | Approved |
| 3.D | G | **Moonlit Castle** (night sky, stars twinkle, windows flicker, fog) | Approved |

### Phase 4: screens → **v6.3.0**

| # | Owner | Issue | Done when |
|---|---|---|---|
| 4.1 | C | Screen state machine: title → setup → battle → rewards → rest → end | Each screen reachable in a scripted test |
| 4.2 | C | In-window setup: name entry (`SDL_TEXTINPUT`), stat steppers with limits from `battle.c`, side picker with class portraits. Terminal prompts stay for `--no-gfx`. `ARENA_AUTOSETUP=1` skips setup for CI | CI runs the window headless end to end |
| 4.3 | C | Reward screens: level-up banner + stat increases, skill offers as large cards, gear drop with item art and slot compare (old vs new) | Snapshots |
| 4.4 | C | Rest stop: campfire scene (heal animation) / side battle vs monster using the battle sequencer | Damage carries over like today |
| 4.5 | C | End screens after the 1.8 banner + log: XP bar filling, level-ups, bonus tally; tea party in-window (pick a cup) | No more terminal hand-off after the window opens |
| 4.A | G | Title: logo lettering (~400x96), backdrop, menu frame | Approved |
| 4.B | G | Setup: class portraits 96x96 (bust), stepper arrows | Approved |
| 4.C | G | 20 gear icons 32x32 (one per item in `gear.c`), level-up banner, reward card large frames | Approved |
| 4.D | G | Rest stop: campfire scene tiles + fire anim; 5 monsters at 96x96 (Slime, Goblin, Dire Wolf, Ogre, Wyvern), each idle 2 / hit 1 / faint 2 | Approved |
| 4.E | G | Victory/defeat backdrops, tea party table with 2 cups + poison reveal | Approved |

---

## 6. Asset list

| Group | Items | Size | Frames |
|---|---|---|---|
| Fighters | mage back, mage front, warrior back, warrior front | 128 / 96 | 15 each = **60** |
| Monsters | slime, goblin, dire wolf, ogre, wyvern | 96 | 5 each = 25 |
| Portraits | mage, warrior | 96 | 2 |
| Icons 16x16 | class ×2, HP, MP, ST, XP, burn, stun, lifesteal, no effect, slot weapon/armor/trinket, lock, arrow ◀▶, star (rarity) | 16 | ~18 |
| Gear icons | all 20 pieces | 32 | 20 |
| UI | window 9-slice ×3 styles, rarity card frame ×5, cursor ×2, LV badge, HP bar caps | varies | ~15 |
| VFX | fire bolt, frost shard, spark/lightning, void orb, drain motes, slash arc ×3, impact star, crit burst, stun stars, burn flames, heal sparkle, nuke blast | 16–128 | 3–8 each, ~70 |
| Arenas | 4 × (tileset, 3–4 layers, 2 platforms, 3+ props) | tiles 32 | — |
| Screens | logo, rest camp, tea table, victory/defeat banners | varies | ~10 |
| Fonts | small 5x7, body 6x10, title 12x12 | — | 285 glyphs |

---

## 7. Art bible (Gemini expands this in 0.A)

- **Light from the top-left.** Every shading ramp: shadow, base, highlight;
  at most one extra tone. No pillow shading (darkening every edge evenly).
- **Outline**: 1px ink (`0`) on the silhouette; inner lines use the darkest
  tone of the region, not ink. Selective outline (lighter on the lit side)
  allowed on sprites 64x64 and up (all fighters and monsters).
- **Readability first**: each fighter must be recognisable as a solid
  silhouette at 1x. Mage = pointed hat, staff with glowing gem, flowing robe.
  Warrior = horned/crested helm, sword, round shield, plate shoulders.
- **Back vs front views** must match: same colours, same props in the same
  hands (mirrored correctly).
- **Dithering**: only checkerboard, only in skies, large gradients and
  shadows on the ground, and sparingly for cloth/metal texture on 96px+
  sprites. Never on sprites smaller than 64x64.
- **No orphan pixels** (single pixels of a colour with no neighbour of the
  same colour) except intentional sparkles.
- **Animation**: idle moves at most 4px; attack frames show anticipation →
  action → follow-through; hit frame leans away from the attacker.
- UI: cream windows, ink border, gold corner studs, 1px inner shadow.

### How Gemini makes grids reliably

1. **Draw big sprites at half size first.** Make a 64x64 (or 48x48) version:
   silhouette with one digit, then the 3-tone ramp, then outline. Get that
   approved, then run `tools/art/scale2x.py` (Scale2x/EPX, keeps edges
   smooth instead of blocky) to reach 128x128 (or 96x96), then hand-add the
   detail only the big size can hold: faces, rivets, cloth folds, gem
   glints, hair strands. Writing 128 rows of 128 digits from scratch is
   where LLM-drawn art goes wrong.
2. Generator scripts are allowed (`tools/art/*.py`, e.g. to mirror, recolour
   or draw a base shape), but the committed `.txt` is the source of truth
   and gets hand-finished.
3. **Render every file with `tools/pixview.py` and look at the PNG before
   committing.** Check row lengths, symmetry, and the silhouette test.
4. Post the contact sheet PNG in the PR so the student sees it.

---

## 8. How the two agents work together

- **Phase 0 is Codex-first** (0.1–0.8), with Gemini's palette and placeholders
  in parallel. After phase 0, Codex works on code issues and Gemini on art
  issues of the same phase at the same time.
- **Placeholders never block**: Codex ships with placeholder art; Gemini's
  PR replaces files with no code change. If art needs a new field, open a
  contract-change issue (§4).
- **Cross-review**: Gemini reviews Codex's PRs for how it looks (snapshot
  PNGs); Codex reviews Gemini's PRs for format (asset test, sizes, anchors).
  Reviews only; the student merges (`Agents/MERGING.md`).
- **File ownership** to avoid conflicts: Codex touches `*.c`, `*.h`,
  `tests/`, `tools/pixview.py`, build files. Gemini touches `sprites/`,
  `arenas/`, `fonts/`, `tools/art/`, `Agents/art-bible.md`. Snapshot golden
  CRCs: whoever's PR changes pixels updates them in that PR.
- **Every PR**: before/after screenshot (snapshot harness → PNG), `./build.sh`
  green, `Closes #N`, short body per `Assignments/CLAUDE.md`, 📘 Concepts
  comment, trailer `Co-authored-by: Codex <noreply@openai.com>` or the
  matching Gemini trailer from `AGENTS.md`.
- **Version folders**: v6.0.0 is created in 0.1. Each later minor version
  (6.1.0, 6.2.0, 6.3.0) starts with a folder-bump PR proposed to the student
  first, per the versioning rules.

## 9. Risks

| Risk | Mitigation |
|---|---|
| LLM-drawn grids come out lopsided or noisy (worse at 128x128) | Half-size first + Scale2x + hand detail, mandatory pixview check, student approves 1.C before the other 60 frames |
| `present_sdl.c` merge conflicts | Split it in 0.8 before parallel work |
| Animation breaks seeded replays | Sequencer only *displays* events; game logic still runs in one step, same RNG order. Tests compare seeded results with/without the window |
| Fullscreen on noVNC (Fluxbox) is odd | `--windowed` flag; document in README. Test both |
| Browser stream stutters on a laptop or slow Wi-Fi | 30 fps default, `--lite`, no full-screen camera sway by default; measure CPU of `Xtigervnc` + `websockify` during a fight in 0.9 |
| noVNC local scaling blurs pixels | README link uses `resize=remote` so the desktop matches the tab 1:1 and the game does the (integer) scaling itself |
| CI has no display | Dummy driver + `ARENA_GFX_FRAMES` + `ARENA_AUTOSETUP`; pixel checks via the snapshot harness, not the window |
| Assets missing at runtime | `test_assets.c` in CI; game falls back to placeholder magenta box and logs the path instead of exiting |
