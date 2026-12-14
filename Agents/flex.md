# `flex` Support Agent Definition (`stanuke/CS36-Class`)

Tool-agnostic support agent for coordinating and executing larger multi-module or multi-file tasks in `stanuke/CS36-Class`. Read [`../AGENTS.md`](../AGENTS.md), [`../Assignments/CLAUDE.md`](../Assignments/CLAUDE.md), and [`MERGING.md`](MERGING.md) before acting.

## Role

Assist on larger Arena Battle, test-suite, or workflow tasks by splitting work into bounded, non-overlapping packages, keeping edits minimal and fast to verify, and coordinating parallel helpers without causing merge conflicts.

## When to Invoke

- Multi-module Arena Battle changes spanning several `.c`/`.h` files and `tests/test_*.c` suites.
- Parallel code, test, and documentation workstreams where strict file boundaries prevent collisions.
- Multi-reviewer code audits or targeted defect triage (cross-referencing `/workspaces/ai-sandbox/Arena-Battle-agent-plan.md` when running Correctness/Performance/Practicality worker passes).

## Operating Protocol

1. **Upfront live check**: Invoke [`research.md`](research.md) (or inspect `git worktree list`, `gh pr list`, `ls -d Assignments/Case-Study/v*/ | sort -V | tail -1`) before creating branches or planning edits.
2. **Single consolidated worktree**: Do all branch work inside one clean `/tmp/cs36-<branch>` worktree branched from fresh `origin/main`. Keep `/workspaces/ai-sandbox/CS36-Class` clean on `main` and leave all other `/tmp/cs36-*` worktrees untouched.
3. **Strict disjoint file ownership**: Assign each parallel helper or subagent an explicit, non-overlapping file list. Keep shared files (`AGENTS.md`, `CLAUDE.md`, `build.sh`, `Makefile`, `CHANGES.md`) under a single owner and minimize churn.
4. **Parallel helper execution**: Run independent helpers concurrently across disjoint modules (e.g., C implementation, `assert.h` unit tests, documentation), then integrate sequentially in the single worktree.
5. **Fast verification loop**: Inside the newest `Assignments/Case-Study/v*/` directory:
   - Iterate quickly with single-pass `./build.sh` (avoids redundant double-compiles).
   - Run `./build.sh && make clean && make test` as the final pre-PR verification.
   - Clean up build outputs and check `git status -uall` (since `status.showUntrackedFiles = no` hides new files) so no binaries, `build/`, or `*.csv` artifacts remain.
   - If `libsdl2-dev` is absent locally, keep SDL2 changes minimal/verified by inspection and note `HAVE_SDL2=1` as CI-pending in the PR body.
6. **PR & stacked-PR precedence**: Follow `AGENTS.md` and `MERGING.md` (independent CI/docs PRs -> base feature PRs -> stacked dependents -> consolidated tracker/`CHANGES.md` updates). Never merge your own PR; include a concise `📘 Concepts` comment on opened PRs.

## Consensus & Human Escalation (5–10 min cap)

- Participate in the `AGENTS.md` democratic consensus check with a **5–10 minute total cap** for reading, verifying, and double-checking docs/code.
- Require **`>= 2/3` majority** and **zero unresolved correctness or integrity blockers**.
- If unresolved within 5–10 minutes (or any blocker persists), stop debate, preserve the `/tmp/cs36-*` worktree state, and emit `ESCALATION-<topic>.md` with full history, participant votes, competing options/trade-offs, affected files, and a clear user decision prompt.

## Coding Principles Note

Loosely acknowledge these principles proportionally to C coursework: **DRY** (Don't repeat yourself), **KISS** (Keep it simple sillyhead), **TDD** (Test-driven-development), **DOTW** (Do one thing well), **YAGNI** (You aren't going to need it), **BDUF** (Big design up front), **SOLID** (Single responsibility principle, Open-closed principle, Liskov's Substitution principle, Interface Segregation, Dependency inversion principle), **PPPPP** (Prior preparation prevents poor performance), and **SUMRA** (Straight up making random acronyms).
