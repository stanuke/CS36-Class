# Changelog

All notable changes to Arena Battle. Format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions follow
`vX.Y.Z` (see "Versioning" in [`AGENTS.md`](../../AGENTS.md)). Each version
is a GitHub release tagged with its folder name.

## [v6.4.0] - Unreleased

MINOR: two-player (hotseat) mode (#165).

### Added
- Terminal: `(t)wo players` at the side prompt; both fighters pick moves, skills, gear and rest stops from the menus (#165).
- Window: a fourth "Versus" card on the side picker; the mage picks first (hidden), then the warrior, then the round plays (#165).
- Each side's level-ups, offers and rest stops come up for that side in turn; the camera turns to whoever is picking (#165).
- `test_two_player.c` and a scripted two-player terminal game (`tests/ui/input8.txt`) (#165).

## [v6.3.0] - 2026-12-14

MINOR: the whole game in the window, and the pixel art pack.

### Added
- Gemini's art pack: 32-colour palette, three bitmap fonts, 128/96px idle fighters, UI kit and icons, Colosseum tiles and platforms (from #146).
- Screen flow title -> setup -> battle -> rewards -> rest -> end (#97).
- In-window setup: names, stat steppers, side picker; `ARENA_AUTOSETUP=1` plays headless for CI (#98).
- Level-up banner, large skill cards and gear compare (#99).
- Campfire rest scene and side battles on the battle sequencer, same dice order as the terminal (#100).
- In-window tea party, XP bars filling and the bonus tally after the battle log (#101).

### Fixed
- A player mage's rest stop no longer rolls the AI warrior's side battle first, so the window matches the terminal's dice order (#100).

## [v6.2.0] - 2026-12-14

MINOR: arenas (#90-#92).

### Added
- Layered arena tilemaps (`arena.c`): 32x32 tiles, `.map` layers, dithered gradient skies, parallax, and a built-in Sunlit Colosseum until arena art lands (#90).
- `test_assets` reads `.map` and `arena.txt` with their own parsers; `pixview` writes into `build/pixview/` by default (#90).
- Ambient scenery from the tick: palette cycles, torches, banners, clouds, crowd wave; `--lite` turns the motion off (#91).
- Arena by highest fighter level (1-2 Colosseum, 3-4 Forest, 5-7 Forge, 8+ Castle) or `--random-arena`, seeded apart from the game's rolls (#92).

## [v6.1.0] - 2026-12-14

MINOR: animation and combat feedback (#81-#87).

### Added
- Fighter animation player by tick: idle, attack, hit, faint, victory, with the idle bob (#81).
- Round playback: attacker, projectile, impact, number, HP drain and message in order, without rerolling; SPACE/ENTER skips, F toggles 1x/2x (#82).
- Floating damage, crit, miss, dodge and heal numbers (#83); sliding HP and resource bars with a lag segment (#84).
- Hit flash, knockback and screen shake, `--reduce-motion` to turn the shake off (#85).
- Projectiles and a fixed-pool particle system per move, `--lite` halves it (#86).
- Burn, stun and lifesteal overlays for the whole effect (#87).

## [v6.0.0] - 2026-12-14

Major rework of the SDL2 battle screen. See the [pixel UI plan](../../Agents/pixel-ui-plan.md).

## [v5.4.0] - 2026-12-13

MINOR: gear slots unlocked by level (#35, last part of epic #36).

### Added
- 20 pieces of gear (`gear.c`) in 3 slots and the 5 rarity tiers:
  class weapons (+power, +crit at Rare and up), armor (+defence) and
  trinkets (+crit). Weapon opens at level 3, armor at 5, trinket at 8 (#35).
- After each round, gear for open slots is offered like skills (same
  tier chances, up to 3); the player equips 1 or skips, the AI takes the
  biggest upgrade over what it wears (#35).
- Equipping swaps bonuses: the old piece's come off, the new one's go
  on (`equipGear`) (#35).
- Weapon/Armor/Trinket rows in the stats table; gear menu in the window
  (keys 0-9) (#35).
- `profiles.csv` gains a `gear` column; rows and headers from v5.2.0 and
  v5.3.0 still load (#35).
- Golden 7: a level-8 warrior with saved gear swaps its weapon mid-fight.

## [v5.3.0] - 2026-12-13

MINOR: a rest stop every 5 rounds (#34, part 4 of epic #36).

### Added
- After rounds 5, 10, 15, ...: `1) Rest` heals 30% of max HP and refills
  mana/stamina; `2) Side battle` fights a monster scaled to the
  fighter's level (Slime, Goblin, Dire Wolf, Ogre, Wyvern, with ASCII
  art) for `50 x level` XP. Damage carries over; losing gives no XP
  (`rest.c`) (#34).
- A fighter retreats from a side battle before dropping under 25% HP (and
  never to `RESIGN_HEALTH`), so a side battle can't end the main fight.
- The AI rests under 40% HP, otherwise side-battles (#34).
- The mage keeps `maxMana` (with level bonuses) for the refill (#34).
- Window: rest stop menu in the text box, keys 1/2 (#34).

### Changed
- `test_edge_cases.c`'s long-battle test uses 3000 HP fighters: XP from
  side battles now levels them up and ends 800-HP fights early (#34).

## [v5.2.0] - 2026-12-13

MINOR: XP, levels and saved character profiles (#33, part 3 of epic #36).

### Added
- XP = damage dealt each round, plus `25 x level` for a win; the next
  level needs `100 x level` XP, and one gain can jump several levels
  (`xp.c`) (#33).
- Level ups raise base stats (mage: +10 HP, +10 mana, +2 spell power,
  +1 defence; warrior: +12 HP, +2 attack, +1 defence) and are announced.
- `Lv 3 [####------] 140/300 XP` bars every round; `LVn` above the HUD
  panels in the window (#33).
- `profiles.csv` (`name,class,level,xp,skills`, gitignored): loaded after
  character creation, saved at the end; unknown skills, broken lines and
  a missing file are handled (`profile.c`) (#33).
- UI tests can start from a saved `profileN.csv` and print the saved
  `profiles.csv` at the end (#33).

## [v5.1.0] - 2026-12-13

MINOR: learnable skills with rarity tiers (#32, part 2 of epic #36).

### Added
- 30 skills (3 per tier per class) in the move table, with rarity
  Common/Uncommon/Rare/Epic/Legendary and an effect: burn (20% of the hit
  for 3 rounds), stun (skip the next move; can't be stunned two rounds
  running) or lifesteal (heal 50% of the damage) (#32).
- After each round each tier shows up with its chance (40/20/8/3/1%);
  up to 3 offers, rarest first. The player learns 1 or skips (`0`), the
  AI takes the rarest/strongest (`skills.c`) (#32).
- Menus show rarity and effect, e.g. `[RARE] Frost Lance ... stun`; the
  window shows offers in its text box (#32).
- Fighters keep their starting health (`maxHealth`) and a `Status`
  (burn, stun) shown as `[burning]` / `[stunned]` (#32).

### Changed
- A fighter knows at most 9 moves (number keys 1-9) (#32).

## [v5.0.0] - 2026-12-13

MAJOR: the game is turn-based; the player picks moves instead of
watching an auto-battle (#31, first part of epic #36).

### Added
- Side picker after character creation: play the mage, the warrior, or
  `a` for the old auto-battle (#31).
- Move table (`moves.c`): Arcane Bolt (10 mana), Fireball (25 mana,
  180%), Swing (free), Heavy Strike (20 stamina, 160%). A numbered menu
  shows cost and damage; bad or unaffordable picks re-prompt (#31).
- AI picks its strongest affordable move (`aiChooseMove`) (#31).
- Warrior stamina (50 max, +10 per round), shown in the stats table and
  as an orange bar in the window (#31).
- SDL2 window: bottom text box with a 3x5 pixel font (`font.c`); number
  keys pick moves (#31).

### Changed
- Stalemate counts every known move (stamina refills; mana doesn't) (#31).
- A stalemate in the window now goes to the tea party in the terminal
  after the window closes (#31).
- `simulateRounds()` and `teaParty()` take the player's side (#31).

### Fixed
- The window passed two `randomRoll()` calls as arguments of one call, so
  the same seed could replay a different fight on another compiler; text
  and window now share `mageTurn()`/`warriorTurn()` (#31).

## [v4.0.0] - 2026-12-13

MAJOR: the default way to play changed (an SDL2 window instead of the
terminal). Lands as one stack: #25, #26 and #27 must merge together so
`main` goes straight from v3.1.0 to v4.0.0.

### Added
- C17 software framebuffer and clipped raster primitives (`gfx.c`), a PPM
  snapshot writer (`present_ppm.c`) and a 2-bit sprite loader/blitter
  (`sprite2b.c`) with mage and warrior idle sprites (#25).
- Battle scene with a background, bobbing fighters and HP/mana bars
  (`scene.c`) (#26).
- SDL2 window presenter (`present_sdl.c`): SPACE/ENTER plays a round,
  ESC/Q or closing the window ends the fight (#27).
- `--no-gfx` / `--text` flags for the old terminal mode, and
  `ARENA_GFX_FRAMES=<n>` to close the window after n frames (#27).
- CI installs `libsdl2-dev` and smoke-tests graphics mode with SDL's dummy
  video driver (#27).

### Changed
- **Breaking:** `./arena` with no arguments opens the SDL2 window. Without
  SDL2 it prints an error and exits; use `--no-gfx`.
- `build.sh` and the Makefile link SDL2 when `pkg-config` finds it.
- Makefile builds with `-std=c17` and globs its sources, matching `build.sh`.

## [v3.1.0] - 2026-12-13

### Added
- `./arena history` prints every saved battle as tables: a summary from
  `results.csv` and each battle's rounds from `rounds.csv` (#22).

### Changed
- The game no longer dumps `results.csv` at the end of every battle (#22).

## [v3.0.0] - 2026-12-13

First version kept in its own folder (`v3.0.0/`).

### Added
- Combat mechanics: accuracy and dodge from class weight, crits, no round
  limit, a tea party (poisoned cup) on stalemates, and a rare nuke (#16).
- CSV logging to `results.csv` / `rounds.csv` with a running bonus-point
  tally.
- `ARENA_SEED` to replay a fight exactly.
- Unit tests (`tests/test_*.c`), `build.sh`, and terminal UI golden tests
  in `tests/ui/` (#14, #18).
- GitHub Actions CI running `./build.sh` and `make test` (#17), and a
  release workflow that publishes each version folder (#23).

### Changed
- Split into `main.c`, `battle.c/.h` and a Makefile (#10).
- Input is read with `fgets` + `sscanf`, so bad input re-prompts.

### Fixed
- Hit and crit are rolled in a fixed order, so a seeded fight replays the
  same on every platform (#18).

## v2 and v1

Single-file versions (`v2.c`, `v1.c`) from before the repo used version
folders. Kept locally in the gitignored `older-versions/`; not on GitHub.

[v4.0.0]: https://github.com/stanuke/CS36-Class/compare/v3.1.0...feat/27-sdl2-window
[v3.1.0]: https://github.com/stanuke/CS36-Class/releases/tag/v3.1.0
[v3.0.0]: https://github.com/stanuke/CS36-Class/releases/tag/v3.0.0
