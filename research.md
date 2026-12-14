# Empirical Workflow & Tooling Research (`stanuke/CS36-Class`)

> **Scope & Method:** All claims below come from direct inspection of `/tmp/cs36-docs-agent-workflow/`, `/workspaces/ai-sandbox/`, live `git`/`gh` state on 2026-12-13 UTC, and local container tool checks.

---

## 1. Task Goals & Live Repository Baseline

The goal of this workflow overhaul is to help Codex, Claude, Antigravity, and Copilot agents ship clean changes faster in `stanuke/CS36-Class` with clear PR/stacked-PR precedence, accurate handoffs, brief informative code comments, reusable `research` and `flex` agent definitions, and a 5–10 minute consensus/escalation protocol—without adding branches, file churn, or unverified dependencies.

### Observed Workflow Bottlenecks & Live State
1. **Tracker PR churn & merge conflicts (`CHANGES.md`):**
   - `CHANGES.md` on `main` (`5004945`) is still centered on `v5.1.0` (`#42`) despite `v5.2.0`–`v5.4.0` having shipped.
   - Four manual tracker PRs (`#38`, `#40`, `#43`, and open `#49`) were needed to catch up, while PR `#44` (`ci/auto-changes-tracker`, automating `CHANGES.md` via GitHub Actions) previously became `CONFLICTING` on `CHANGES.md` after `#43` merged before pushing `440d3a2` (`Merge branch 'main' into ci/auto-changes-tracker`) to become **`MERGEABLE`** again.
   - Feature PRs `#45` (`feat/33-xp-levels`), `#47` (`feat/34-rest-stop`), and `#48` (`feat/35-gear-slots`) intentionally avoided editing `CHANGES.md` to prevent multi-PR collisions; PR `#50` (`docs/ai-collaboration`, merged at `5004945`) added a single line above the `CHANGES.md` table to avoid colliding with open PR `#49` (`docs/changes-update-3`, currently **`MERGEABLE`**, updating `v5.2.0`–`v5.4.0` and closing out Epic `#36`).
2. **Stale handoff state vs. live `main`:**
   - `/workspaces/ai-sandbox/HANDOFF-antigravity.md` still reflects `b6c4066` (`v5.1.0`), listing `#45` as open, `#34`/`#35` as pending, and `/tmp/cs36-docs-ai-credits` as uncommitted local WIP.
   - **Live state (2026-12-13 UTC):** `origin/main` is at `5004945` (PR `#50` merged on top of `3d921ce` / `tag: v5.4.0`); PRs `#45`–`#48` and `#50` are **merged**; all issues (`#31`–`#36`) are **closed** (0 open issues); GitHub releases `v3.0.0` through `v5.4.0` are published; `/tmp/cs36-docs-ai-credits` and `/tmp/cs36-docs-collaboration` are gone. Only PRs `#44` (`440d3a2`, **`OPEN` & `MERGEABLE`**, still editing `CHANGES.md`) and `#49` (`b5afa94`, **`OPEN` & `MERGEABLE`**, editing `CHANGES.md`) remain open.
   - *Note for `docs/agent-workflow`:* `git rev-list --left-right --count origin/main...HEAD` is `0 0` (`docs/agent-workflow` is synced to `origin/main` at `5004945`).
3. **Worktree proliferation & stacked-PR lessons:**
   - `git worktree list` shows **9** worktrees on disk, including merged stale ones (`/tmp/cs36-feat-32`, `/tmp/cs36-feat-33`, `/tmp/cs36-feat-34`, `/tmp/cs36-feat-35`, `/tmp/cs36-test-v4-edge-cases`).
   - Earlier stacked PRs `#11` (`feat/2-csv-logging` -> `main`) and `#12` (`feat/2-combat-mechanics` -> `feat/2-csv-logging`) were both closed unmerged and replaced by `#16`, whereas `#28` (`#25`) -> `#29` (`#26`) -> `#30` (`#27`) landed cleanly in sequence. Clear precedence and base-retargeting rules (`Agents/MERGING.md`) prevent orphaned stacks.
4. **Existing multi-worker pilot (`/workspaces/ai-sandbox/Arena-Battle-agent-plan.md`):**
   - Pinned at `3d921ce`, it defines a coordinator + up to 3 read-only workers (`Correctness`, `Performance`, `Practicality`) + independent `Verifier` for Arena Battle audits (first pilot: `saveFighters()` in `profile.c`). Reusable `Agents/research.md` and `Agents/flex.md` should complement and cross-reference this plan without duplicating it.
