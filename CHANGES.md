# CHANGES.md: work tracker

What is being worked on, in which branch, under which issue and PR.
What each version *adds to the game* is in
[`Assignments/Case-Study/CHANGELOG.md`](Assignments/Case-Study/CHANGELOG.md);
this file does not repeat it.

**How to update:** updated automatically by
[`.github/workflows/changes-tracker.yml`](.github/workflows/changes-tracker.yml)
(`.github/scripts/update_changes.py`) on PR, issue, release, and `main` push events.
Dates are UTC: merge/close date, or open date for open PRs.

## Active version

| Version | Issue | Branch | PR |
|---|---|---|---|
| **v5.1.0** (current on `main`) | [#32](https://github.com/stanuke/CS36-Class/issues/32) | `feat/32-learnable-skills` | [#42](https://github.com/stanuke/CS36-Class/pull/42) (merged) |

## Releases

| Version | Release | Date | PRs in it |
|---|---|---|---|
| v5.1.0 | [v5.1.0](https://github.com/stanuke/CS36-Class/releases/tag/v5.1.0) | 2026-12-13 | [#40](https://github.com/stanuke/CS36-Class/pull/40), [#41](https://github.com/stanuke/CS36-Class/pull/41), [#42](https://github.com/stanuke/CS36-Class/pull/42) |
| v5.0.0 | [v5.0.0](https://github.com/stanuke/CS36-Class/releases/tag/v5.0.0) | 2026-12-13 | [#37](https://github.com/stanuke/CS36-Class/pull/37), [#38](https://github.com/stanuke/CS36-Class/pull/38), [#39](https://github.com/stanuke/CS36-Class/pull/39) |
| v4.0.0 | [v4.0.0](https://github.com/stanuke/CS36-Class/releases/tag/v4.0.0) | 2026-12-13 | [#24](https://github.com/stanuke/CS36-Class/pull/24), [#28](https://github.com/stanuke/CS36-Class/pull/28), [#29](https://github.com/stanuke/CS36-Class/pull/29), [#30](https://github.com/stanuke/CS36-Class/pull/30) |
| v3.1.0 | [v3.1.0](https://github.com/stanuke/CS36-Class/releases/tag/v3.1.0) | 2026-12-13 | [#22](https://github.com/stanuke/CS36-Class/pull/22) |
| v3.0.0 | [v3.0.0](https://github.com/stanuke/CS36-Class/releases/tag/v3.0.0) | 2026-12-13 | [#9](https://github.com/stanuke/CS36-Class/pull/9), [#10](https://github.com/stanuke/CS36-Class/pull/10), [#14](https://github.com/stanuke/CS36-Class/pull/14), [#16](https://github.com/stanuke/CS36-Class/pull/16), [#17](https://github.com/stanuke/CS36-Class/pull/17), [#18](https://github.com/stanuke/CS36-Class/pull/18), [#19](https://github.com/stanuke/CS36-Class/pull/19), [#23](https://github.com/stanuke/CS36-Class/pull/23) |

Versions before v3.0.0 have no release (see CHANGELOG.md).

## Changes (newest first)

"Release" is the release that contains the change; "—" means none.

| Date | Release | Branch | Issue | PR | Status | Summary |
|---|---|---|---|---|---|---|
| 2026-12-13 | — | `ci/auto-changes-tracker` | none | [#44](https://github.com/stanuke/CS36-Class/pull/44) | open | CI: automate CHANGES.md work tracker updates |
| 2026-12-13 | — | `docs/changes-update-2` | none | [#43](https://github.com/stanuke/CS36-Class/pull/43) | merged | Update CHANGES.md: v5.0.0 and v5.1.0 released |
| 2026-12-13 | v5.1.0 | `feat/32-learnable-skills` | [#32](https://github.com/stanuke/CS36-Class/issues/32) | [#42](https://github.com/stanuke/CS36-Class/pull/42) | merged | v5.1.0: learnable skills with rarity tiers |
| 2026-12-13 | v5.1.0 | `test/v4-edge-cases` | none | [#41](https://github.com/stanuke/CS36-Class/pull/41) | merged | Add edge-case unit tests for Arena Battle modules |
| 2026-12-13 | v5.1.0 | `docs/changes-update-1` | none | [#40](https://github.com/stanuke/CS36-Class/pull/40) | merged | Update CHANGES.md: #38 merged, #39 open |
| 2026-12-13 | v5.0.0 | `feat/31-turn-based-combat` | [#31](https://github.com/stanuke/CS36-Class/issues/31) | [#39](https://github.com/stanuke/CS36-Class/pull/39) | merged | v5.0.0: turn-based combat with move menu, AI and stamina |
| 2026-12-13 | v5.0.0 | `docs/changes-tracker` | none | [#38](https://github.com/stanuke/CS36-Class/pull/38) | merged | Add CHANGES.md work tracker |
| 2026-12-13 | v5.0.0 | `docs/version-history` | none | [#37](https://github.com/stanuke/CS36-Class/pull/37) | merged | Document headers, C17 Makefile, changelog and README for v4.0.0 |
| 2026-12-13 | v4.0.0 | `feat/27-sdl2-window` | [#27](https://github.com/stanuke/CS36-Class/issues/27) | [#30](https://github.com/stanuke/CS36-Class/pull/30) | merged | PR 3/3: v4.0.0 SDL2 window presenter and default graphics mode |
| 2026-12-13 | v4.0.0 | `feat/26-bobbing-scene` | [#26](https://github.com/stanuke/CS36-Class/issues/26) | [#29](https://github.com/stanuke/CS36-Class/pull/29) | merged | PR 2/3: Pokemon-style environment and vertical bobbing scene |
| 2026-12-13 | v4.0.0 | `feat/25-rasterizer-sprites` | [#25](https://github.com/stanuke/CS36-Class/issues/25) | [#28](https://github.com/stanuke/CS36-Class/pull/28) | merged | PR 1/3: Core C17 rasterizer, PPM exporter, and 2-bit class sprites |
| 2026-12-13 | v4.0.0 | `docs/owner-table-cleanup` | none | [#24](https://github.com/stanuke/CS36-Class/pull/24) | merged | Remove closed issues #20 and #21 from the owner table |
| 2026-12-13 | v3.1.0 | `feat/20-history-command` | [#20](https://github.com/stanuke/CS36-Class/issues/20) | [#22](https://github.com/stanuke/CS36-Class/pull/22) | merged | v3.1.0: show battle history only via `./arena history`, as tables |
| 2026-12-13 | v3.0.0 | `ci/21-release-on-version` | [#21](https://github.com/stanuke/CS36-Class/issues/21) | [#23](https://github.com/stanuke/CS36-Class/pull/23) | merged | Publish every Arena Battle version as a GitHub release |
| 2026-12-13 | v3.0.0 | `docs/agent-guides` | none | [#19](https://github.com/stanuke/CS36-Class/pull/19) | merged | Agent guides: worktrees, succinct PR text, merge procedure |
| 2026-12-13 | v3.0.0 | `test/7-ui-golden` | [#7](https://github.com/stanuke/CS36-Class/issues/7) | [#18](https://github.com/stanuke/CS36-Class/pull/18) | merged | Terminal UI golden tests |
| 2026-12-13 | v3.0.0 | `feat/2-combat-mechanics` | [#2](https://github.com/stanuke/CS36-Class/issues/2) | [#16](https://github.com/stanuke/CS36-Class/pull/16) | merged | Issue #2: combat mechanics (accuracy, dodge, crits, no draws, tea party, nuke) |
| 2026-12-13 | v3.0.0 | `ci/8-build-workflow` | [#8](https://github.com/stanuke/CS36-Class/issues/8) | [#17](https://github.com/stanuke/CS36-Class/pull/17) | merged | CI: run ./build.sh and make test on every PR |
| 2026-12-13 | — | `test/5-stats-tests` | [#5](https://github.com/stanuke/CS36-Class/issues/5) | [#13](https://github.com/stanuke/CS36-Class/pull/13) | closed unmerged | Unit tests for totalOf and biggestOf |
| 2026-12-13 | — | `feat/2-csv-logging` | [#2](https://github.com/stanuke/CS36-Class/issues/2) | [#11](https://github.com/stanuke/CS36-Class/pull/11) | closed unmerged | CSV battle logging + round count and resign fixes |
| 2026-12-11 | — | `feat/2-combat-mechanics` | [#2](https://github.com/stanuke/CS36-Class/issues/2) | [#12](https://github.com/stanuke/CS36-Class/pull/12) | closed unmerged | Issue #2 combat scaffold: crits, dodge, dead(), tea party, nuke |
| 2026-12-11 | v3.0.0 | `test/6-damage-tests` | [#6](https://github.com/stanuke/CS36-Class/issues/6) | [#14](https://github.com/stanuke/CS36-Class/pull/14) | merged | Unit tests for spell casting and take-damage edge cases |
| 2026-12-09 | v3.0.0 | `refactor/4-split-battle-makefile` | [#4](https://github.com/stanuke/CS36-Class/issues/4) | [#10](https://github.com/stanuke/CS36-Class/pull/10) | merged | Split Arena Battle into battle.h / battle.c / main.c; add Makefile |
| 2026-12-09 | v3.0.0 | `chore/3-gitignore-binaries` | [#3](https://github.com/stanuke/CS36-Class/issues/3) | [#9](https://github.com/stanuke/CS36-Class/pull/9) | merged | Ignore compiled binaries; untrack existing ones |

## Open issues

All are sub-issues of epic [#36](https://github.com/stanuke/CS36-Class/issues/36), done in this order
(#31 → v5.0.0 and #32 → v5.1.0 are closed). Versions are planned (MINOR, per each issue), not final.

| Issue | Title | Depends on | Planned version |
|---|---|---|---|
| [#33](https://github.com/stanuke/CS36-Class/issues/33) | XP bar, levels and saved character profiles | #32 | next MINOR |
| [#34](https://github.com/stanuke/CS36-Class/issues/34) | Rest stop every 5 rounds: rest or side battle for XP | #33 | next MINOR |
| [#35](https://github.com/stanuke/CS36-Class/issues/35) | Gear slots unlocked by level | #33 | next MINOR |
