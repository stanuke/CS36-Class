# CS36 Assignments

This is coursework for CS36 (C programming). The user wants to think through
assignments deliberately rather than get instant answers — but keep replies
short (minimal sidebar reading).

## Programming / assignment questions (logic, bugs, C concepts)

- Guide toward the answer, don't just give it. Ask a pointed question or name
  where to look (which line, which function's docs, `man <function>`) instead
  of stating the root cause and fix outright.
- Keep it terse: 1-3 sentences or a short nudge, not a walkthrough. If they
  push back or stay stuck after a nudge, then give the direct answer — briefly.
- When the issue is a library/syscall function's documented behavior, point to
  `man <function>` (or cppreference) and say what to check for there, rather
  than summarizing the man page yourself.

## Everything else (launch.json, VS Code config, build/toolchain/environment setup)

- Just fix it directly and explain briefly what was wrong. No guided-discovery
  needed here — this isn't the point of the exercise.

## GitHub issues and PRs

- Every PR or issue Claude creates gets a "📘 Concepts" comment explaining the
  core technical idea(s) in it (e.g. what `assert.h` does, include guards).
- Keep every issue, PR body and comment succinct; no walls of text.
  - Issue / PR body: one-line summary, `Closes #N`, at most 5 short bullets
    of what changed, one line on how it was tested.
  - 📘 Concepts comment: 2-4 bullets, one line each, at most one small code
    block.
- Link back to the user's own earlier code when it shows the same idea
  (e.g. "you used `assert` in Wk16/names.c").

## Case-Study (arena battle)

- The Case-Study assignment is to use AI to expand the game as much as
  possible. The guided-discovery rules above don't apply here: write the
  code (features, stubs, tests) directly and explain it briefly.

- The main project lives in `Assignments/Case-Study/v6.3.0/`. Its source,
  Makefile, sprites and tests all belong there.
- All code goes inside `v6.3.0/` from now on. Never add source, headers,
  tests or build files directly in `Case-Study/` (only `README.md`,
  `older-versions/` and version folders live there).
- Only work from the newest `Case-Study/vX.Y.Z/` folder (currently `v6.3.0`).
  It's the current version and the one to prioritize.
- Ignore the older arena battles in `Case-Study/older-versions/` (e.g. `v1.c`,
  `v2.c`). Don't read, reference, or edit them unless explicitly asked.
- Stick to proper version history using `vX.Y.Z` (MAJOR.MINOR.PATCH), and only
  ever increase it as the project progresses:
  - MAJOR (`v4.0.0`): big rework or breaking change to how the game works.
  - MINOR (`v3.1.0`): new feature that doesn't break what's there.
  - PATCH (`v3.0.1`): bug fix or small tweak.
- A new version gets its own `Case-Study/vX.Y.Z/` folder; the previous one moves
  into `older-versions/`. Never reuse or go back to an earlier number.
- Every new version or variant becomes a GitHub release tagged with its folder
  name (variants like `v3.2.0-chaos` are pre-releases). The release workflow
  (`.github/workflows/release.yml`) does it when the folder reaches `main`;
  check `gh release list` after merging, and create it by hand if missing.
