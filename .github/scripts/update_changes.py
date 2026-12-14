#!/usr/bin/env python3
"""Update CHANGES.md from GitHub PRs, issues, releases and Case-Study folders.

Facts (status, dates, releases, active version) come from GitHub; curated text
(summaries, status notes, extra rows, prose) is kept wherever it is still true.
Running it twice changes nothing the second time.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

SEMVER_RE = re.compile(r"^v(\d+)\.(\d+)\.(\d+)(?:-(.+))?$")
SEMVER_SEARCH_RE = re.compile(r"\b(v\d+\.\d+\.\d+(?:-[A-Za-z0-9._-]+)?)\b")
PR_LINK_NUM_RE = re.compile(r"\[#(\d+)\]\(")
HASH_NUM_RE = re.compile(r"#(\d+)\b")
ISSUE_CLOSING_RE = re.compile(
    r"\b(?:close[sd]?|fix(?:e[sd])?|resolve[sd]?)\s+#(\d+)\b", re.IGNORECASE
)
BRANCH_ISSUE_RE = re.compile(r"^[a-zA-Z]+/(\d+)(?:-|$)")
TITLE_ISSUE_RE = re.compile(r"(?:\bissue\s*#|\(#)(\d+)\)?", re.IGNORECASE)
DEPENDS_RE = re.compile(r"depends\s+on\s+(#\d+)", re.IGNORECASE)
PLANNED_VER_RE = re.compile(
    r"(?:proposed|planned)\s+version:\s*(?:next\s+)?\*{0,2}"
    r"(v\d+\.\d+\.\d+(?:-[A-Za-z0-9._-]+)?|MAJOR|MINOR|PATCH)\*{0,2}",
    re.IGNORECASE,
)

# Hand note above the Changes table: "2026-12-14 · [#52](url) (`branch`) · text".
PR_NOTE_RE = re.compile(r"^\d{4}-\d{2}-\d{2} · \[#(\d+)\]\([^)]*\)(?: \(`[^`]*`\))?(?: · (.*))?$", re.S)
NO_OPEN_CLAIM_RE = re.compile(r"\bno open issues\b", re.IGNORECASE)
HOW_TO_UPDATE = "**How to update:**"

# Bot branches (maintain/<agent>) never appear in the tracker itself.
BOT_BRANCH_PREFIX = "maintain/"

SEC_ACTIVE = "Active version"
SEC_RELEASES = "Releases"
SEC_CHANGES = "Changes (newest first)"
SEC_OPEN = "Open issues"
KNOWN_SECTIONS = (SEC_ACTIVE, SEC_RELEASES, SEC_CHANGES, SEC_OPEN)

DEFAULT_PREAMBLE = """\
# CHANGES.md: work tracker

What is being worked on, in which branch, under which issue and PR.
What each version *adds to the game* is in
[`Assignments/Case-Study/CHANGELOG.md`](Assignments/Case-Study/CHANGELOG.md);
this file does not repeat it.

