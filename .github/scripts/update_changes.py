#!/usr/bin/env python3
"""Update CHANGES.md from GitHub PRs, issues, releases, and Case-Study folders.

Preserves existing preamble text, curated PR summary notes, and curated issue
dependencies/planned-version notes while keeping statuses, dates, releases,
active version, and newly opened/merged/closed items in sync.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any

SEMVER_RE = re.compile(r"^v(\d+)\.(\d+)\.(\d+)(?:-(.+))?$")
SEMVER_SEARCH_RE = re.compile(r"\b(v\d+\.\d+\.\d+(?:-[A-Za-z0-9._-]+)?)\b")
PR_LINK_NUM_RE = re.compile(r"\[#(\d+)\]\(")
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

DEFAULT_PREAMBLE = """\
# CHANGES.md: work tracker

What is being worked on, in which branch, under which issue and PR.
What each version *adds to the game* is in
[`Assignments/Case-Study/CHANGELOG.md`](Assignments/Case-Study/CHANGELOG.md);
this file does not repeat it.

**How to update:** updated automatically by
[`.github/workflows/changes-tracker.yml`](.github/workflows/changes-tracker.yml)
(or manually in a PR if needed; dates are UTC: merge/close date, or open date for open PRs).
"""

DEFAULT_RELEASES_FOOTER = "Versions before v3.0.0 have no release (see CHANGELOG.md)."
DEFAULT_OPEN_ISSUES_PROSE = (
    "All are sub-issues of epic [#36](https://github.com/stanuke/CS36-Class/issues/36), "
    "done in this order.\n"
    "Versions are planned (MAJOR for #31, MINOR for the rest, per each issue), not final."
)


@dataclass
class ParsedChanges:
    preamble: str
    active_rows: list[list[str]]
    releases_rows: list[list[str]]
    releases_footer: str
    changes_by_pr: dict[int, dict[str, str]]
    open_issues_prose: str
    open_issues_by_num: dict[int, dict[str, str]]


def parse_version(tag: str) -> tuple[int, int, int, int, str]:
    """Return a sortable SemVer key (pre-releases sort before final releases)."""
    match = SEMVER_RE.match(tag.strip())
    if not match:
        return (-1, -1, -1, 0, tag)
    major, minor, patch = int(match.group(1)), int(match.group(2)), int(match.group(3))
    suffix = match.group(4) or ""
    return (major, minor, patch, 0 if suffix else 1, suffix)


def split_md_row(line: str) -> list[str]:
    """Split a markdown table row into trimmed cells, honoring escaped pipes."""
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


def sanitize_cell(text: str) -> str:
    """Collapse newlines/spaces and escape unescaped pipes for markdown table cells."""
    collapsed = " ".join(text.split())
    return re.sub(r"(?<!\\)\|", r"\\|", collapsed)


def extract_first_number(cell: str) -> int | None:
    match = PR_LINK_NUM_RE.search(cell)
    if match:
        return int(match.group(1))
    num_match = re.search(r"#(\d+)", cell)
    return int(num_match.group(1)) if num_match else None


def is_separator_row(cells: list[str]) -> bool:
    return bool(cells) and all(re.fullmatch(r":?-{3,}:?", c) for c in cells)


def parse_table(lines: list[str]) -> tuple[list[list[str]], list[str]]:
    """Parse the first markdown table in lines and return (data_rows, trailing_lines)."""
    rows: list[list[str]] = []
    trailing: list[str] = []
    in_table = False
    finished_table = False

    for line in lines:
        stripped = line.strip()
        if not finished_table and stripped.startswith("|"):
            in_table = True
            cells = split_md_row(stripped)
            if not is_separator_row(cells):
                rows.append(cells)
        elif in_table:
            finished_table = True
            trailing.append(line)
        elif finished_table:
            trailing.append(line)

    # First parsed row is header if present
    data_rows = rows[1:] if len(rows) > 1 else []
    return data_rows, trailing


def parse_existing_changes(path: Path) -> ParsedChanges:
    """Parse an existing CHANGES.md to preserve preamble and curated notes."""
    if not path.exists():
        return ParsedChanges(
            preamble=DEFAULT_PREAMBLE.rstrip("\n"),
            active_rows=[],
            releases_rows=[],
            releases_footer=DEFAULT_RELEASES_FOOTER,
            changes_by_pr={},
            open_issues_prose=DEFAULT_OPEN_ISSUES_PROSE,
            open_issues_by_num={},
        )

    content = path.read_text(encoding="utf-8")
    lines = content.splitlines()

    sections: dict[str, list[str]] = {}
    preamble_lines: list[str] = []
    current_section: str | None = None

    for line in lines:
        if line.startswith("## "):
            current_section = line[3:].strip()
            sections[current_section] = []
        elif current_section is None:
            preamble_lines.append(line)
        else:
            sections[current_section].append(line)

    preamble = "\n".join(preamble_lines).strip() or DEFAULT_PREAMBLE.rstrip("\n")

    active_rows, _ = parse_table(sections.get("Active version", []))

    releases_rows, releases_trailing = parse_table(sections.get("Releases", []))
    releases_footer = "\n".join(releases_trailing).strip() or DEFAULT_RELEASES_FOOTER

    changes_rows, _ = parse_table(sections.get("Changes (newest first)", []))
    changes_by_pr: dict[int, dict[str, str]] = {}
    for row in changes_rows:
        if len(row) < 7:
            continue
        pr_num = extract_first_number(row[4])
        if pr_num is None:
            continue
        changes_by_pr[pr_num] = {
            "date": row[0],
            "release": row[1],
            "branch": row[2],
            "issue": row[3],
            "pr": row[4],
            "status": row[5],
            "summary": row[6],
        }

    open_section = sections.get("Open issues", [])
    prose_lines: list[str] = []
    for line in open_section:
        if line.strip().startswith("|"):
            break
        prose_lines.append(line)
    open_issues_prose = "\n".join(prose_lines).strip() or DEFAULT_OPEN_ISSUES_PROSE

    open_rows, _ = parse_table(open_section)
    open_issues_by_num: dict[int, dict[str, str]] = {}
    for row in open_rows:
        if len(row) < 4:
            continue
        issue_num = extract_first_number(row[0])
        if issue_num is None:
            continue
        open_issues_by_num[issue_num] = {
            "title": row[1],
            "depends_on": row[2],
            "planned_version": row[3],
        }

    return ParsedChanges(
        preamble=preamble,
        active_rows=active_rows,
        releases_rows=releases_rows,
        releases_footer=releases_footer,
        changes_by_pr=changes_by_pr,
        open_issues_prose=open_issues_prose,
        open_issues_by_num=open_issues_by_num,
    )


def run_cmd(args: list[str], cwd: Path | None = None, check: bool = True) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        args,
        cwd=str(cwd) if cwd else None,
        text=True,
        capture_output=True,
        check=check,
    )


def detect_repo(repo_root: Path) -> str:
    env_repo = os.environ.get("GITHUB_REPOSITORY", "").strip()
    if env_repo:
        return env_repo
    res = run_cmd(["git", "remote", "get-url", "origin"], cwd=repo_root, check=False)
    if res.returncode == 0:
        url = res.stdout.strip()
        match = re.search(r"github\.com[:/]([^/]+/[^/.]+?)(?:\.git)?$", url)
        if match:
            return match.group(1)
    return "stanuke/CS36-Class"


def fetch_github_data(repo: str, repo_root: Path) -> dict[str, Any]:
    prs_json = run_cmd(
        [
            "gh",
            "pr",
            "list",
            "--repo",
            repo,
            "--state",
            "all",
            "--limit",
            "500",
            "--json",
            "number,title,state,headRefName,baseRefName,createdAt,mergedAt,closedAt,url,body,mergeCommit",
        ],
        cwd=repo_root,
    ).stdout
    issues_json = run_cmd(
        [
            "gh",
            "issue",
            "list",
            "--repo",
            repo,
            "--state",
            "all",
            "--limit",
            "500",
            "--json",
            "number,title,state,createdAt,closedAt,url,body",
        ],
        cwd=repo_root,
    ).stdout
    releases_json = run_cmd(
        ["gh", "api", f"repos/{repo}/releases", "--paginate"],
        cwd=repo_root,
    ).stdout
    return {
        "prs": json.loads(prs_json),
        "issues": json.loads(issues_json),
        "releases": json.loads(releases_json),
    }


def list_version_folders(case_study_dir: Path) -> list[str]:
    if not case_study_dir.is_dir():
        return []
    versions = [
        p.name
        for p in case_study_dir.iterdir()
        if p.is_dir() and SEMVER_RE.match(p.name)
    ]
    return sorted(versions, key=parse_version)


def resolve_release_commit(release: dict[str, Any], repo_root: Path) -> str | None:
    tag = release.get("tag_name", "")
    if tag:
        res = run_cmd(
            ["git", "rev-parse", "--verify", f"refs/tags/{tag}^{{commit}}"],
            cwd=repo_root,
            check=False,
        )
        if res.returncode == 0:
            return res.stdout.strip()
    target = release.get("target_commitish", "")
    if re.fullmatch(r"[0-9a-fA-F]{40}", target or ""):
        return target
    return None


def is_git_ancestor(ancestor: str, descendant: str, repo_root: Path) -> bool | None:
    res = run_cmd(
        ["git", "merge-base", "--is-ancestor", ancestor, descendant],
        cwd=repo_root,
        check=False,
    )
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
    """Map each merged PR number to the first release tag that contains it."""
    if explicit_map is not None:
        return {int(k): v for k, v in explicit_map.items()}

    ordered_releases = sorted(
        [r for r in releases if not r.get("draft")],
        key=lambda r: (
            r.get("published_at") or r.get("created_at") or "",
            parse_version(r.get("tag_name", "")),
        ),
    )

    release_commits: dict[str, str | None] = {}
    if repo_root is not None and (repo_root / ".git").exists():
        for rel in ordered_releases:
            release_commits[rel["tag_name"]] = resolve_release_commit(rel, repo_root)

    pr_to_release: dict[int, str] = {}
    for pr in prs:
        if pr.get("state") != "MERGED":
            continue
        pr_num = int(pr["number"])
        merge_oid = (pr.get("mergeCommit") or {}).get("oid")
        merged_at = pr.get("mergedAt") or ""

        matched_tag: str | None = None
        for rel in ordered_releases:
            tag = rel["tag_name"]
            rel_commit = release_commits.get(tag)
            if repo_root is not None and merge_oid and rel_commit:
                anc = is_git_ancestor(merge_oid, rel_commit, repo_root)
                if anc is True:
                    matched_tag = tag
                    break
                if anc is False:
                    continue
            # Timestamp fallback if git objects/tags are unavailable locally
            rel_time = rel.get("published_at") or rel.get("created_at") or ""
            if merged_at and rel_time and merged_at <= rel_time:
                matched_tag = tag
                break

        if matched_tag:
            pr_to_release[pr_num] = matched_tag

    return pr_to_release


def detect_pr_issue_numbers(
    pr: dict[str, Any], issues_by_num: dict[int, dict[str, Any]]
) -> list[int]:
    """Infer issue number(s) linked to a PR from body, branch, and title."""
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


def format_issue_cell(
    pr: dict[str, Any],
    existing_row: dict[str, str] | None,
    issues_by_num: dict[int, dict[str, Any]],
    repo: str,
) -> str:
    existing_issue = (existing_row or {}).get("issue", "").strip()
    if existing_issue and existing_issue not in {"none", "—"}:
        return existing_issue
    nums = detect_pr_issue_numbers(pr, issues_by_num)
    if not nums:
        return existing_issue or "none"
    links = []
    for num in nums:
        url = (issues_by_num[num].get("url") or f"https://github.com/{repo}/issues/{num}")
        links.append(f"[#{num}]({url})")
    return ", ".join(links)


def extract_version_from_text(text: str) -> str | None:
    matches = [m.group(1) for m in SEMVER_SEARCH_RE.finditer(text)]
    if not matches:
        return None
    return max(matches, key=parse_version)


def detect_open_pr_planned_version(
    pr: dict[str, Any],
    newest_main_ver: str | None,
    existing_row: dict[str, str] | None,
    issues_by_num: dict[int, dict[str, Any]],
    existing_open_issues: dict[int, dict[str, str]],
) -> str | None:
    """Return target version if an open PR introduces a newer version than main."""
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
        planned = existing_open_issues.get(issue_num, {}).get("planned_version", "")
        ver = extract_version_from_text(planned)
        if ver:
            candidates.append(ver)

    if not candidates:
        return None
    best = max(candidates, key=parse_version)
    if newest_main_ver and parse_version(best) <= parse_version(newest_main_ver):
        return None
    return best


def find_pr_for_version(
    version: str,
    prs: list[dict[str, Any]],
    releases: list[dict[str, Any]],
    pr_to_release: dict[int, str],
) -> dict[str, Any] | None:
    """Find the merged PR that corresponds to a released/current version folder."""
    release_commit = None
    for rel in releases:
        if rel.get("tag_name") == version:
            release_commit = rel.get("target_commitish")
            break

    merged_prs = [p for p in prs if p.get("state") == "MERGED"]
    if release_commit:
        for pr in merged_prs:
            if (pr.get("mergeCommit") or {}).get("oid") == release_commit:
                return pr

    for pr in sorted(merged_prs, key=lambda p: int(p["number"]), reverse=True):
        title = pr.get("title") or ""
        if SEMVER_SEARCH_RE.search(title) and extract_version_from_text(title) == version:
            return pr

    in_release = [
        pr for pr in merged_prs if pr_to_release.get(int(pr["number"])) == version
    ]
    if in_release:
        return max(in_release, key=lambda p: int(p["number"]))
    return None


def summarize_pr(pr: dict[str, Any], existing_row: dict[str, str] | None) -> str:
    if existing_row and existing_row.get("summary"):
        return existing_row["summary"]
    title = pr.get("title") or ""
    # Strip trailing "(#123)" if PR title already ends with an issue tag
    cleaned = re.sub(r"\s*\(#\d+\)\s*$", "", title).strip() or title
    if len(cleaned) > 140:
        cleaned = cleaned[:137].rstrip() + "..."
    return sanitize_cell(cleaned)


def infer_depends_on(issue: dict[str, Any]) -> str:
    body = issue.get("body") or ""
    match = DEPENDS_RE.search(body)
    return match.group(1) if match else "—"


def infer_planned_version(issue: dict[str, Any]) -> str:
    body = issue.get("body") or ""
    match = PLANNED_VER_RE.search(body)
    if not match:
        return "—"
    token = match.group(1)
    if token.upper() in {"MAJOR", "MINOR", "PATCH"}:
        return f"next {token.upper()}"
    return token


def pr_event_timestamp(pr: dict[str, Any]) -> str:
    state = pr.get("state")
    if state == "MERGED":
        return pr.get("mergedAt") or pr.get("closedAt") or pr.get("createdAt") or ""
    if state == "CLOSED":
        return pr.get("closedAt") or pr.get("createdAt") or ""
    return pr.get("createdAt") or ""


def pr_status_label(pr: dict[str, Any]) -> str:
    state = pr.get("state")
    if state == "MERGED":
        return "merged"
    if state == "OPEN":
        return "open"
    return "closed unmerged"


def generate_changes_md(
    parsed: ParsedChanges,
    data: dict[str, Any],
    repo: str,
    version_folders: list[str],
    repo_root: Path | None,
) -> str:
    prs: list[dict[str, Any]] = data.get("prs", [])
    issues: list[dict[str, Any]] = data.get("issues", [])
    releases: list[dict[str, Any]] = [
        r for r in data.get("releases", []) if not r.get("draft")
    ]
    explicit_map: dict[str, str] | None = data.get("pr_release_map")

    issues_by_num: dict[int, dict[str, Any]] = {int(i["number"]): i for i in issues}
    pr_to_release = map_prs_to_releases(prs, releases, repo_root, explicit_map)

    newest_main_ver = version_folders[-1] if version_folders else None

    # 1. Active version
    open_prs = [p for p in prs if p.get("state") == "OPEN"]
    in_progress: list[tuple[str, dict[str, Any]]] = []
    for pr in open_prs:
        pr_num = int(pr["number"])
        planned = detect_open_pr_planned_version(
            pr,
            newest_main_ver,
            parsed.changes_by_pr.get(pr_num),
            issues_by_num,
            parsed.open_issues_by_num,
        )
        if planned:
            in_progress.append((planned, pr))

    active_rows_md: list[str] = []
    if in_progress:
        in_progress.sort(key=lambda item: (parse_version(item[0]), int(item[1]["number"])), reverse=True)
        ver, pr = in_progress[0]
        pr_num = int(pr["number"])
        issue_cell = format_issue_cell(
            pr, parsed.changes_by_pr.get(pr_num), issues_by_num, repo
        )
        if issue_cell == "none":
            issue_cell = "—"
        ver_note = (
            f"**{ver}** (in progress; newest folder on `main` is `{newest_main_ver}`)"
            if newest_main_ver
            else f"**{ver}** (in progress)"
        )
        active_rows_md.append(
            f"| {ver_note} | {issue_cell} | `{pr['headRefName']}` | "
            f"[#{pr_num}]({pr['url']}) (open) |"
        )
    elif newest_main_ver:
        ver_pr = find_pr_for_version(newest_main_ver, prs, releases, pr_to_release)
        if ver_pr:
            pr_num = int(ver_pr["number"])
            issue_cell = format_issue_cell(
                ver_pr, parsed.changes_by_pr.get(pr_num), issues_by_num, repo
            )
            if issue_cell == "none":
                issue_cell = "—"
            active_rows_md.append(
                f"| **{newest_main_ver}** (current on `main`) | {issue_cell} | "
                f"`{ver_pr['headRefName']}` | [#{pr_num}]({ver_pr['url']}) (merged) |"
            )
        else:
            active_rows_md.append(
                f"| **{newest_main_ver}** (current on `main`) | — | `main` | — |"
            )
    else:
        active_rows_md.append("| _none_ | — | `main` | — |")

    # 2. Releases
    prs_by_release: dict[str, list[dict[str, Any]]] = {}
    prs_by_num = {int(p["number"]): p for p in prs}
    for pr_num, tag in pr_to_release.items():
        if pr_num in prs_by_num:
            prs_by_release.setdefault(tag, []).append(prs_by_num[pr_num])

    sorted_releases = sorted(
        releases,
        key=lambda r: (
            parse_version(r.get("tag_name", "")),
            r.get("published_at") or r.get("created_at") or "",
        ),
        reverse=True,
    )
    release_rows_md: list[str] = []
    for rel in sorted_releases:
        tag = rel["tag_name"]
        ver_label = f"{tag} (pre-release)" if rel.get("prerelease") else tag
        rel_url = rel.get("html_url") or f"https://github.com/{repo}/releases/tag/{tag}"
        date_str = (rel.get("published_at") or rel.get("created_at") or "")[:10]
        rel_prs = sorted(prs_by_release.get(tag, []), key=lambda p: int(p["number"]))
        if rel_prs:
            pr_links = ", ".join(f"[#{p['number']}]({p['url']})" for p in rel_prs)
        else:
            pr_links = "—"
        release_rows_md.append(
            f"| {ver_label} | [{tag}]({rel_url}) | {date_str} | {pr_links} |"
        )
    if not release_rows_md:
        release_rows_md.append("| — | _None_ | — | — |")

    # 3. Changes (newest first)
    sorted_prs = sorted(
        prs,
        key=lambda p: (pr_event_timestamp(p), int(p["number"])),
        reverse=True,
    )
    change_rows_md: list[str] = []
    for pr in sorted_prs:
        pr_num = int(pr["number"])
        existing = parsed.changes_by_pr.get(pr_num)
        date_str = pr_event_timestamp(pr)[:10]
        state = pr.get("state")

        if state == "MERGED":
            rel_cell = pr_to_release.get(pr_num, "—")
        elif state == "OPEN":
            planned = detect_open_pr_planned_version(
                pr,
                newest_main_ver,
                existing,
                issues_by_num,
                parsed.open_issues_by_num,
            )
            if planned:
                rel_cell = f"{planned} (on merge)"
            elif existing and "(on merge)" in existing.get("release", ""):
                rel_cell = existing["release"]
            else:
                rel_cell = "—"
        else:
            rel_cell = "—"

        issue_cell = format_issue_cell(pr, existing, issues_by_num, repo)
        status_cell = pr_status_label(pr)
        summary_cell = summarize_pr(pr, existing)
        change_rows_md.append(
            f"| {date_str} | {rel_cell} | `{pr['headRefName']}` | {issue_cell} | "
            f"[#{pr_num}]({pr['url']}) | {status_cell} | {summary_cell} |"
        )

    # 4. Open issues
    prose_issue_nums = {
        int(m.group(1)) for m in PR_LINK_NUM_RE.finditer(parsed.open_issues_prose)
    }
    open_issues = sorted(
        [
            i
            for i in issues
            if i.get("state") == "OPEN" and int(i["number"]) not in prose_issue_nums
        ],
        key=lambda i: int(i["number"]),
    )
    open_issue_rows_md: list[str] = []
    for issue in open_issues:
        num = int(issue["number"])
        existing_issue = parsed.open_issues_by_num.get(num, {})
        title = sanitize_cell(issue.get("title") or "")
        depends_on = existing_issue.get("depends_on") or infer_depends_on(issue)
        planned_ver = existing_issue.get("planned_version") or infer_planned_version(issue)
        open_issue_rows_md.append(
            f"| [#{num}]({issue['url']}) | {title} | {depends_on} | {planned_ver} |"
        )
    if not open_issue_rows_md:
        open_issue_rows_md.append("| — | _None open_ | — | — |")

    parts = [
        parsed.preamble.rstrip(),
        "",
        "## Active version",
        "",
        "| Version | Issue | Branch | PR |",
        "|---|---|---|---|",
        *active_rows_md,
        "",
        "## Releases",
        "",
        "| Version | Release | Date | PRs in it |",
        "|---|---|---|---|",
        *release_rows_md,
        "",
        parsed.releases_footer.strip(),
        "",
        "## Changes (newest first)",
        "",
        '"Release" is the release that contains the change; "—" means none.',
        "",
        "| Date | Release | Branch | Issue | PR | Status | Summary |",
        "|---|---|---|---|---|---|---|",
        *change_rows_md,
        "",
        "## Open issues",
        "",
        parsed.open_issues_prose.strip(),
        "",
        "| Issue | Title | Depends on | Planned version |",
        "|---|---|---|---|",
        *open_issue_rows_md,
        "",
    ]
    return "\n".join(parts)


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Regenerate CHANGES.md from GitHub PRs, issues, and releases."
    )
    parser.add_argument(
        "--changes-file",
        type=Path,
        default=Path("CHANGES.md"),
        help="Path to CHANGES.md (default: CHANGES.md)",
    )
    parser.add_argument(
        "--case-study-dir",
        type=Path,
        default=Path("Assignments/Case-Study"),
        help="Path to Case-Study folder containing v*/ directories",
    )
    parser.add_argument(
        "--repo",
        default="",
        help="GitHub owner/repo (default: GITHUB_REPOSITORY or origin remote)",
    )
    parser.add_argument(
        "--input-json",
        type=Path,
        default=None,
        help="Read PR/issue/release JSON fixture instead of calling gh",
    )
    parser.add_argument(
        "--dump-json",
        type=Path,
        default=None,
        help="Write fetched GitHub JSON data to this path",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Print generated CHANGES.md to stdout without modifying disk",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="Exit with code 1 if CHANGES.md is out of date",
    )
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv if argv is not None else sys.argv[1:])
    repo_root = args.changes_file.resolve().parent
    repo = args.repo.strip() or detect_repo(repo_root)

    parsed = parse_existing_changes(args.changes_file)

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

    current = (
        args.changes_file.read_text(encoding="utf-8")
        if args.changes_file.exists()
        else ""
    )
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
