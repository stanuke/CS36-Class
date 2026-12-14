# AGENTS.md

Every AI agent (Claude Code, Antigravity, Codex, Copilot, or any other) must
read this file before doing anything in this repo, then read the files listed
under "Required reading". If anything here conflicts with a direct
instruction from the user, the user wins.

## What this repo is

Coursework for **CS36 (C programming)**.

- **Arena Battle (`Assignments/Case-Study/`)**: the assignment *is* to use AI
  to expand the game as much as possible. Agents should actively build here:
  write features, fill in stubs, add tests, refactor, and propose new ideas.
- **Weekly labs (everything else in `Assignments/`)**: the student learns by
  doing these themselves. Tutor rather than write the code.

GitHub: `stanuke/CS36-Class`, default branch `main`.

## Required reading

1. **`Assignments/CLAUDE.md`**: the house rules: the Arena Battle folder and
   versioning rules, and the GitHub "📘 Concepts" comment rule. They apply to
   every agent, not only Claude.
2. **`Agents/Agents.md`**: the tutoring style for the **weekly labs** (hint
   first, point to `man` pages, ask a leading question). It does not apply to
   Arena Battle.
3. **`CHANGES.md`**: the work tracker (active version, branches, issues,
   PRs, releases). Read it before starting work. Don't edit it by hand: the
   changes-tracker workflow proposes its updates (see "Version control rules").

## Layout

| Path | What it is |
|---|---|
| `Assignments/WeekN/`, `Wk14-bst/`, `Wk16/`, `Wk17-cpp/` | Weekly labs. Finished work; don't change it unless asked. |
| `Assignments/Case-Study/` | The main project, **Arena Battle** (a text battle game in C). |
| `Assignments/Case-Study/v5.4.0/` | **All Arena Battle code lives here**: source, headers, `sprites/`, `Makefile`, `build.sh`, `tests/`. |
| `Assignments/Case-Study/older-versions/` | Old versions. Gitignored, local only. Ignore unless asked. |
| `Agents/` | Agent guidance: `Agents.md` (weekly-lab tutoring), `Testing/concept-check.md`, `MERGING.md` (PR merge & conflict guide), `research.md` (read-only research subagent), `flex.md` (multi-file support agent). |
| `research.md` | Empirical repo/workflow research report (live state, tooling/library checks, improvements). |
| `tmp/` | Scratch files. |

If a newer `Case-Study/vX.Y.Z/` folder exists, it replaces `v5.4.0/` as
the one to work in: always use the highest version.

## What you may do

| Kind of task | How to handle it |
|---|---|
| Arena Battle code: features, the `// TODO` stubs in `combat.c`, bugs, tests, refactors | **Build it.** Write complete, working code with tests. Expanding the game is the goal. |
| Build scripts, Makefile, CI, VS Code config, git/GitHub housekeeping, test infrastructure | Do it directly and explain briefly. |
| Weekly lab logic, bugs, C concepts | Tutor: name the line or function, point to `man <function>`, ask a question. Give the answer if they ask or stay stuck. |

### Expanding Arena Battle

- Bigger is better, but every addition must keep `./build.sh` passing.
  Add or update tests for anything you build.
- Work from GitHub issues. For a new idea, open an issue first (what, why,
  "Done when" checklist, size) so other agents can see it and not duplicate it.
- Explain what you built in the PR so the student can follow and present it,
  but keep it short (see the length rules in `Assignments/CLAUDE.md`).
  The 📘 Concepts comment is where the C ideas get taught.

## Arena Battle quick facts

- Files: `main.c` (game loop), `battle.c/.h` (fighters, rounds), `moves.c/.h`,
  `turn.c/.h`, `skills.c/.h` (moves, menus, AI, skills), `xp.c/.h`,
  `profile.c/.h` (XP, levels, `profiles.csv`), `rest.c/.h` (rest stop),
  `gear.c/.h` (gear slots), `combat.c/.h`
  (accuracy, dodge, crits, death, tea party, nuke), `logs.c/.h` (CSV logging).
- Build and test from the version folder:
  - `./build.sh` builds `./arena`, then compiles and runs every
    `tests/test_*.c` into `build/`. It exits non-zero on any failure.
  - `make` / `make test` / `make clean` do the same through the Makefile.
