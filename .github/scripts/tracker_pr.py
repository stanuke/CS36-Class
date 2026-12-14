#!/usr/bin/env python3
"""Propose CHANGES.md updates as stacked maintain/changes-tracker PRs.

Never pushes to main and never force-pushes. Bot PRs already open are left
alone: a new PR stacks on the top one so each diff shows only the new delta.
--dry-run prints the plan and changes nothing on GitHub.
"""

from __future__ import annotations

import argparse
import difflib
import json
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


def pick_branch(remote: set[str], taken: set[str], start: str,
                can_reuse: Callable[[str, str], bool]) -> str:
    """First free name: missing remotely, or present with nothing unmerged."""
    for i in range(1, 100):
        name = branch_name(i)
        if name in taken:
            continue
        if name not in remote or can_reuse(name, start):
            return name
    raise RuntimeError("no free maintain/changes-tracker-N branch name")


def plan_retargets(open_prs: list[BotPR], merged_heads: set[str],
                   is_merged: Callable[[str], bool]) -> list[BotPR]:
    """Open bot PRs whose base PR merged: they must point at main now."""
    open_heads = {p.head for p in open_prs}
    return [
        p for p in open_prs
        if p.base != "main" and p.base not in open_heads
        and (p.base in merged_heads or is_merged(p.base))
    ]


def plan_stack(open_prs: list[BotPR], remote: set[str],
               can_reuse: Callable[[str, str], bool], max_depth: int = MAX_DEPTH) -> Plan:
    """New PR on top of the stack, or append to the top PR when the stack is full."""
    chain = stack_chain(open_prs)
    if chain and len(chain) >= max_depth:
        top = chain[-1]
        return Plan("append", top.head, top.head, top.base, None, top.number, len(chain))
    start = chain[-1].head if chain else "main"
    branch = pick_branch(remote, {p.head for p in open_prs}, start, can_reuse)
    stacked_on = chain[-1].number if chain else None
    return Plan("new", branch, start, start, stacked_on, None, len(chain) + 1)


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


def is_ancestor(a: str, b: str) -> bool:
    return sh(["git", "merge-base", "--is-ancestor", a, b], check=False).returncode == 0


def safe_push(branch: str, cwd: Path) -> None:
    """Plain push (never --force) to an allowed maintain/ branch only."""
    if not BRANCH_RE.match(branch):
        raise RuntimeError(f"refusing to push to {branch!r}")
    sh(["git", "push", "origin", f"HEAD:refs/heads/{branch}"], cwd=cwd)


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("--repo", default="", help="owner/repo (default: GITHUB_REPOSITORY or origin)")
    p.add_argument("--dry-run", action="store_true", help="print the plan; change nothing remote")
    p.add_argument("--no-fetch", action="store_true", help="skip git fetch")
    p.add_argument("--max-depth", type=int, default=MAX_DEPTH)
    args = p.parse_args(argv)
    root = Path.cwd()
    repo = args.repo or uc.detect_repo(root)
    tag = "[dry-run] " if args.dry_run else ""

    # 1. Fresh refs and the bot PRs that exist.
    if not args.no_fetch:
        sh(["git", "fetch", "origin", "--prune", "--tags", "+refs/heads/*:refs/remotes/origin/*"])
    open_prs = [BotPR(d["number"], d["head"], d["base"])
                for d in gh_lines(f"repos/{repo}/pulls?state=open&per_page=100")
                if d["repo"] == repo and BRANCH_RE.match(d["head"])]
    merged_heads = {d["head"] for d in gh_lines(f"repos/{repo}/pulls?state=closed&per_page=100")
                    if d["merged"] and BRANCH_RE.match(d["head"])}
    remote = {line.split("refs/heads/", 1)[1] for line in
              sh(["git", "ls-remote", "--heads", "origin", "refs/heads/maintain/*"]).stdout.splitlines()}
    print(f"open bot PRs: {[(x.number, x.head, x.base) for x in open_prs] or 'none'}")

    # 2. Retarget PRs whose base PR merged (GitHub won't: branches are kept on merge).
    def merged(branch: str) -> bool:
        return branch in remote and is_ancestor(f"origin/{branch}", "origin/main")
    for pr in plan_retargets(open_prs, merged_heads, merged):
        print(f"{tag}retarget #{pr.number}: {pr.base} → main")
        if not args.dry_run:  # gh pr edit fails here (Projects classic), so use REST
            sh(["gh", "api", "-X", "PATCH", f"repos/{repo}/pulls/{pr.number}", "-f", "base=main"])
        pr.base = "main"

    # 3. Plan: new stacked PR or append to the top one.
    def can_reuse(name: str, start: str) -> bool:
        return merged(name) and is_ancestor(f"origin/{name}", f"origin/{start}")
    plan = plan_stack(open_prs, remote, can_reuse, args.max_depth)
    print(f"plan: {plan}")

    # 4. Regenerate CHANGES.md on the start branch in a throwaway worktree.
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

        # 5. Commit and push (fast-forward only).
        sh(["git", "-c", f"user.name={BOT_NAME}", "-c", f"user.email={BOT_EMAIL}",
            "commit", "-q", "-m", commit_message(bullets), "--", "CHANGES.md"], cwd=work)
        safe_push(plan.branch, work)

        # 6. Open the PR, or note the extra commit on the full stack's top PR.
        # PRs made with GITHUB_TOKEN don't trigger test.yml; fine, only CHANGES.md changes.
        if plan.action == "append":
            sh(["gh", "api", "-X", "POST", f"repos/{repo}/issues/{plan.append_to}/comments",
                "-f", f"body={append_comment(bullets)}"])
            print(f"appended to #{plan.append_to}")
            return 0
        res = sh(["gh", "api", "-X", "POST", f"repos/{repo}/pulls", "-f", f"title={pr_title(bullets)}",
                  "-f", f"head={plan.branch}", "-f", f"base={plan.pr_base}",
                  "-f", f"body={pr_body(bullets, plan.stacked_on)}", "--jq", ".html_url"], check=False)
        if res.returncode != 0:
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