5. **Local vs. CI verification gaps & double-compile overhead:**
   - `.github/workflows/test.yml` runs `check_readme.py`, `./build.sh`, `make clean && make test`, and an SDL2 dummy-driver smoke test (`SDL_VIDEODRIVER=dummy ARENA_GFX_FRAMES=5 ARENA_SEED=7`).
   - Locally, `libsdl2-dev`, `python3-markdown-it`, and `python3-pil` are missing, so `present_sdl.c` compiles the `#else` (`HAVE_SDL2 = 0`) stub and `check_readme.py` cannot run locally.
   - `./build.sh` compiles shared `.c` sources once into `build/*.o` and runs all **12** `tests/test_*.c` unit suites plus **7** `tests/ui/` golden scenarios in a single pass; running `make clean && make test` on every minor edit recompiles all sources per test binary unnecessarily.
6. **Code comment accuracy gaps in `Assignments/Case-Study/v5.4.0/`:**
   - `tests/test_combat.c` (lines 1–3, 226) still claims tests fail until `combat.c` TODOs are implemented (completed in `#16`).
   - `profile.h` (lines 2–3) describes `profiles.csv` without mentioning the `gear` column added in `v5.4.0`.
   - `battle.c` and `present_sdl.c` benefit from brief flow/state-transition comments, while `build.sh`, `Makefile`, `tests/ui/run_ui_tests.sh`, `.github/workflows/test.yml`, `.github/workflows/release.yml`, and `.github/scripts/check_readme.py` are already clearly commented.

---

## 2. Library & Tooling Evaluation

### 2.1 Codebase & CI Dependency Audit
| Component | Inspected Dependencies | Purpose |
|---|---|---|
| `Assignments/Case-Study/v5.4.0/*.c`, `*.h`, `tests/*.c` | C17 stdlib (`assert.h`, `ctype.h`, `math.h`, `stddef.h`, `stdint.h`, `stdio.h`, `stdlib.h`, `string.h`, `time.h`), `-lm`, optional `<SDL2/SDL.h>` (`__has_include` -> `HAVE_SDL2`) | Portable zero-dependency C17 core (`assert.h` tests; `--no-gfx` fallback when SDL2 is absent). |
| `.github/workflows/test.yml` & `release.yml` | Ubuntu `apt`: `libsdl2-dev`, `pkg-config`, `python3-markdown-it`, `python3-pil`; `gh` CLI | CI builds `HAVE_SDL2=1`, runs `check_readme.py`, builds/tests `./build.sh` + `make clean && make test`, and creates GitHub releases. |
| PR `#44` `.github/scripts/update_changes.py` | Python 3.11 stdlib only (`argparse`, `json`, `os`, `re`, `subprocess`, `sys`, `dataclasses`, `pathlib`, `typing`) + `gh` / `git` | Automated `CHANGES.md` synchronization without `pip` dependencies. |

### 2.2 Container Environment Check (Direct Inspection)
| Tool / Library | Local Status | Notes |
|---|---|---|
| `gcc`, `make`, `python3`, `gh`, `git`, `pkg-config`, `claude`, `uv`, `chezmoi`, `jq` | **Installed** | `gcc` 12.2.0, `python3` 3.11.2, `claude` (`/usr/local/share/npm-global/bin/claude`), `manpages-dev`, `bubblewrap`, `socat` (`.devcontainer/Dockerfile`). |
| `codex`, `gemini`, `clang-format` | **Missing** | Docs for Codex/Gemini live in repo/workspace markdown; formatting rules follow `.clang-format` manually. |
| `sdl2` (`libsdl2-dev`), `markdown_it`, `PIL` | **Missing** | `HAVE_SDL2=1` window path and `check_readme.py` are **CI-only** unless installed; local tests verify C core + `HAVE_SDL2=0` stub + 7 CLI UI golden tests. |