- Tests use plain `assert.h`. Each `tests/test_*.c` has its own `main()`
  and links against everything except `main.c`.
- `ARENA_SEED=<n> ./arena` makes the random rolls repeatable. Use it for any
  test that compares output.
- Each game appends to `results.csv` and `rounds.csv` (and updates
  `profiles.csv`) in the current
  directory and prints a running bonus-point tally read from `results.csv`.
  Run output tests in a fresh temp directory.

## Versioning (`vX.Y.Z`, numbers only go up)

- **MAJOR** (`v4.0.0`): big rework or a change to how the game plays.
- **MINOR** (`v3.1.0`): new feature, nothing existing breaks.
- **PATCH** (`v3.0.1`): bug fix or small tweak.
- Never hardcode a version like `v4.0.0` in scripts or CI. Find the newest folder, e.g.
  `ls -d Assignments/Case-Study/v*/ | sort -V | tail -1`.
- Don't bump the version or rename folders yourself. Propose it to the user.
- **Every new version or variant is a GitHub release**, tagged with its
  folder name (`v3.1.0`; a variant such as `v3.2.0-chaos` is a pre-release).
  `.github/workflows/release.yml` creates it when the folder lands on `main`
  (after build.sh passes, with a zip of the folder attached). After a
  version PR merges, check `gh release list`; if it's missing, create it with
  `gh release create <tag> --generate-notes`. Releases also keep old versions
  on GitHub, since `older-versions/` is gitignored.

## Version control rules

- **Never commit or push to `main` directly** unless the user tells you to.
- One issue per branch, named `<type>/<issue#>-<short-name>`
  (`feat/2-combat-mechanics`, `ci/8-build-workflow`, `test/7-ui-golden`).
  Always branch from fresh `origin/main`.
- Bot branches are `maintain/<agent-name>` (an exception to the above). The
  changes-tracker workflow owns CHANGES.md via stacked `maintain/changes-tracker(-N)`
  PRs the user merges bottom-first; don't open manual `docs/changes-update-*` PRs.
  Bot PRs skip the 📘 Concepts comment.
- Small commits; message in imperative mood, saying *why*.
- PR body includes `Closes #N`. After opening it, add a **📘 Concepts**
  comment (see `Assignments/CLAUDE.md`).
