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
- Keep it minimal: mostly short prose and bullets. At most 1-2 code blocks,
  3 only if absolutely necessary.
- Link back to the user's own earlier code when it shows the same idea
  (e.g. "you used `assert` in Wk16/names.c").
