# Arena Battle maintenance

## Live handoff · 2026-12-14 UTC

Codex is working in `/tmp/cs36-pixel-ui`. The shared checkout stays on `main`.
The work stacks locally from `origin/main` at `75df20f`. Each row below names
the branch for its issue once work starts. Local commits still need review.

**Active branch** `feat/71-move-cards`

**Current work** Navigate paged move cards

**Publication** All 50 issues have Concepts comments. No feature push, PR,
merge or tag is scheduled. Before a push or PR, record the branch, base,
issue, checks and conflict status here. Add the URL and review state afterward.
The student owns merge decisions. Keep each version together until its gate
passes so the release workflow cannot tag a partial build.

**Coordination** Codex owns C, testing, builds, documentation and pixview.
Gemini owns art. Keep parallel work on the shared v5.4.0 sprite files intact.
Review asset changes against the current version before refreshing snapshots.
Keep the automated tracker PRs separate and merge them bottom first after
approval. Leave `CHANGES.md` to the bot.

## [Pixel UI plan](pixel-ui-plan.md)

| Step | Target | Owner | Issue | Local branch |
|---|---|---|---|---|
| 0.1 | v6.0.0 | Codex | [#54 Start the v6.0.0 worktree](https://github.com/stanuke/CS36-Class/issues/54) | `feat/54-pixel-foundations` |
| 0.2 | v6.0.0 | Codex | [#55 Scale the SDL window and separate ticks from frames](https://github.com/stanuke/CS36-Class/issues/55) | `feat/55-display` |
| 0.9 | v6.0.0 | Codex | [#57 Fit the noVNC desktop to the browser](https://github.com/stanuke/CS36-Class/issues/57) | `feat/57-novnc` |
| 0.3 | v6.0.0 | Codex | [#58 Load indexed sprites and animation manifests](https://github.com/stanuke/CS36-Class/issues/58) | `feat/58-sprite-loader` |
| 0.4 | v6.0.0 | Codex | [#60 Preview assets with pixview](https://github.com/stanuke/CS36-Class/issues/60) | `feat/60-pixview` |
| 0.5 | v6.0.0 | Codex | [#61 Detect rendering regressions with snapshots](https://github.com/stanuke/CS36-Class/issues/61) | `feat/61-snapshots` |
| 0.6 | v6.0.0 | Codex | [#63 Validate art during builds](https://github.com/stanuke/CS36-Class/issues/63) | `feat/63-asset-checks` |
| 0.7 | v6.0.0 | Codex | [#64 Emit battle events](https://github.com/stanuke/CS36-Class/issues/64) | `feat/64-events` |
| 0.8 | v6.0.0 | Codex | [#65 Separate SDL input from battle logic](https://github.com/stanuke/CS36-Class/issues/65) | `feat/65-screen-split` |
| 0.A | v6.0.0 | Gemini | [#66 Define the master palette and art bible](https://github.com/stanuke/CS36-Class/issues/66) | — |
| 0.B | v6.0.0 | Gemini | [#67 Provide full-size temporary assets](https://github.com/stanuke/CS36-Class/issues/67) | — |
| 1.1 | v6.0.0 | Codex | [#68 Load and draw three bitmap fonts](https://github.com/stanuke/CS36-Class/issues/68) | `feat/68-bitmap-text` |
| 1.2 | v6.0.0 | Codex | [#69 Build reusable pixel UI widgets](https://github.com/stanuke/CS36-Class/issues/69) | `feat/69-widgets` |
| 1.3 | v6.0.0 | Codex | [#70 Keep both fighter panels readable](https://github.com/stanuke/CS36-Class/issues/70) | `feat/70-hud` |
| 1.4 | v6.0.0 | Codex | [#71 Navigate paged move cards](https://github.com/stanuke/CS36-Class/issues/71) | `feat/71-move-cards` |
| 1.5 | v6.0.0 | Codex | [#72 Offer skills, gear and rest with cards](https://github.com/stanuke/CS36-Class/issues/72) | — |
| 1.6 | v6.0.0 | Codex | [#73 Render both fighters from the chosen perspective](https://github.com/stanuke/CS36-Class/issues/73) | `feat/73-views` |
| 1.A | v6.0.0 | Gemini | [#74 Draw small, body and title glyphs](https://github.com/stanuke/CS36-Class/issues/74) | — |
| 1.B | v6.0.0 | Gemini | [#75 Draw UI frames, cursors and icons](https://github.com/stanuke/CS36-Class/issues/75) | — |
| 1.C | v6.0.0 | Gemini | [#76 Draw four idle fighter views](https://github.com/stanuke/CS36-Class/issues/76) | — |
| 1.D | v6.0.0 | Gemini | [#77 Build the static Colosseum](https://github.com/stanuke/CS36-Class/issues/77) | — |
| 1.7 | v6.0.0 | Codex | [#78 Pause safely and confirm quitting](https://github.com/stanuke/CS36-Class/issues/78) | — |
| 1.8 | v6.0.0 | Codex | [#79 Show an outcome banner and scrollable event log](https://github.com/stanuke/CS36-Class/issues/79) | — |
| 1.E | v6.0.0 | Gemini | [#80 Draw banner trim and pause controls](https://github.com/stanuke/CS36-Class/issues/80) | — |
| 2.1 | v6.1.0 | Codex | [#81 Play fighter animations by tick](https://github.com/stanuke/CS36-Class/issues/81) | — |
| 2.2 | v6.1.0 | Codex | [#82 Sequence combat feedback without rerolling](https://github.com/stanuke/CS36-Class/issues/82) | — |
| 2.3 | v6.1.0 | Codex | [#83 Float and fade combat numbers](https://github.com/stanuke/CS36-Class/issues/83) | — |
| 2.4 | v6.1.0 | Codex | [#84 Animate resource and health bars](https://github.com/stanuke/CS36-Class/issues/84) | — |
| 2.5 | v6.1.0 | Codex | [#85 Add hit flash, impact and reduced motion](https://github.com/stanuke/CS36-Class/issues/85) | — |
| 2.6 | v6.1.0 | Codex | [#86 Animate projectiles and particles](https://github.com/stanuke/CS36-Class/issues/86) | — |
| 2.7 | v6.1.0 | Codex | [#87 Keep status effects visible](https://github.com/stanuke/CS36-Class/issues/87) | — |
| 2.A | v6.1.0 | Gemini | [#88 Complete fighter animation sets](https://github.com/stanuke/CS36-Class/issues/88) | — |
| 2.B | v6.1.0 | Gemini | [#89 Map all move effects and draw VFX](https://github.com/stanuke/CS36-Class/issues/89) | — |
| 3.1 | v6.2.0 | Codex | [#90 Render layered arena tilemaps](https://github.com/stanuke/CS36-Class/issues/90) | — |
| 3.2 | v6.2.0 | Codex | [#91 Animate scenery within the frame budget](https://github.com/stanuke/CS36-Class/issues/91) | — |
| 3.3 | v6.2.0 | Codex | [#92 Choose an arena by level or seed](https://github.com/stanuke/CS36-Class/issues/92) | — |
| 3.A | v6.2.0 | Gemini | [#93 Complete Sunlit Colosseum](https://github.com/stanuke/CS36-Class/issues/93) | — |
| 3.B | v6.2.0 | Gemini | [#94 Build Forest Ruins](https://github.com/stanuke/CS36-Class/issues/94) | — |
| 3.C | v6.2.0 | Gemini | [#95 Build Volcanic Forge](https://github.com/stanuke/CS36-Class/issues/95) | — |
| 3.D | v6.2.0 | Gemini | [#96 Build Moonlit Castle](https://github.com/stanuke/CS36-Class/issues/96) | — |
| 4.1 | v6.3.0 | Codex | [#97 Route input between game screens](https://github.com/stanuke/CS36-Class/issues/97) | — |
| 4.2 | v6.3.0 | Codex | [#98 Set up fighters inside SDL](https://github.com/stanuke/CS36-Class/issues/98) | — |
| 4.3 | v6.3.0 | Codex | [#99 Explain level, skill and gear rewards](https://github.com/stanuke/CS36-Class/issues/99) | — |
| 4.4 | v6.3.0 | Codex | [#100 Play rest stops and monster exchanges in-window](https://github.com/stanuke/CS36-Class/issues/100) | — |
| 4.5 | v6.3.0 | Codex | [#101 Show tea choices, XP and bonus totals](https://github.com/stanuke/CS36-Class/issues/101) | — |
| 4.A | v6.3.0 | Gemini | [#102 Draw the title scene](https://github.com/stanuke/CS36-Class/issues/102) | — |
| 4.B | v6.3.0 | Gemini | [#103 Draw setup portraits and steppers](https://github.com/stanuke/CS36-Class/issues/103) | — |
| 4.C | v6.3.0 | Gemini | [#104 Draw gear and reward panels](https://github.com/stanuke/CS36-Class/issues/104) | — |
| 4.D | v6.3.0 | Gemini | [#105 Draw camp and monster animations](https://github.com/stanuke/CS36-Class/issues/105) | — |
| 4.E | v6.3.0 | Gemini | [#106 Draw outcome scenes and the tea table](https://github.com/stanuke/CS36-Class/issues/106) | — |

## Other agent notes