- Never merge your own PR, and don't push to a branch another agent or the
  student is working on. The student reviews and merges, unless they ask an
  agent to merge; then follow **`Agents/MERGING.md`** (one PR at a time,
  conflicts resolved keeping both sides' intent, troubleshooting).
- Delete a branch only after its PR is merged.
- Don't push, force-push, close issues, or delete branches unless the user
  asked for it.

### Credit collaborators on new commits

When an agent writes code or documentation included in a commit, keep the
human author and add the matching trailer after a blank line at the end of
the message. Use one line per actual co-author. Keep existing credits,
including any the client adds automatically, and avoid duplicates.

| Contributor | Commit trailer |
|---|---|
| Claude | `Co-authored-by: Claude <noreply@anthropic.com>` |
| Codex | `Co-authored-by: Codex <noreply@openai.com>` |
| Gemini Code Assist | `Co-authored-by: Gemini Code Assist <200291788+gemini-code-assist@users.noreply.github.com>` |
| Gemini CLI GitHub App | `Co-authored-by: Gemini CLI <218312386+gemini-cli[bot]@users.noreply.github.com>` |

Use a Gemini account only when that specific integration contributed.
For Gemini in another client, such as Antigravity, use `Assisted-by: Gemini`
until a matching GitHub identity is verified. This gives text credit only.
Skip attribution for review alone and for human-only commits. Leave past
commits unchanged.

### Keep the user's checkout on `main`

The user's terminal works in `/workspaces/ai-sandbox/CS36-Class`, and other
agents share that same folder. Switching branches there pulls the floor out
from under everyone (a commit can land on the wrong branch).

- **Do branch work in your own git worktree**, never by switching branches in
  the shared folder:
  ```bash
  git worktree add /tmp/cs36-<branch> -b <branch> origin/main   # new branch
  git worktree add /tmp/cs36-<branch> <branch>                  # existing branch
  ```
  Build, commit and push from there. Remove it once the PR is merged
  (`git worktree remove /tmp/cs36-<branch>`).
- **When you finish**, and always after a push that changes `main`, leave
  the shared folder on `main` and up to date:
  `git checkout main && git pull --ff-only`. If that would fail (uncommitted
  or untracked files in the way), stop and tell the user instead of forcing.

### Gotchas

- This clone sets `status.showUntrackedFiles = no`, so `git status` hides new
  files. Use **`git status -uall`** before every commit.
- Compiled programs have no file extension and `Assignments/**` ignores
  extensionless files; never commit binaries, `build/`, or `*.csv`.
- `older-versions/` is gitignored: moving a folder there removes it from
  GitHub.

## Working alongside other agents

### Who owns which issue

Check this table before starting. Work only on issues assigned to you; to
take an unassigned one, ask the user and add yourself here in your PR.

| Issue | Owner | Branch | Notes |
|---|---|---|---|
| _none open_ | | | All issues so far (#2–#8, #20, #21, #25–#27, #31–#36) are closed. |

When an issue closes, remove its row in your next PR.

More than one agent may work on this repo at once. To avoid collisions:

- **Claim work by branch.** Before starting an issue, check
  `git branch -a` and open PRs (`gh pr list`). If a branch for that issue
  already exists, it's taken. Ask the user.
- **Stay in your lane.** Edit only the files your issue needs. If you need a
  change in someone else's area, say so in your PR or report; don't make it.
- **Shared files** (`build.sh`, `Makefile`, `.gitignore`, `AGENTS.md`,
  `Assignments/CLAUDE.md`): keep changes minimal and mention them in the PR,
  since other branches will need to merge them.
- **Hand-off notes** for a specific task may live outside the repo (e.g.
  `/workspaces/ai-sandbox/HANDOFF-*.md`). Read one if the user points you to it.
- **Reusable agent definitions & research**: see [`Agents/research.md`](Agents/research.md)
  (read-only investigation subagent), [`Agents/flex.md`](Agents/flex.md)
  (multi-file/multi-module support agent), and [`research.md`](research.md)
  (verified live baseline and tooling notes).

### PR & Stacked-PR Precedence and Wait-Time Reduction

- **Precedence order**:
  1. Non-conflicting CI/infra/docs PRs first (e.g., `#49` syncing `CHANGES.md` for `v5.2.0`–`v5.4.0` before or alongside `#44`).
  2. Base PRs before any stacked dependent PRs.
  3. Shared-file and `CHANGES.md` tracker updates consolidated rather than duplicated across feature PRs (`#44` previously conflicted on `CHANGES.md` after `#43` before merging `main`; `#45`–`#48` avoided `CHANGES.md` collisions and `#49` synced them together).
- **Wait-time reduction**:
  - Inspect live state upfront (`git worktree list`, `gh pr list`, `gh issue list`).
  - Consolidate related deliverables into one clean `/tmp/cs36-<branch>` worktree off `origin/main` rather than spawning extra branches.
  - Use fast single-pass `./build.sh` during local iteration (avoids double-compiling) and `./build.sh && make clean && make test` as the final pre-PR check.
  - Keep edits to shared files minimal.

### Democratic Consensus & Human Escalation (5–10 min cap)

- Participating agents spend **at most 5–10 minutes** total reading, verifying, and double-checking docs and code changes for flaws.
- Consensus requires a **majority (`>= 2/3`)** with **zero unresolved correctness or integrity blockers**.
- If unresolved within 5–10 minutes (or any blocker persists), immediately halt debate, preserve worktrees untouched, and write a human-readable `ESCALATION-<topic>.md` containing full history, participant votes, competing options with trade-offs, affected files, and the decision prompt for the user.

### Coding Principles Note

Agents working in this repo should loosely acknowledge these coding principles (applied proportionally to C coursework, without over-engineering): **DRY** (Don't repeat yourself), **KISS** (Keep it simple sillyhead), **TDD** (Test-driven-development), **DOTW** (Do one thing well), **YAGNI** (You aren't going to need it), **BDUF** (Big design up front), **SOLID** (Single responsibility principle, Open-closed principle, Liskov's Substitution principle, Interface Segregation, Dependency inversion principle), **PPPPP** (Prior preparation prevents poor performance), and **SUMRA** (Straight up making random acronyms).

## When you finish

Report to the user: the branch, the PR link, the commands you ran and their
results (paste failures, don't summarize them away), and anything you left
undone or weren't sure about.
