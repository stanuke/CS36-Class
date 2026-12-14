#!/usr/bin/env python3
"""Propose CHANGES.md updates as stacked maintain/changes-tracker PRs.

Never pushes to main and never force-pushes. Bot PRs already open are left
alone: a new PR stacks on the top one so each diff shows only the new delta.
A branch left without a PR (PR creation failed) is reused on the next run.
--dry-run prints the plan and changes nothing on GitHub.
"""

from __future__ import annotations

import argparse
import difflib
import json
import os
import re
import subprocess
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

sys.path.insert(0, str(Path(__file__).resolve().parent))
import update_changes as uc  # noqa: E402

BASE_BRANCH = "maintain/changes-tracker"
BRANCH_RE = re.compile(r"^maintain/changes-tracker(?:-([2-9]|[1-9]\d+))?$")
PREFIX = "maintain(changes-tracker):"
MAX_DEPTH = 3
MAX_BULLETS = 5
BOT_NAME = "github-actions[bot]"
BOT_EMAIL = "41898282+github-actions[bot]@users.noreply.github.com"
ACTIONS_PR_SETTING = ('Settings → Actions → General → Workflow permissions → '
                      '"Allow GitHub Actions to create and approve pull requests"')


@dataclass
class BotPR:
    number: int
    head: str
    base: str
    merged: bool = False      # only meaningful for closed PRs


@dataclass
class Plan:
    action: str               # "new" PR or "append" to the top PR
    branch: str               # branch to push
    start: str                # branch the commit is built on
    pr_base: str              # base of the new PR
    stacked_on: int | None    # PR the new one stacks on
    append_to: int | None     # PR that gets the extra commit
    depth: int                # open bot PRs after this run


# --- Pure planning (unit-tested) ---------------------------------------------


def branch_name(i: int) -> str:
    """maintain/changes-tracker, then -2, -3, ..."""
    return BASE_BRANCH if i == 1 else f"{BASE_BRANCH}-{i}"


def latest_by_head(closed: list[BotPR]) -> dict[str, BotPR]:
    """Newest closed PR per branch (branch names get reused)."""
    out: dict[str, BotPR] = {}
    for pr in sorted(closed, key=lambda p: p.number):
        out[pr.head] = pr
    return out


def stack_chain(open_prs: list[BotPR]) -> list[BotPR]:
    """Open bot PRs from main upward (bottom first)."""
    by_base: dict[str, BotPR] = {}
    for pr in sorted(open_prs, key=lambda p: p.number):
        by_base.setdefault(pr.base, pr)
    chain: list[BotPR] = []
    current = "main"
    while current in by_base and len(chain) <= len(open_prs):
        pr = by_base[current]
        chain.append(pr)
        current = pr.head
    return chain


def pick_branch(remote: set[str], taken: set[str], reusable: Callable[[str], bool]) -> str:
    """First name not on an open PR: missing remotely, merged into main, or never PR'd (failed run)."""
    for i in range(1, 100):
        name = branch_name(i)
        if name in taken:
            continue
        if name not in remote or reusable(name):
            return name
    raise RuntimeError("no free maintain/changes-tracker-N branch name")


def reusable(name: str, closed_by_head: dict[str, BotPR], is_merged: Callable[[str], bool]) -> bool:
    """Merged into main, or never PR'd (a run whose PR creation failed): build on it again."""
    return is_merged(name) or name not in closed_by_head


def plan_retargets(open_prs: list[BotPR], closed_by_head: dict[str, BotPR],
                   is_merged: Callable[[str], bool]) -> tuple[list[tuple[BotPR, str]], list[tuple[BotPR, int | None]]]:
    """(PRs to retarget, new base) and (orphans to close, their closed base PR).

    A merged base is followed to where it merged (another bot branch or main);
    a base closed unmerged leaves an orphan whose diff is wrong: close it.
    """
    open_heads = {p.head for p in open_prs}
    moves: list[tuple[BotPR, str]] = []
    orphans: list[tuple[BotPR, int | None]] = []
    for pr in open_prs:
        base: str | None = pr.base
        seen: set[str] = set()
        dead: int | None = None
        while base is not None and base != "main" and base not in open_heads:
            if base in seen:
                base = None
                break
            seen.add(base)
            last = closed_by_head.get(base)
            if last and last.merged:
                base = last.base                 # follow where it merged
            elif is_merged(base):
                base = "main"                    # already in main
            else:
                dead = last.number if last else None
                base = None
        if base is None:
            orphans.append((pr, dead))
        elif base != pr.base:
            moves.append((pr, base))
    return moves, orphans