**How to update:** updated automatically by
[`.github/workflows/changes-tracker.yml`](.github/workflows/changes-tracker.yml)
(dates are UTC: merge/close date, or open date for open PRs).
"""

DEFAULT_RELEASES_FOOTER = "Versions before v3.0.0 have no release (see CHANGELOG.md)."
DEFAULT_CHANGES_INTRO = '"Release" is the release that contains the change; "—" means none.'
GENERATED_OPEN_INTRO = "Open issues, oldest first. Planned versions are not final."
NONE_OPEN = "None open."


@dataclass
class ParsedChanges:
    preamble: str = DEFAULT_PREAMBLE.rstrip("\n")
    active_rows: list[list[str]] = field(default_factory=list)
    releases_footer: str = DEFAULT_RELEASES_FOOTER
    changes_intro: str = DEFAULT_CHANGES_INTRO
    pr_notes: dict[int, str] = field(default_factory=dict)   # per-PR hand notes in the intro
    changes_by_pr: dict[int, dict[str, str]] = field(default_factory=dict)
    changes_order: list[int] = field(default_factory=list)
    open_issues_prose: str = ""
    open_issues_had_table: bool = False
    open_issues_by_num: dict[int, dict[str, str]] = field(default_factory=dict)
    extra_sections: list[tuple[str, str]] = field(default_factory=list)


# --- Markdown helpers -------------------------------------------------------


def parse_version(tag: str) -> tuple[int, int, int, int, str]:
    """Sortable SemVer key; pre-releases sort before the final release."""
    match = SEMVER_RE.match(tag.strip())
    if not match:
        return (-1, -1, -1, 0, tag)
    major, minor, patch = int(match.group(1)), int(match.group(2)), int(match.group(3))
    suffix = match.group(4) or ""
    return (major, minor, patch, 0 if suffix else 1, suffix)


def split_md_row(line: str) -> list[str]:
    """Split a table row into trimmed cells, keeping escaped pipes."""
    text = line.strip()
    if text.startswith("|"):
        text = text[1:]
    if text.endswith("|") and not text.endswith("\\|"):
        text = text[:-1]

    cells: list[str] = []
    current: list[str] = []
    i = 0
    while i < len(text):
        ch = text[i]
        if ch == "\\" and i + 1 < len(text) and text[i + 1] == "|":
            current.append("\\|")
            i += 2
            continue
        if ch == "|":
            cells.append("".join(current).strip())
            current = []
        else:
            current.append(ch)
        i += 1
    cells.append("".join(current).strip())
    return cells


def md_row(cells: list[str]) -> str:
    """Join cells back into a table row."""
    return "| " + " | ".join(cells) + " |"


def sanitize_cell(text: str) -> str:
    """Collapse whitespace and escape bare pipes for a table cell."""
    collapsed = " ".join(text.split())
    return re.sub(r"(?<!\\)\|", r"\\|", collapsed)


def extract_first_number(cell: str) -> int | None:
    """First #N in a cell (link form preferred)."""
    match = PR_LINK_NUM_RE.search(cell)
    if match:
        return int(match.group(1))
    num_match = HASH_NUM_RE.search(cell)
    return int(num_match.group(1)) if num_match else None


def is_separator_row(cells: list[str]) -> bool:
    return bool(cells) and all(re.fullmatch(r":?-{3,}:?", c) for c in cells)


def parse_table(lines: list[str]) -> tuple[list[str], list[list[str]], list[str]]:
    """Split section lines into (text before table, data rows, text after)."""
    before: list[str] = []
    rows: list[list[str]] = []
    after: list[str] = []
    state = "before"
    for line in lines:
        is_row = line.strip().startswith("|")
        if state == "before" and is_row:
            state = "table"
        elif state == "table" and not is_row:
            state = "after"
        if state == "before":
            before.append(line)
        elif state == "table":
            cells = split_md_row(line)
            if not is_separator_row(cells):
                rows.append(cells)
        else:
            after.append(line)
    return before, rows[1:], after  # rows[0] is the header


def paragraphs(text: str) -> list[str]:
    """Blank-line separated paragraphs."""
    return [p.strip() for p in re.split(r"\n\s*\n", text) if p.strip()]


def refresh_preamble(preamble: str) -> str:
    """Swap a hand-written 'How to update' paragraph for the automated one."""
    auto = next(p for p in paragraphs(DEFAULT_PREAMBLE) if p.startswith(HOW_TO_UPDATE))
    return "\n\n".join(auto if p.startswith(HOW_TO_UPDATE) else p for p in paragraphs(preamble))


def first_word(text: str) -> str:
    match = re.match(r"\s*([A-Za-z]+)", text)
    return match.group(1).lower() if match else ""


# --- Parse the existing file -----------------------------------------------


def split_sections(content: str) -> tuple[list[str], dict[str, list[str]], list[str]]:
    """Split text into (preamble lines, lines per '## ' section, section order)."""
    sections: dict[str, list[str]] = {}
    order: list[str] = []
    preamble_lines: list[str] = []
    current: str | None = None
    for line in content.splitlines():
        if line.startswith("## "):
            current = line[3:].strip()
            sections[current] = []
            order.append(current)
        elif current is None:
            preamble_lines.append(line)
        else:
            sections[current].append(line)
    return preamble_lines, sections, order


