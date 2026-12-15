# Arena Battle

A Mage vs Warrior battle game in C (the CS36 case study). You name both
fighters and type their stats, then play one side (or watch an
auto-battle): each round you pick a spell or attack from a menu and the
AI answers, with accuracy, dodges and crits, until one resigns. After
each round both fighters may be offered new skills (Common to
Legendary) that hit harder or burn, stun or drain. Damage earns XP
(plus a win bonus); levels raise base stats and are saved with learned
skills in `profiles.csv`, so a fighter with the same name comes back
stronger next battle. Every 5 rounds there's a rest stop: rest to heal
30% and refill mana/stamina, or fight a quick side battle against a
monster for XP (damage carries over; you retreat before it can knock you
out). Levels open gear slots (weapon at 3, armor at 5, trinket at 8);
gear drops like skills, adds power, defence or crit, and is saved in
your profile. A stalemate ends in a
poisoned tea party. Every battle is saved to CSV with a running
bonus-point tally. Since v4.0.0 the fight plays in an SDL2 window with
2-bit pixel sprites.

The code lives in the newest version folder, currently [`v6.4.0/`](v6.4.0/).
What changed in each version: [`CHANGELOG.md`](CHANGELOG.md).

## ⚠️ Set the display first (super important)

The game window needs a display. In **every new terminal**, run this before
playing, or `./arena` stops with "No display found":

```bash
export DISPLAY=:1
./arena --windowed
```

Then open [noVNC](http://localhost:6080/vnc.html) and click **Connect**;
the game shows up there, not in the terminal.
Step-by-step guide and troubleshooting: [`v6.4.0/README.md`](v6.4.0/README.md).

## Playing through noVNC

Open [the remote desktop](http://localhost:6080/vnc.html?autoconnect=true&resize=remote)
in a browser tab. Set the desktop-lite container environment to
`"VNC_RESOLUTION": "1440x768x24"` and rebuild for 24-bit colour.
Use browser zoom 100%. Remote resizing lets SDL choose the largest whole zoom
that fits a 640×360 canvas (2× at 1366×768, 3× at 1920×1080). Smaller tabs
use 1× and then smooth downscaling. F11 toggles fullscreen in Fluxbox.
If the browser intercepts F11, start with `./arena --windowed`.

The simulation ticks at 60 Hz. Presentation defaults to 30 fps.
Use `ARENA_FPS=60 ./arena` for 60 fps or `./arena --lite` for 20 fps.

## Build, run, test

From `v6.4.0/`:

```bash
./build.sh                 # build ./arena, then run every test (exits non-zero on failure)
make                       # build ./arena only
make test                  # build and run every test
make clean                 # remove ./arena and test binaries

./arena                    # play in an SDL2 window (default)
./arena --no-gfx           # play in the terminal (--text also works)
./arena history            # show every saved battle as tables
ARENA_SEED=42 ./arena --no-gfx   # same seed = same fight
```

- **Graphics mode** needs SDL2 (`sudo apt-get install libsdl2-dev`).
  Without it `./arena` prints an error and exits; use `--no-gfx`.
  Stats and your side are typed in the terminal first, then the window
  opens: number keys pick a move (or a new skill or piece of gear, 0
  skips; or 1/2 at a rest stop) from the text box, SPACE/ENTER plays a
  round when there's nothing to pick (auto-battle, or out of
  mana/stamina), ESC/Q or closing the window ends the fight.
  Sprites load from `./sprites`, so run it from `v6.4.0/`.
- `ARENA_GFX_FRAMES=<n>` closes the window after n frames (CI uses it with
  `SDL_VIDEODRIVER=dummy`).
- Each game appends to `results.csv` and `rounds.csv` in the current
  directory, and updates `profiles.csv` (one row per name + class:
  `name,class,level,xp,skills,gear`; rows from older versions still load).

## Files in `v6.4.0/`

| File | What it does |
|---|---|
| `main.c` | Parses arguments, seeds `rand()`, runs one battle, saves it |
| `battle.c/.h` | Fighter structs, stat prompts, rounds, battle report |
| `combat.c/.h` | Accuracy, dodge, crits, death, stalemate/tea party, nuke, log growth |
| `moves.c/.h` | Move table (cost, power, rarity, effect), known moves, the AI's move choice |
| `turn.c/.h` | Side picker, move menu, playing a move, effects, learn menu, stamina |
| `xp.c/.h` | XP thresholds, level ups, the `Lv 3 [###-------] 140/300 XP` bar |
| `profile.c/.h` | `profiles.csv`: load/save level, XP and skills per name + class |
| `gear.c/.h` | Gear table, slots by level, offers, equipping (bonuses on/off) |
| `rest.c/.h` | Rest stop every 5 rounds: rest, or a side battle vs a level-scaled monster |
| `skills.c/.h` | Rarity chances, rolling skill offers, the AI's pick |
| `logs.c/.h` | CSV logging, bonus tally, `arena history` tables |
| `gfx.c/.h` | Software framebuffer and raster primitives |
| `sprite2b.c/.h` | 2-bit (4-color) sprite loader and blitter |
| `scene.c/.h` | Battle scene: background, bobbing fighters, HP/mana/stamina bars, text box |
| `font.c/.h` | 3x5 pixel font for the window's text box |
| `present_sdl.c/.h` | SDL2 window: shows the scene, the move menu, plays rounds |
| `present_ppm.c/.h` | Saves a framebuffer as a PPM image (tests, snapshots) |
| `sprites/` | `<class>/idle.txt` sprite grids |
| `tests/` | `test_*.c` unit tests; `ui/` terminal golden tests |
| `build.sh`, `Makefile` | Two ways to build and test (same flags and sources) |

## Version folders

Only the newest `vX.Y.Z/` folder is worked on; older ones move to the
gitignored `older-versions/` and stay on GitHub as releases. Rules for
bumping MAJOR/MINOR/PATCH: see "Versioning" in [`AGENTS.md`](../../AGENTS.md).

## Important

Note for this i used: git config status.showUntrackedFiles no
(so use `git status -uall` to see new files).