def plan_stack(open_prs: list[BotPR], remote: set[str],
               reusable: Callable[[str], bool], max_depth: int = MAX_DEPTH) -> Plan:
    """New PR on top of the stack, or append to the top PR when the stack is full."""
    chain = stack_chain(open_prs)
    if chain and len(open_prs) >= max_depth:   # cap counts every open bot PR
        top = chain[-1]
        return Plan("append", top.head, top.head, top.base, None, top.number, len(open_prs))
    start = chain[-1].head if chain else "main"
    branch = pick_branch(remote, {p.head for p in open_prs}, reusable)
    stacked_on = chain[-1].number if chain else None
    return Plan("new", branch, start, start, stacked_on, None, len(open_prs) + 1)


def should_defer(event: str, release_running: bool) -> bool:
    """Event runs wait for the post-release run while a release is building."""
    return event not in ("workflow_run", "workflow_dispatch", "") and release_running


# --- Semantic summary of a CHANGES.md diff (unit-tested) ---------------------


def _rows(text: str, section: str) -> list[list[str]]:
    _, sections, _ = uc.split_sections(text)
    return uc.parse_table(sections.get(section, []))[1]


def summarize_changes(old: str, new: str) -> list[str]:
    """Short bullets: active version, releases, PR status/rows, issues."""
    bullets: list[str] = []

    # Active version.
    def active(text: str) -> str | None:
        rows = _rows(text, uc.SEC_ACTIVE)
        return uc.extract_version_from_text(rows[0][0]) if rows else None
    if active(old) != active(new):
        bullets.append(f"active {active(old) or '—'} → {active(new) or '—'}")

    # New releases.
    def tags(text: str) -> list[str]:
        return [t for t in (uc.extract_version_from_text(r[0]) for r in _rows(text, uc.SEC_RELEASES)) if t]
    old_tags = set(tags(old))
    bullets += [f"+ release {t}" for t in reversed(tags(new)) if t not in old_tags]

    # PR rows: status changes, new rows, release cells.
    def prs(text: str) -> dict[int, list[str]]:
        out: dict[int, list[str]] = {}
        for row in _rows(text, uc.SEC_CHANGES):
            num = uc.extract_first_number(row[4]) if len(row) >= 7 else None
            if num is not None:
                out.setdefault(num, row)
        return out
    old_prs, new_prs = prs(old), prs(new)
    for num in sorted(new_prs):
        row = new_prs[num]
        status = uc.first_word(row[5]) or row[5]
        if num not in old_prs:
            bullets.append(f"+ #{num} {status}")
            continue
        old_status = uc.first_word(old_prs[num][5]) or old_prs[num][5]
        if old_status != status:
            bullets.append(f"#{num} {old_status} → {status}")
        elif old_prs[num][1] != row[1] and row[1] != "—":
            bullets.append(f"#{num} in {row[1]}")
    bullets += [f"− #{num} row" for num in sorted(set(old_prs) - set(new_prs))]

    # Issues opened / closed.
    def issues(text: str) -> set[int]:
        return {n for n in (uc.extract_first_number(r[0]) for r in _rows(text, uc.SEC_OPEN)) if n}
    old_iss, new_iss = issues(old), issues(new)
    bullets += [f"#{n} closed" for n in sorted(old_iss - new_iss)]
    bullets += [f"#{n} opened" for n in sorted(new_iss - old_iss)]

    # Prose the generator rewrote: hand notes folded into rows, the how-to note.
    def notes(text: str) -> set[int]:
        return set(uc.parse_changes_text(text).pr_notes)
    bullets += [f"#{n} note → row" for n in sorted(notes(old) - notes(new))]
    if uc.split_sections(old)[0] != uc.split_sections(new)[0]:
        bullets.append("preamble updated")
    return bullets or ["CHANGES.md refreshed"]


def pr_title(bullets: list[str]) -> str:
    more = f" (+{len(bullets) - 1} more)" if len(bullets) > 1 else ""
    return f"{PREFIX} {bullets[0]}{more}"


def pr_body(bullets: list[str], stacked_on: int | None) -> str:
    """One summary line, ≤5 bullets, stack note, scope note."""
    lines = [f"Automated CHANGES.md update ({len(bullets)} change{'s' if len(bullets) != 1 else ''}).", ""]
    lines += [f"- {b}" for b in bullets[:MAX_BULLETS]]
    if len(bullets) > MAX_BULLETS:
        lines.append(f"- +{len(bullets) - MAX_BULLETS} more")
    lines.append("")
    if stacked_on:
        lines.append(f"Stacked on #{stacked_on} — merge it first.")
    lines.append("Only CHANGES.md changed.")
    return "\n".join(lines) + "\n"