def parse_changes_text(content: str) -> ParsedChanges:
    """Parse CHANGES.md text, keeping everything curated."""
    parsed = ParsedChanges()
    preamble_lines, sections, order = split_sections(content)
    parsed.preamble = "\n".join(preamble_lines).strip() or parsed.preamble

    # Active version: raw rows (curated descriptors and extra rows).
    _, parsed.active_rows, _ = parse_table(sections.get(SEC_ACTIVE, []))

    # Releases: only the footer is curated.
    _, _, rel_after = parse_table(sections.get(SEC_RELEASES, []))
    parsed.releases_footer = "\n".join(rel_after).strip() or DEFAULT_RELEASES_FOOTER

    # Changes: intro prose, rows by PR number, row order.
    ch_before, ch_rows, _ = parse_table(sections.get(SEC_CHANGES, []))
    parsed.changes_intro = "\n".join(ch_before).strip() or DEFAULT_CHANGES_INTRO
    for para in paragraphs(parsed.changes_intro):
        note = PR_NOTE_RE.match(para)
        if note:
            parsed.pr_notes[int(note.group(1))] = " ".join((note.group(2) or "").split()).rstrip(".")
    for row in ch_rows:
        if len(row) < 7:
            continue
        pr_num = extract_first_number(row[4])
        if pr_num is None or pr_num in parsed.changes_by_pr:
            continue
        parsed.changes_order.append(pr_num)
        parsed.changes_by_pr[pr_num] = dict(
            zip(("date", "release", "branch", "issue", "pr", "status", "summary"), row)
        )

    # Open issues: intro prose and curated depends/planned cells.
    op_lines = sections.get(SEC_OPEN, [])
    op_before, op_rows, op_after = parse_table(op_lines)
    parsed.open_issues_had_table = any(line.strip().startswith("|") for line in op_lines)
    prose = op_before if parsed.open_issues_had_table else op_before + op_after
    parsed.open_issues_prose = "\n".join(prose).strip()
    for row in op_rows:
        if len(row) < 4:
            continue
        num = extract_first_number(row[0])
        if num is None:
            continue
        parsed.open_issues_by_num[num] = {
            "title": row[1],
            "depends_on": row[2],
            "planned_version": row[3],
        }

    # Unknown sections are kept verbatim at the end.
    for name in order:
        if name not in KNOWN_SECTIONS:
            parsed.extra_sections.append((name, "\n".join(sections[name]).strip()))
    return parsed


def parse_existing_changes(path: Path) -> ParsedChanges:
    """Parse CHANGES.md from disk (defaults if missing)."""
    if not path.exists():
        return ParsedChanges(open_issues_prose=NONE_OPEN)
    return parse_changes_text(path.read_text(encoding="utf-8"))


# --- GitHub and git data ----------------------------------------------------


def run_cmd(args: list[str], cwd: Path | None = None, check: bool = True) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        args, cwd=str(cwd) if cwd else None, text=True, capture_output=True, check=check
    )


def detect_repo(repo_root: Path) -> str:
    """owner/repo from GITHUB_REPOSITORY or the origin remote."""
    env_repo = os.environ.get("GITHUB_REPOSITORY", "").strip()
    if env_repo:
        return env_repo
    res = run_cmd(["git", "remote", "get-url", "origin"], cwd=repo_root, check=False)
    if res.returncode == 0:
        match = re.search(r"github\.com[:/]([^/]+/[^/.]+?)(?:\.git)?$", res.stdout.strip())
        if match:
            return match.group(1)
    return "stanuke/CS36-Class"


def fetch_github_data(repo: str, repo_root: Path) -> dict[str, Any]:
    """Read-only gh calls: all PRs, issues and releases."""
    prs_json = run_cmd(
        ["gh", "pr", "list", "--repo", repo, "--state", "all", "--limit", "500", "--json",
         "number,title,state,headRefName,baseRefName,createdAt,mergedAt,closedAt,url,body,mergeCommit"],
        cwd=repo_root,
    ).stdout
    issues_json = run_cmd(
        ["gh", "issue", "list", "--repo", repo, "--state", "all", "--limit", "500", "--json",
         "number,title,state,createdAt,closedAt,url,body"],
        cwd=repo_root,
    ).stdout
    releases_json = run_cmd(
        ["gh", "api", f"repos/{repo}/releases", "--paginate", "--jq", ".[]"], cwd=repo_root
    ).stdout
    releases = [json.loads(line) for line in releases_json.splitlines() if line.strip()]
    return {"prs": json.loads(prs_json), "issues": json.loads(issues_json), "releases": releases}


