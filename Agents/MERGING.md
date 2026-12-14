# Merging PRs: procedure and troubleshooting

For any agent asked to merge pull requests in this repo. Read `AGENTS.md`
first. Merge only when the user asks you to; otherwise the user merges.

## Procedure

1. **Survey.** `gh pr list`, then for each PR: base, head, files, mergeable.
   ```bash
   gh pr view N --json baseRefName,headRefName,mergeable,files
   ```
   Read each PR's description and comments, and its linked issue. They tell
   you what the code is *for*, which you need to resolve conflicts.
2. **Pick an order.** One PR at a time. Follow this precedence:
   1. Independent CI/infra/docs PRs that touch no shared code files (e.g., `#49` syncing `CHANGES.md` before or alongside `#44`).
   2. Base feature PRs before any stacked dependent PRs.
   3. Stacked dependent PRs (once their base lands and they are retargeted to `main`).
   4. Consolidated tracker/`CHANGES.md` updates (prefer consolidating rather than duplicating across feature PRs).
3. **For each PR, in its own worktree** (never switch branches in the shared
   folder `/workspaces/ai-sandbox/CS36-Class`):
   ```bash
   git fetch origin
   git worktree add /tmp/cs36-merge-<name> <branch>
   cd /tmp/cs36-merge-<name>
   git merge origin/main            # merge commit; never rebase or force-push
   ```
4. **Test locally** in the newest version folder:
   ```bash
   ./build.sh && make clean && make test
   ```
5. **Push and wait for CI.** Don't merge on a red or missing check.
   ```bash
   git push origin <branch>
   gh pr checks N --watch
   ```
6. **Merge:** `gh pr merge N --merge` (a merge commit, as in the rest of the history).
7. **Clean up:** delete the remote branch (`git push origin --delete <branch>`),
   unless another open PR uses it as its base. Remove your worktree
   (`git worktree remove /tmp/cs36-merge-<name>`).
8. **Repeat from step 3** for the next PR. `main` has moved, so merge it in again.

## Stacked PRs

- Avoid stacking unrelated work. Stack (base one PR on another's branch) only when both are part of the same feature and one can't work without the other; otherwise, branch directly from `origin/main`.
- Before merging the lower PR, retarget the upper one to `main` (see troubleshooting). Delete the lower branch only after that.
- After retargeting, merge `main` into the upper branch and test again.
- Never resolve `CHANGES.md` conflicts blindly with `git checkout --ours/--theirs`; reconcile against live `gh pr list` / `gh release list` (or re-run `.github/scripts/update_changes.py` once `#44` lands).

## Resolving conflicts

The goal is to **keep what both sides were trying to do**.

1. See what each side changed relative to the common ancestor:
   ```bash
   git diff <branch>...origin/main -- <file>   # what main changed
   git diff origin/main...<branch> -- <file>   # what the branch changed
   ```
2. Read the PR notes and issues for both changes. Write a version that does both.
3. **Never** resolve with `git checkout --ours/--theirs` on a whole file
   unless you have checked that the other side has nothing the kept side lacks
   (e.g. `diff` the two versions). Say what you checked in the PR.
4. If the two changes truly contradict each other (a design decision), stop
   and ask the user. Don't guess.
5. Rebuild and run every test before committing the merge.
6. Note the resolution in the PR: one short bullet per conflicted file.

## Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| `gh pr edit N --base main` fails with `GraphQL: Projects (classic) is being deprecated` | A `gh` bug with classic Projects | `gh api -X PATCH repos/stanuke/CS36-Class/pulls/N -f base=main` |
| Golden UI tests pass locally but fail in CI from round 1 | Two `randomRoll()` calls in one function call's arguments; C leaves the order to the compiler, so it differs between machines | Roll into local variables in a fixed order first (fixed in `3e75033`). Don't regenerate the expected files to "fix" it |
| UI tests fail on a Mac | `rand()` gives a different sequence outside glibc | Run in Linux (the devcontainer or Docker) |
| UI test output changed after a real game change | Expected files are stale | Read the diff, check the numbers, then `tests/ui/run_ui_tests.sh --update` and say why in the PR |
| `fatal: '<branch>' is already checked out at '/tmp/...'` | Another worktree has that branch | Use your own: `git worktree add --detach /tmp/cs36-merge-x origin/<branch>`, push with `git push origin HEAD:<branch>`. `git fetch` first so you don't overwrite newer commits |
| `git pull --ff-only` fails in the shared folder | Local `main` has commits not on GitHub | `git pull --rebase origin main`, then push or tell the user. Never `reset --hard` |
| `untracked working tree files would be overwritten` | Someone's new file isn't committed yet | Stop and find whose it is (`git status -uall`). Don't delete it |
| A commit landed on the wrong branch | Two agents switched branches in the same folder | `git branch -f <right-branch> <commit>` (if not checked out elsewhere), then move the wrong branch back. Use worktrees from then on |
| New files missing from a commit | This clone hides untracked files (`status.showUntrackedFiles=no`) | Always `git status -uall` before committing |
| CI red only on the combat PR before #2 was finished | Expected: stubs fail their tests | Not a merge problem; don't "fix" tests to pass |

## Report back

For each PR: merged or not (and why), merge commit, conflicts and how each was
resolved, local test results, CI run link. Paste failing output as is. Keep PR
comments short (see `Assignments/CLAUDE.md`).