def commit_message(bullets: list[str]) -> str:
    return pr_title(bullets) + "\n\n" + "\n".join(f"- {b}" for b in bullets) + "\n"


def append_comment(bullets: list[str]) -> str:
    more = f" (+{len(bullets) - 1} more)" if len(bullets) > 1 else ""
    return f"{PREFIX} appended {bullets[0]}{more}; stack is full ({MAX_DEPTH})."


# --- git / gh plumbing ---------------------------------------------------------


def sh(args: list[str], cwd: Path | None = None, check: bool = True) -> subprocess.CompletedProcess[str]:
    """Run a command, capture text output."""
    res = subprocess.run(args, cwd=str(cwd) if cwd else None, text=True, capture_output=True)
    if check and res.returncode != 0:
        raise RuntimeError(f"{' '.join(args)} failed:\n{res.stderr.strip()}")
    return res


def gh_lines(path: str) -> list[dict]:
    """GET a paginated pulls list; one JSON object per bot PR."""
    jq = ('.[] | select(.head.ref | startswith("maintain/")) | '
          '{number, head: .head.ref, base: .base.ref, repo: .head.repo.full_name, merged: (.merged_at != null)}')
    out = sh(["gh", "api", path, "--paginate", "--jq", jq]).stdout
    return [json.loads(line) for line in out.splitlines() if line.strip()]


def bot_prs(repo: str, state: str) -> list[BotPR]:
    """Bot PRs (same repo, allowed branch names) in one state."""
    return [BotPR(d["number"], d["head"], d["base"], d["merged"])
            for d in gh_lines(f"repos/{repo}/pulls?state={state}&per_page=100")
            if d["repo"] == repo and BRANCH_RE.match(d["head"])]


def release_running(repo: str) -> bool:
    """A release.yml run on main is queued or in progress."""
    out = sh(["gh", "api", f"repos/{repo}/actions/workflows/release.yml/runs?branch=main&per_page=10",
              "--jq", '[.workflow_runs[] | select(.status != "completed")] | length']).stdout
    return out.strip() not in ("", "0")


def is_ancestor(a: str, b: str) -> bool:
    return sh(["git", "merge-base", "--is-ancestor", a, b], check=False).returncode == 0