def list_version_folders(case_study_dir: Path) -> list[str]:
    """vX.Y.Z folder names, oldest first."""
    if not case_study_dir.is_dir():
        return []
    versions = [p.name for p in case_study_dir.iterdir() if p.is_dir() and SEMVER_RE.match(p.name)]
    return sorted(versions, key=parse_version)


def resolve_release_commit(release: dict[str, Any], repo_root: Path) -> str | None:
    """Commit a release tag points at (local tag first)."""
    tag = release.get("tag_name", "")
    if tag:
        res = run_cmd(["git", "rev-parse", "--verify", f"refs/tags/{tag}^{{commit}}"],
                      cwd=repo_root, check=False)
        if res.returncode == 0:
            return res.stdout.strip()
    target = release.get("target_commitish", "")
    if re.fullmatch(r"[0-9a-fA-F]{40}", target or ""):
        return target
    return None


def is_git_ancestor(ancestor: str, descendant: str, repo_root: Path) -> bool | None:
    res = run_cmd(["git", "merge-base", "--is-ancestor", ancestor, descendant],
                  cwd=repo_root, check=False)
    if res.returncode == 0:
        return True
    if res.returncode == 1:
        return False
    return None


def map_prs_to_releases(
    prs: list[dict[str, Any]],
    releases: list[dict[str, Any]],
    repo_root: Path | None,
    explicit_map: dict[str, str] | None = None,
) -> dict[int, str]:
    """Each merged PR -> first release containing it (git ancestry, else time)."""
    if explicit_map is not None:
        return {int(k): v for k, v in explicit_map.items()}

    ordered_releases = sorted(
        [r for r in releases if not r.get("draft")],
        key=lambda r: (r.get("published_at") or r.get("created_at") or "",
                       parse_version(r.get("tag_name", ""))),
    )
    release_commits: dict[str, str | None] = {}
    if repo_root is not None and (repo_root / ".git").exists():
        for rel in ordered_releases:
            release_commits[rel["tag_name"]] = resolve_release_commit(rel, repo_root)

    pr_to_release: dict[int, str] = {}
    for pr in prs:
        if pr.get("state") != "MERGED":
            continue
        merge_oid = (pr.get("mergeCommit") or {}).get("oid")
        merged_at = pr.get("mergedAt") or ""
        for rel in ordered_releases:
            tag = rel["tag_name"]
            rel_commit = release_commits.get(tag)
            if repo_root is not None and merge_oid and rel_commit:
                anc = is_git_ancestor(merge_oid, rel_commit, repo_root)
                if anc is True:
                    pr_to_release[int(pr["number"])] = tag
                    break
                if anc is False:
                    continue
            rel_time = rel.get("published_at") or rel.get("created_at") or ""
            if merged_at and rel_time and merged_at <= rel_time:
                pr_to_release[int(pr["number"])] = tag
                break
    return pr_to_release


# --- Per-PR / per-issue facts ----------------------------------------------


def is_bot_pr(pr: dict[str, Any]) -> bool:
    return (pr.get("headRefName") or "").startswith(BOT_BRANCH_PREFIX)


def detect_pr_issue_numbers(pr: dict[str, Any], issues_by_num: dict[int, dict[str, Any]]) -> list[int]:
    """Issues a PR closes: body/title keywords, then branch name, then title tag."""
    pr_num = int(pr["number"])
    body = pr.get("body") or ""
    title = pr.get("title") or ""
    branch = pr.get("headRefName") or ""

    found: list[int] = []
    for source in (title, body):
        for m in ISSUE_CLOSING_RE.finditer(source):
            num = int(m.group(1))
            if num in issues_by_num and num != pr_num and num not in found:
                found.append(num)
    if found:
        return found

    branch_m = BRANCH_ISSUE_RE.match(branch)
    if branch_m:
        num = int(branch_m.group(1))
        if num in issues_by_num and num != pr_num:
            return [num]

    for m in TITLE_ISSUE_RE.finditer(title):
        num = int(m.group(1))
        if num in issues_by_num and num != pr_num and num not in found:
            found.append(num)
    return found