### 2.3 Conclusion: Zero New Libraries Needed
**No new C, Python, or CLI dependencies should be added.**
- The C17 Arena Battle codebase intentionally uses only the C standard library + `-lm` (and optional `SDL2` already guarded by `HAVE_SDL2`) so coursework builds reliably with `gcc` and plain `assert.h`.
- CI automation (`check_readme.py` and PR `#44`'s stdlib-only `update_changes.py`) already has all required packages on `ubuntu-latest`.
- Adding external frameworks (e.g., Unity/Criterion for C or PyPI packages for scripts) would complicate student builds and CI without solving any observed bottleneck.

---

## 3. Improvements & Differences Table

| Area | Current State | Target Improvement | Concrete Difference / Impact |
|---|---|---|---|
| **Handoff Docs (`R1`)** | `HANDOFF-antigravity.md` is stale at `b6c4066` / `v5.1.0`; no Codex/Claude handoff exists. | Add `/workspaces/ai-sandbox/HANDOFF-codex.md` for Codex + Claude; minimally refresh `HANDOFF-antigravity.md` to live `main` (`v5.4.0`) + `CHANGES.md` pointer. | Eliminates duplicated `CHANGES.md` tables and stale issue/worktree assumptions on agent startup. |
| **PR & Stacked-PR Precedence (`R2`)** | Repeated manual `CHANGES.md` PRs (`#38`, `#40`, `#43`, `#49`) and `#44` prior conflict / concurrent `CHANGES.md` edits with `#49`; ad-hoc branch stacking (`#11`/`#12`). | Document explicit precedence in `AGENTS.md` & `Agents/MERGING.md` (independent docs/CI -> base PR -> dependent PR -> tracker); consolidate work into 1 branch (`docs/agent-workflow`) and defer `CHANGES.md` edits to `#49`/`#44`. | Prevents 3-way `CHANGES.md` conflicts, stops branch sprawl, and clarifies merge/retarget order. |
| **Code Comments (`R3`)** | Stale TODO warning in `tests/test_combat.c`; `profile.h` omits `gear`; sparse flow comments in `battle.c` / `present_sdl.c`. | Targeted comment-only updates in `v5.4.0/` (`test_combat.c`, `profile.h`, `battle.c`, `present_sdl.c`); skip already well-commented build/CI scripts. | Faster code comprehension with zero behavioral changes and zero unnecessary file churn; `HAVE_SDL2=1` branch verified comment-only via `git diff`. |
| **Agent Infrastructure (`R4`, `R5`)** | No `research` or `flex` agent definitions in `CS36-Class/` or `.claude/agents/`. | Add tool-agnostic `Agents/research.md`, `Agents/flex.md`, and `research.md` in `CS36-Class/`, linked from `AGENTS.md` & `CLAUDE.md` and cross-referencing `Arena-Battle-agent-plan.md`. | Any agent CLI (Codex, Claude, Antigravity, Copilot) shares one canonical research/support contract without `.claude/agents/` duplication. |
| **Verification Loop (`R2`)** | Re-running both `./build.sh` and `make clean && make test` during every edit double-compiles all C files. | Use fast single-pass `./build.sh` during iteration and `./build.sh && make clean && make test` once pre-PR; mark `HAVE_SDL2=1` & `check_readme.py` as CI-verified. | Cuts edit-test wait time in half while keeping full local + CI coverage gates intact. |
| **Consensus & Principles (`R6`, `R7`)** | No time cap or escalation path for agent disagreements; coding principles not recorded. | Add 5–10 min democratic consensus (`>= 2/3`) + human escalation doc rule (`ESCALATION-*.md`) and loose coding-principles note (DRY, KISS, TDD, DOTW, YAGNI, BDUF, SOLID, PPPPP, SUMRA) to `AGENTS.md` & `HANDOFF-codex.md`. | Prevents endless agent review loops and gives humans clear context when escalation is needed. |

---

## 4. Verified Sources & Commands Appendix

- **Inspected workspace & governance files:**
  - `/workspaces/ai-sandbox/HANDOFF-antigravity.md`, `/workspaces/ai-sandbox/Arena-Battle-agent-plan.md`, `/workspaces/ai-sandbox/.devcontainer/Dockerfile`, `/workspaces/ai-sandbox/.devcontainer/devcontainer.json`
  - `/tmp/cs36-docs-agent-workflow/AGENTS.md`, `CLAUDE.md`, `GEMINI.md`, `CHANGES.md`, `Assignments/CLAUDE.md`, `Agents/MERGING.md`
  - `/tmp/cs36-docs-agent-workflow/.github/workflows/test.yml`, `.github/workflows/release.yml`, `.github/scripts/check_readme.py`
  - `/tmp/cs36-ci-changes-tracker/.github/workflows/changes-tracker.yml`, `.github/scripts/update_changes.py`
  - `/tmp/cs36-docs-agent-workflow/Assignments/Case-Study/v5.4.0/`: `Makefile`, `build.sh`, `tests/ui/run_ui_tests.sh`, `present_sdl.c`, `battle.c`, `profile.h`, `tests/test_combat.c`
- **Live git / GitHub / toolchain commands run:**
  - `git -C /workspaces/ai-sandbox/CS36-Class worktree list`, `branch -a`, `fetch origin`, `log --oneline -n 6 origin/main`, `show ef66fbf -- CHANGES.md`, `git -C /tmp/cs36-docs-agent-workflow rev-list --left-right --count origin/main...HEAD` (`0 0`)
  - `gh pr list --repo stanuke/CS36-Class --state open|merged|all`, `gh pr view 44|45|46|47|48|49|50 --repo stanuke/CS36-Class`, `gh issue list --repo stanuke/CS36-Class --state all --limit 15`, `gh release list --repo stanuke/CS36-Class --limit 10`
  - `command -v gcc make python3 gh git claude codex gemini pkg-config clang-format uv chezmoi jq`, `pkg-config --exists sdl2`, `python3 -c 'import markdown_it'`, `python3 -c 'import PIL'`
  - `grep -h '^#include' Assignments/Case-Study/v5.4.0/*.c *.h tests/*.c | sort -u`, `ls -1 tests/test_*.c | wc -l` (`12`), `ls -1 tests/ui/expected*.txt | wc -l` (`7`)