def safe_push(commit: str, branch: str) -> None:
    """Plain push (never --force) to an allowed maintain/ branch only."""
    if not BRANCH_RE.match(branch):
        raise RuntimeError(f"refusing to push to {branch!r}")
    sh(["git", "push", "origin", f"{commit}:refs/heads/{branch}"])


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("--repo", default="", help="owner/repo (default: GITHUB_REPOSITORY or origin)")
    p.add_argument("--dry-run", action="store_true", help="print the plan; change nothing remote")
    p.add_argument("--no-fetch", action="store_true", help="skip git fetch")
    p.add_argument("--retarget-only", action="store_true", help="fix stacked PR bases, then stop")
    p.add_argument("--event", default=os.environ.get("GITHUB_EVENT_NAME", ""), help="triggering event")
    p.add_argument("--max-depth", type=int, default=MAX_DEPTH)
    args = p.parse_args(argv)
    root = Path.cwd()
    repo = args.repo or uc.detect_repo(root)
    tag = "[dry-run] " if args.dry_run else ""

    # 1. Fresh refs and the bot PRs that exist.
    if not args.no_fetch:
        sh(["git", "fetch", "origin", "--prune", "--tags", "+refs/heads/*:refs/remotes/origin/*"])
    open_prs = bot_prs(repo, "open")
    closed_by_head = latest_by_head(bot_prs(repo, "closed"))
    remote = {line.split("refs/heads/", 1)[1] for line in
              sh(["git", "ls-remote", "--heads", "origin", "refs/heads/maintain/*"]).stdout.splitlines()}
    print(f"open bot PRs: {[(x.number, x.head, x.base) for x in open_prs] or 'none'}")

    # 2. Fix stacked bases (GitHub won't: branches are kept on merge).
    def merged(branch: str) -> bool:
        return branch in remote and is_ancestor(f"origin/{branch}", "origin/main")
    moves, orphans = plan_retargets(open_prs, closed_by_head, merged)
    for pr, base in moves:
        print(f"{tag}retarget #{pr.number}: {pr.base} → {base}")
        if not args.dry_run:  # gh pr edit fails here (Projects classic), so use REST
            sh(["gh", "api", "-X", "PATCH", f"repos/{repo}/pulls/{pr.number}", "-f", f"base={base}"])
        pr.base = base
    for pr, dead in orphans:
        print(f"{tag}close orphan #{pr.number} (base {pr.base} closed unmerged)")
        if not args.dry_run:
            gone = f"#{dead}" if dead else f"`{pr.base}`"
            sh(["gh", "api", "-X", "POST", f"repos/{repo}/issues/{pr.number}/comments", "-f",
                f"body={PREFIX} closed: its base {gone} was closed unmerged; a fresh PR replaces it."])
            sh(["gh", "api", "-X", "PATCH", f"repos/{repo}/pulls/{pr.number}", "-f", "state=closed"])
        closed_by_head[pr.head] = BotPR(pr.number, pr.head, pr.base, False)
    gone_nums = {o.number for o, _ in orphans}
    open_prs = [pr for pr in open_prs if pr.number not in gone_nums]
    if args.retarget_only:
        return 0

    # 3. A release is building: the workflow_run after it covers this event too.
    if should_defer(args.event, release_running(repo)):
        print(f"release run in progress; skipping this {args.event} run.")
        return 0

    # 4. Plan: new stacked PR or append to the top one.
    plan = plan_stack(open_prs, remote, lambda n: reusable(n, closed_by_head, merged), args.max_depth)
    tip = f"origin/{plan.branch}" if plan.action == "new" and plan.branch in remote else None
    print(f"plan: {plan}" + (f" (reusing existing {plan.branch})" if tip else ""))

    # 5. Regenerate CHANGES.md on the start branch in a throwaway worktree.
    work = Path(tempfile.mkdtemp(prefix="changes-tracker-"))
    sh(["git", "worktree", "add", "--detach", str(work), f"origin/{plan.start}"])
    try:
        changes = work / "CHANGES.md"
        old = changes.read_text(encoding="utf-8") if changes.exists() else ""
        sh([sys.executable, "-B", str(Path(__file__).with_name("update_changes.py")),
            "--changes-file", str(changes), "--case-study-dir", str(root / "Assignments/Case-Study"),
            "--repo-root", str(root), "--repo", repo])
        new = changes.read_text(encoding="utf-8")
        if new == old:
            print(f"CHANGES.md already up to date on {plan.start}.")
            return 0

        bullets = summarize_changes(old, new)
        print(f"{tag}title: {pr_title(bullets)}")
        print(pr_body(bullets, plan.stacked_on if plan.action == "new" else None))
        if args.dry_run:
            sys.stdout.writelines(difflib.unified_diff(
                old.splitlines(True), new.splitlines(True), "a/CHANGES.md", "b/CHANGES.md", n=0))
            return 0

        # 6. Commit on start; an existing branch tip becomes a parent so the push stays fast-forward.
        sh(["git", "add", "CHANGES.md"], cwd=work)
        tree = sh(["git", "write-tree"], cwd=work).stdout.strip()
        start = f"origin/{plan.start}"
        if tip and is_ancestor(start, tip) and sh(["git", "rev-parse", f"{tip}^{{tree}}"]).stdout.strip() == tree:
            print(f"{plan.branch} already has this update; retrying the PR.")
        else:
            parents = ([tip] if tip and not is_ancestor(tip, start) else []) + [start]
            commit = sh(["git", "-c", f"user.name={BOT_NAME}", "-c", f"user.email={BOT_EMAIL}", "commit-tree",
                         tree, *[a for x in parents for a in ("-p", x)], "-m", commit_message(bullets)],
                        cwd=work).stdout.strip()
            safe_push(commit, plan.branch)

        # 7. Open the PR, or note the extra commit on the full stack's top PR.
        # PRs made with GITHUB_TOKEN don't trigger test.yml; fine, only CHANGES.md changes.
        if plan.action == "append":
            sh(["gh", "api", "-X", "POST", f"repos/{repo}/issues/{plan.append_to}/comments",
                "-f", f"body={append_comment(bullets)}"])
            print(f"appended to #{plan.append_to}")
            return 0
        res = sh(["gh", "api", "-X", "POST", f"repos/{repo}/pulls", "-f", f"title={pr_title(bullets)}",
                  "-f", f"head={plan.branch}", "-f", f"base={plan.pr_base}",
                  "-f", f"body={pr_body(bullets, plan.stacked_on)}", "--jq", ".html_url"], check=False)
        if res.returncode != 0:  # branch stays; the next run reuses it and retries
            if "not permitted to create" in (res.stdout + res.stderr):
                print(f"::error::Pushed {plan.branch} but Actions may not open PRs. Enable {ACTIONS_PR_SETTING}.")
            else:
                print(f"::error::Pushed {plan.branch} but PR creation failed: {res.stderr.strip() or res.stdout.strip()}")
            return 1
        print(f"opened {res.stdout.strip()}")
        return 0
    finally:
        sh(["git", "worktree", "remove", "--force", str(work)], check=False)


if __name__ == "__main__":
    raise SystemExit(main())