def format_issue_cell(pr: dict[str, Any], existing_row: dict[str, str] | None,
                      issues_by_num: dict[int, dict[str, Any]], repo: str) -> str:
    """Curated issue cell if set, else linked issues, else 'none'."""
    existing_issue = (existing_row or {}).get("issue", "").strip()
    if existing_issue and existing_issue not in {"none", "—"}:
        return existing_issue
    nums = detect_pr_issue_numbers(pr, issues_by_num)
    if not nums:
        return existing_issue or "none"
    return ", ".join(
        f"[#{n}]({issues_by_num[n].get('url') or f'https://github.com/{repo}/issues/{n}'})"
        for n in nums
    )


def extract_version_from_text(text: str) -> str | None:
    matches = [m.group(1) for m in SEMVER_SEARCH_RE.finditer(text)]
    return max(matches, key=parse_version) if matches else None


def detect_open_pr_planned_version(
    pr: dict[str, Any],
    newest_main_ver: str | None,
    existing_row: dict[str, str] | None,
    issues_by_num: dict[int, dict[str, Any]],
    existing_open_issues: dict[int, dict[str, str]],
) -> str | None:
    """Version an open PR will add, if newer than main's newest folder."""
    candidates: list[str] = []
    for text in (pr.get("title") or "", pr.get("headRefName") or ""):
        ver = extract_version_from_text(text)
        if ver:
            candidates.append(ver)
    if existing_row:
        ver = extract_version_from_text(existing_row.get("release", ""))
        if ver:
            candidates.append(ver)
    for issue_num in detect_pr_issue_numbers(pr, issues_by_num):
        ver = extract_version_from_text(
            existing_open_issues.get(issue_num, {}).get("planned_version", ""))
        if ver:
            candidates.append(ver)
    if not candidates:
        return None
    best = max(candidates, key=parse_version)
    if newest_main_ver and parse_version(best) <= parse_version(newest_main_ver):
        return None
    return best


def find_pr_for_version(version: str, prs: list[dict[str, Any]], releases: list[dict[str, Any]],
                        pr_to_release: dict[int, str]) -> dict[str, Any] | None:
    """Merged PR that brought a version folder to main."""
    release_commit = next(
        (r.get("target_commitish") for r in releases if r.get("tag_name") == version), None)
    merged_prs = [p for p in prs if p.get("state") == "MERGED"]
    if release_commit:
        for pr in merged_prs:
            if (pr.get("mergeCommit") or {}).get("oid") == release_commit:
                return pr
    for pr in sorted(merged_prs, key=lambda p: int(p["number"]), reverse=True):
        if extract_version_from_text(pr.get("title") or "") == version:
            return pr
    in_release = [p for p in merged_prs if pr_to_release.get(int(p["number"])) == version]
    return max(in_release, key=lambda p: int(p["number"])) if in_release else None


def summarize_pr(pr: dict[str, Any], existing_row: dict[str, str] | None, note: str = "") -> str:
    """Curated summary, else its hand note, else the title minus a trailing (#N)."""
    if existing_row and existing_row.get("summary"):
        return existing_row["summary"]
    if note:
        return sanitize_cell(note)
    title = pr.get("title") or ""
    cleaned = re.sub(r"\s*\(#\d+\)\s*$", "", title).strip() or title
    if len(cleaned) > 140:
        cleaned = cleaned[:137].rstrip() + "..."
    return sanitize_cell(cleaned)


def infer_depends_on(issue: dict[str, Any]) -> str:
    match = DEPENDS_RE.search(issue.get("body") or "")
    return match.group(1) if match else "—"


def infer_planned_version(issue: dict[str, Any]) -> str:
    match = PLANNED_VER_RE.search(issue.get("body") or "")
    if not match:
        return "—"
    token = match.group(1)
    return f"next {token.upper()}" if token.upper() in {"MAJOR", "MINOR", "PATCH"} else token


def pr_event_timestamp(pr: dict[str, Any]) -> str:
    """Merge/close time, or open time for open PRs."""
    state = pr.get("state")
    if state == "MERGED":
        return pr.get("mergedAt") or pr.get("closedAt") or pr.get("createdAt") or ""
    if state == "CLOSED":
        return pr.get("closedAt") or pr.get("createdAt") or ""
    return pr.get("createdAt") or ""


def pr_status_label(pr: dict[str, Any]) -> str:
    return {"MERGED": "merged", "OPEN": "open"}.get(pr.get("state"), "closed unmerged")


def changes_intro(parsed: ParsedChanges, row_nums: set[int]) -> str:
    """Intro minus per-PR hand notes whose PR now has a table row."""
    kept = [p for p in paragraphs(parsed.changes_intro)
            if not ((m := PR_NOTE_RE.match(p)) and int(m.group(1)) in row_nums)]
    return "\n\n".join(kept) or DEFAULT_CHANGES_INTRO


def claims_no_open(row: list[str], any_open: bool) -> bool:
    """Extra row saying 'no open issues' while some are open."""
    return any_open and bool(NO_OPEN_CLAIM_RE.search(" ".join(row)))


def keep_status(existing: str, computed: str) -> str:
    """Keep a curated status note (e.g. 'open (awaiting review)') if still true."""
    if existing and first_word(existing) == first_word(computed):
        return existing
    return computed


def issue_nums_in(text: str) -> set[int]:
    return {int(m.group(1)) for m in HASH_NUM_RE.finditer(text)}


# --- Section builders -------------------------------------------------------


def build_active_rows(parsed: ParsedChanges, prs: list[dict[str, Any]], releases: list[dict[str, Any]],
                      issues_by_num: dict[int, dict[str, Any]], pr_to_release: dict[int, str],
                      newest_main_ver: str | None, repo: str) -> list[str]:
    """Active version: regenerate the first row only when its facts change."""
    any_open = any(i.get("state") == "OPEN" for i in issues_by_num.values())
    # Facts: (version, PR, open/merged) plus a generated row.
    in_progress: list[tuple[str, dict[str, Any]]] = []
    for pr in prs:
        if pr.get("state") != "OPEN":
            continue
        planned = detect_open_pr_planned_version(
            pr, newest_main_ver, parsed.changes_by_pr.get(int(pr["number"])),
            issues_by_num, parsed.open_issues_by_num)
        if planned:
            in_progress.append((planned, pr))

    if in_progress:
        in_progress.sort(key=lambda it: (parse_version(it[0]), int(it[1]["number"])), reverse=True)
        ver, pr = in_progress[0]
        note = (f"**{ver}** (in progress; newest folder on `main` is `{newest_main_ver}`)"
                if newest_main_ver else f"**{ver}** (in progress)")
        state = "open"
    elif newest_main_ver:
        ver, pr = newest_main_ver, find_pr_for_version(newest_main_ver, prs, releases, pr_to_release)
        note = f"**{ver}** (newest folder on `main`)"
        state = "merged"
    else:
        return ["| _none_ | — | `main` | — |"]

    if pr:
        num = int(pr["number"])
        issue_cell = format_issue_cell(pr, parsed.changes_by_pr.get(num), issues_by_num, repo)
        generated = [note, "—" if issue_cell == "none" else issue_cell,
                     f"`{pr['headRefName']}`", f"[#{num}]({pr['url']}) ({state})"]
        key: tuple[str | None, int | None, str] = (ver, num, state)
    else:
        generated = [note, "—", "`main`", "—"]
        key = (ver, None, state)

    # Same facts as the existing first row: keep the curated rows untouched.
    if parsed.active_rows:
        first = parsed.active_rows[0] + ["", "", "", ""]
        old_key = (extract_version_from_text(first[0]), extract_first_number(first[3]),
                   "open" if "(open)" in first[3] else "merged")
        if old_key == key:
            return [md_row(r) for r in parsed.active_rows[:1]] + [
                md_row(r) for r in parsed.active_rows[1:] if not claims_no_open(r, any_open)]

    # Facts changed: new first row; keep extra rows still valid (no closed issue, newer version).
    rows = [md_row(generated)]
    for extra in parsed.active_rows[1:]:
        if claims_no_open(extra, any_open) or any(
                issues_by_num.get(n, {}).get("state") == "CLOSED" for n in issue_nums_in(" ".join(extra))):
            continue
        extra_ver = extract_version_from_text(extra[0]) if extra else None
        if extra_ver and parse_version(extra_ver) <= parse_version(ver):
            continue
        rows.append(md_row(extra))
    return rows


def build_release_rows(releases: list[dict[str, Any]], prs: list[dict[str, Any]],
                       pr_to_release: dict[int, str], repo: str) -> list[str]:
    """Releases: newest first, with the PRs each one contains."""
    prs_by_num = {int(p["number"]): p for p in prs}
    by_release: dict[str, list[dict[str, Any]]] = {}
    for num, tag in pr_to_release.items():
        if num in prs_by_num:
            by_release.setdefault(tag, []).append(prs_by_num[num])
    rows: list[str] = []
    for rel in sorted(releases, key=lambda r: (parse_version(r.get("tag_name", "")),
                                                r.get("published_at") or r.get("created_at") or ""),
                      reverse=True):
        tag = rel["tag_name"]
        label = f"{tag} (pre-release)" if rel.get("prerelease") else tag
        url = rel.get("html_url") or f"https://github.com/{repo}/releases/tag/{tag}"
        date = (rel.get("published_at") or rel.get("created_at") or "")[:10]
        rel_prs = sorted(by_release.get(tag, []), key=lambda p: int(p["number"]))
        links = ", ".join(f"[#{p['number']}]({p['url']})" for p in rel_prs) or "—"
        rows.append(f"| {label} | [{tag}]({url}) | {date} | {links} |")
    return rows or ["| — | _None_ | — | — |"]


def build_change_rows(parsed: ParsedChanges, prs: list[dict[str, Any]],
                      issues_by_num: dict[int, dict[str, Any]], pr_to_release: dict[int, str],
                      newest_main_ver: str | None, repo: str) -> list[str]:
    """Changes table: unchanged rows keep their place; new/changed rows go on top of their date."""
    order_index = {n: i for i, n in enumerate(parsed.changes_order)}
    fresh: list[tuple[str, str, int, str]] = []   # (date, timestamp, number, row)
    kept: list[tuple[str, int, str]] = []         # (date, old index, row)
    for pr in prs:
        num = int(pr["number"])
        existing = parsed.changes_by_pr.get(num)
        date = pr_event_timestamp(pr)[:10]
        state = pr.get("state")

        # Release cell: release containing it, or "vX (on merge)" for open version PRs.
        if state == "MERGED":
            rel_cell = pr_to_release.get(num, "—")
        elif state == "OPEN":
            planned = detect_open_pr_planned_version(
                pr, newest_main_ver, existing, issues_by_num, parsed.open_issues_by_num)
            if planned:
                rel_cell = f"{planned} (on merge)"
            elif existing and "(on merge)" in existing.get("release", ""):
                rel_cell = existing["release"]
            else:
                rel_cell = "—"
        else:
            rel_cell = "—"

        computed_status = pr_status_label(pr)
        status = keep_status((existing or {}).get("status", ""), computed_status)
        row = (f"| {date} | {rel_cell} | `{pr['headRefName']}` | "
               f"{format_issue_cell(pr, existing, issues_by_num, repo)} | "
               f"[#{num}]({pr['url']}) | {status} | {summarize_pr(pr, existing, parsed.pr_notes.get(num, ''))} |")

        unchanged = (existing is not None and num in order_index
                     and existing.get("date") == date
                     and first_word(existing.get("status", "")) == first_word(computed_status))
        if unchanged:
            kept.append((date, order_index[num], row))
        else:
            fresh.append((date, pr_event_timestamp(pr), num, row))

    fresh.sort(key=lambda r: (r[1], r[2]), reverse=True)
    kept.sort(key=lambda r: r[1])
    rows = [(d, row) for d, _, _, row in fresh] + [(d, row) for d, _, row in kept]
    rows.sort(key=lambda r: r[0], reverse=True)  # stable: ties keep fresh-then-old order
    return [row for _, row in rows]


def build_open_issues(parsed: ParsedChanges, issues: list[dict[str, Any]]) -> list[str]:
    """Open issues: 'None open.' or a one-line intro plus table; no stale prose."""
    open_issues = sorted((i for i in issues if i.get("state") == "OPEN"), key=lambda i: int(i["number"]))
    prose = parsed.open_issues_prose.strip()
    if not open_issues:
        # Keep a curated "None ..." note; otherwise the plain line.
        if prose.startswith("None") and not parsed.open_issues_had_table:
            return [prose]
        return [NONE_OPEN]

    lines = [GENERATED_OPEN_INTRO, "", "| Issue | Title | Depends on | Planned version |", "|---|---|---|---|"]
    for issue in open_issues:
        num = int(issue["number"])
        old = parsed.open_issues_by_num.get(num, {})
        lines.append(
            f"| [#{num}]({issue['url']}) | {sanitize_cell(issue.get('title') or '')} | "
            f"{old.get('depends_on') or infer_depends_on(issue)} | "
            f"{old.get('planned_version') or infer_planned_version(issue)} |"
        )
    return lines


def generate_changes_md(parsed: ParsedChanges, data: dict[str, Any], repo: str,
                        version_folders: list[str], repo_root: Path | None) -> str:
    """Build the whole file from parsed curated text plus GitHub data."""
    prs = [p for p in data.get("prs", []) if not is_bot_pr(p)]
    issues: list[dict[str, Any]] = data.get("issues", [])
    releases = [r for r in data.get("releases", []) if not r.get("draft")]
    issues_by_num = {int(i["number"]): i for i in issues}
    pr_to_release = map_prs_to_releases(prs, releases, repo_root, data.get("pr_release_map"))
    newest_main_ver = version_folders[-1] if version_folders else None

    parts = [
        refresh_preamble(parsed.preamble), "",
        f"## {SEC_ACTIVE}", "",
        "| Version | Issue | Branch | PR |", "|---|---|---|---|",
        *build_active_rows(parsed, prs, releases, issues_by_num, pr_to_release, newest_main_ver, repo),
        "",
        f"## {SEC_RELEASES}", "",
        "| Version | Release | Date | PRs in it |", "|---|---|---|---|",
        *build_release_rows(releases, prs, pr_to_release, repo),
        "", parsed.releases_footer.strip(), "",
        f"## {SEC_CHANGES}", "",
        changes_intro(parsed, {int(p["number"]) for p in prs}), "",
        "| Date | Release | Branch | Issue | PR | Status | Summary |", "|---|---|---|---|---|---|---|",
        *build_change_rows(parsed, prs, issues_by_num, pr_to_release, newest_main_ver, repo),
        "",
        f"## {SEC_OPEN}", "",
        *build_open_issues(parsed, issues),
        "",
    ]
    for name, body in parsed.extra_sections:
        parts += [f"## {name}", ""] + ([body, ""] if body else [])
    return "\n".join(parts)


# --- CLI ----------------------------------------------------------------------


def parse_args(argv: list[str]) -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Regenerate CHANGES.md from GitHub PRs, issues and releases.")
    p.add_argument("--changes-file", type=Path, default=Path("CHANGES.md"), help="CHANGES.md path")
    p.add_argument("--case-study-dir", type=Path, default=Path("Assignments/Case-Study"),
                   help="folder holding the v*/ version folders")
    p.add_argument("--repo", default="", help="owner/repo (default: GITHUB_REPOSITORY or origin)")
    p.add_argument("--repo-root", type=Path, default=None,
                   help="git checkout with release tags (default: folder of --changes-file)")
    p.add_argument("--input-json", type=Path, default=None, help="use a JSON fixture instead of gh")
    p.add_argument("--dump-json", type=Path, default=None, help="save fetched GitHub data here")
    p.add_argument("--dry-run", action="store_true", help="print the result; write nothing")
    p.add_argument("--check", action="store_true", help="exit 1 if CHANGES.md is out of date")
    return p.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv if argv is not None else sys.argv[1:])
    repo_root = (args.repo_root or args.changes_file.resolve().parent).resolve()
    repo = args.repo.strip() or detect_repo(repo_root)
    parsed = parse_existing_changes(args.changes_file)

    # Data: fixture (tests) or live read-only gh calls.
    if args.input_json is not None:
        data = json.loads(args.input_json.read_text(encoding="utf-8"))
        version_folders = data.get("version_folders")
        if version_folders is None:
            version_folders = list_version_folders(args.case_study_dir)
        git_root = None
    else:
        data = fetch_github_data(repo, repo_root)
        version_folders = list_version_folders(args.case_study_dir)
        git_root = repo_root
    if args.dump_json is not None:
        args.dump_json.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")

    updated = generate_changes_md(parsed, data, repo, version_folders, git_root)
    if args.dry_run:
        sys.stdout.write(updated)
        return 0

    current = args.changes_file.read_text(encoding="utf-8") if args.changes_file.exists() else ""
    if args.check:
        if current != updated:
            print(f"{args.changes_file} is out of date.", file=sys.stderr)
            return 1
        return 0
    if current != updated:
        args.changes_file.write_text(updated, encoding="utf-8")
        print(f"Updated {args.changes_file}")
    else:
        print(f"{args.changes_file} is already up to date.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
